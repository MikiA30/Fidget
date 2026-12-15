// Photos: a gallery the dial flips through. Pressing the dial starts a private Wi-Fi
// network so a phone can add or remove photos from a web page. No app is needed:
// the screen shows one QR code to join the Wi-Fi and a second to open the page.
#include "app.h"
#include <LittleFS.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <vector>
#include <algorithm>
#include "upload_page.h"

static const char* const NETWORK = "Fidget";
static const size_t MAX_PHOTO_BYTES = 200 * 1024;     // each photo is shrunk by the phone first
static const size_t KEEP_FREE_BYTES = 256 * 1024;
static const uint32_t WIFI_IDLE_MS = 5 * 60 * 1000;   // Wi-Fi switches itself off after this

static std::vector<String> photos;                    // file names, oldest first
static int current = 0;
static int loaded = -1;                               // which photo is in `picture` now
static LGFX_Sprite picture;
static bool ready = false, sharing = false;
static String password;
static WebServer server(80);
static DNSServer dns;
static File incoming;
static bool incomingOk = false;
static uint32_t lastRequest = 0;

static void scan() {
  photos.clear();
  File root = LittleFS.open("/");
  for (File f = root.openNextFile(); f; f = root.openNextFile()) {
    String name = f.name();
    if (!f.isDirectory() && name.endsWith(".jpg")) photos.push_back(name);
  }
  std::sort(photos.begin(), photos.end(), [](const String& a, const String& b) { return a < b; });
  current = constrain(current, 0, max(0, (int)photos.size() - 1));
  loaded = -1;
}

void galleryBegin() {
  ready = LittleFS.begin(true);                       // formats the storage the first time
  if (ready) scan();
}

// A name the phone sends is only used if it is one of ours, e.g. "p00012.jpg"
static bool validName(const String& name) {
  if (name.length() != 10 || name[0] != 'p' || !name.endsWith(".jpg")) return false;
  for (int i = 1; i <= 5; i++) if (!isDigit(name[i])) return false;
  return true;
}

// Names are never used twice, even after a delete, so a phone never shows a stale picture
static String nextName() {
  Preferences store;
  store.begin("photos", false);
  int number = store.getInt("next", 1);
  for (const String& name : photos) number = max(number, (int)name.substring(1, 6).toInt() + 1);
  store.putInt("next", number + 1);
  store.end();
  char text[16];
  snprintf(text, sizeof(text), "p%05d.jpg", number);
  return text;
}

// --- Web page handlers ---

static void sendList() {
  String json = "[";
  for (size_t i = 0; i < photos.size(); i++) json += String(i ? "," : "") + "\"" + photos[i] + "\"";
  server.send(200, "application/json", json + "]");
}

static void sendPhoto() {
  String name = server.arg("n");
  if (!validName(name) || !LittleFS.exists("/" + name)) { server.send(404, "text/plain", "Not found"); return; }
  File f = LittleFS.open("/" + name, "r");
  server.sendHeader("Cache-Control", "max-age=86400");
  server.streamFile(f, "image/jpeg");
  f.close();
}

static void deletePhoto() {
  String name = server.arg("n");
  if (validName(name)) LittleFS.remove("/" + name);
  scan();
  sendList();
}

// Called repeatedly while a photo arrives, one piece at a time
static void receivePhoto() {
  HTTPUpload& upload = server.upload();
  if (upload.status == UPLOAD_FILE_START) {
    incomingOk = LittleFS.totalBytes() - LittleFS.usedBytes() > KEEP_FREE_BYTES;
    if (incomingOk) incoming = LittleFS.open("/" + nextName(), "w");
    incomingOk = incomingOk && incoming;
  } else if (upload.status == UPLOAD_FILE_WRITE && incomingOk) {
    if (incoming.size() + upload.currentSize > MAX_PHOTO_BYTES) incomingOk = false;
    else incomingOk = incoming.write(upload.buf, upload.currentSize) == upload.currentSize;
  } else if (upload.status == UPLOAD_FILE_END || upload.status == UPLOAD_FILE_ABORTED) {
    if (!incoming) return;
    String path = String("/") + incoming.name();
    incoming.close();
    if (!incomingOk || upload.status == UPLOAD_FILE_ABORTED) LittleFS.remove(path);   // no half photos
  }
}

static void finishUpload() {
  scan();
  server.send(incomingOk ? 200 : 507, "text/plain", incomingOk ? "Saved" : "Not saved: storage is full or the photo is too big");
}

static void startSharing() {
  if (password.isEmpty()) {                           // made once, then kept
    Preferences store;
    store.begin("photos", false);
    password = store.getString("pass", "");
    if (password.length() != 8) {
      char text[12];
      snprintf(text, sizeof(text), "%08u", (unsigned)(esp_random() % 100000000));
      password = text;
      store.putString("pass", password);
    }
    store.end();
  }
  WiFi.mode(WIFI_AP);
  WiFi.softAP(NETWORK, password.c_str());
  dns.start(53, "*", WiFi.softAPIP());                // every name leads here

  server.on("/", HTTP_GET, [] { server.send_P(200, "text/html", UPLOAD_PAGE); });
  server.on("/list", HTTP_GET, sendList);
  server.on("/photo", HTTP_GET, sendPhoto);
  server.on("/delete", HTTP_POST, deletePhoto);
  server.on("/upload", HTTP_POST, finishUpload, receivePhoto);
  // Phones test a new Wi-Fi for internet and open a cramped sign-in window if the test fails.
  // That window cannot use the camera and drops the Wi-Fi when it closes, so the tests are
  // answered the way the phone hopes and the page is opened in the real browser instead.
  static const char APPLE_OK[] = "<HTML><HEAD><TITLE>Success</TITLE></HEAD><BODY>Success</BODY></HTML>";
  server.on("/hotspot-detect.html", [] { server.send(200, "text/html", APPLE_OK); });
  server.on("/library/test/success.html", [] { server.send(200, "text/html", APPLE_OK); });
  server.on("/generate_204", [] { server.send(204, "text/plain", ""); });
  server.on("/gen_204", [] { server.send(204, "text/plain", ""); });
  server.on("/connecttest.txt", [] { server.send(200, "text/plain", "Microsoft Connect Test"); });
  server.on("/ncsi.txt", [] { server.send(200, "text/plain", "Microsoft NCSI"); });
  server.onNotFound([] { server.send(404, "text/plain", "Not found"); });
  server.begin();
  sharing = true;
  lastRequest = millis();
}

static void stopSharing() {
  if (!sharing) return;
  server.stop();
  dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  sharing = false;
  scan();
}

void galleryEnter() {
  loaded = -1;
}

void galleryLeave() {
  stopSharing();
  picture.deleteSprite();                             // hand the memory back
  loaded = -1;
}

void galleryUpdate(const Input& in) {
  if (!ready) return;
  if (sharing) {
    // The phone is served for most of each frame, so pages and photos move quickly
    for (uint32_t start = millis(); millis() - start < 60;) {
      dns.processNextRequest();
      server.handleClient();
      delay(1);
    }
    if (WiFi.softAPgetStationNum() > 0) lastRequest = millis();
    if (millis() - lastRequest < WIFI_IDLE_MS) stayAwake(); else stopSharing();
    if (in.select) stopSharing();
    return;
  }
  if (!photos.empty()) {
    int count = photos.size();
    current = ((current + in.turn) % count + count) % count;
  }
  if (in.select) startSharing();
}

// Reads the chosen photo from storage and decodes it into `picture`
static void loadPicture() {
  loaded = current;
  if (!picture.getBuffer()) {
    picture.setPsram(true);
    picture.setColorDepth(16);
    if (!picture.createSprite(LCD_WIDTH, LCD_HEIGHT)) return;
  }
  picture.fillScreen(BLACK);
  File f = LittleFS.open("/" + photos[current], "r");
  size_t size = f ? f.size() : 0;
  uint8_t* data = size ? (uint8_t*)ps_malloc(size) : nullptr;
  if (data && f.read(data, size) == size) picture.drawJpg(data, size, 0, 0);
  free(data);
  if (f) f.close();
}

// Two steps, each a QR code for the phone's camera: join the Wi-Fi, then open the page
static void drawSharing() {
  char text[64];
  bool joined = WiFi.softAPgetStationNum() > 0;
  canvas.fillScreen(BLACK);
  label(joined ? "2. Scan to open the page" : "1. Scan to join the Wi-Fi", 120, 26, &font::small, YELLOW);
  canvas.fillRoundRect(30, 42, 180, 180, 8, WHITE);
  if (joined) snprintf(text, sizeof(text), "http://192.168.4.1");
  else snprintf(text, sizeof(text), "WIFI:T:WPA;S:%s;P:%s;;", NETWORK, password.c_str());
  canvas.qrcode(text, 45, 57, 150);
  if (joined) snprintf(text, sizeof(text), "or visit 192.168.4.1");
  else snprintf(text, sizeof(text), "%s   %s", NETWORK, password.c_str());
  label(text, 120, 238, &font::small, WHITE);
  label("Press the dial when done", 120, 260, &font::small, GREY);
}

void galleryDraw() {
  if (!ready) {
    canvas.fillScreen(BLACK);
    label("Photo storage", 120, 130, &font::small, WHITE);
    label("could not be opened", 120, 150, &font::small, WHITE);
    return;
  }
  if (sharing) { drawSharing(); return; }
  if (photos.empty()) {
    canvas.fillScreen(BLACK);
    starsDraw();
    label("Photos", 120, 46, &font::heading, YELLOW);
    label("No photos yet.", 120, 130, &font::small, WHITE);
    label("Press the dial to add some", 120, 152, &font::small, GREY);
    label("from a phone.", 120, 172, &font::small, GREY);
    return;
  }
  if (loaded != current) loadPicture();
  if (picture.getBuffer()) picture.pushSprite(&canvas, 0, 0);
  else canvas.fillScreen(BLACK);

  char text[16];
  snprintf(text, sizeof(text), "%d / %d", current + 1, (int)photos.size());
  canvas.fillRoundRect(90, 250, 60, 20, 10, BLACK);
  label(text, 120, 260, &font::small, WHITE);
}
