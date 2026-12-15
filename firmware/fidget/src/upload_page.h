// The web page a phone sees when it joins the Fidget's Wi-Fi. It shrinks each chosen
// photo to the screen size before sending, so uploads are small and quick.
#pragma once
#include <Arduino.h>

static const char UPLOAD_PAGE[] PROGMEM = R"HTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Fidget photos</title>
<style>
  body { margin: 0; padding: 20px; background: #000; color: #fff; font: 17px/1.4 system-ui, sans-serif; }
  h1 { color: #ffcc00; font-size: 26px; margin: 0 0 4px; }
  p { color: #aaa; margin: 0 0 18px; }
  label.add { display: block; background: #ffcc00; color: #000; font-weight: 700; text-align: center;
              padding: 16px; border-radius: 14px; }
  input[type=file] { display: none; }
  #status { min-height: 24px; margin: 14px 0; color: #ffcc00; }
  #grid { display: grid; grid-template-columns: repeat(3, 1fr); gap: 10px; }
  .tile { position: relative; }
  .tile img { width: 100%; aspect-ratio: 6 / 7; object-fit: cover; border-radius: 10px; display: block; }
  .tile button { position: absolute; top: 4px; right: 4px; min-width: 36px; height: 36px; border: 0;
                 border-radius: 18px; background: #000c; color: #fff; font-size: 18px; }
  .tile button.sure { background: #e03c32; font-size: 14px; font-weight: 700; padding: 0 10px; }
</style>
</head>
<body>
<h1>Fidget photos</h1>
<p>Pick photos to put on the Fidget. They are cropped to fit its screen.</p>
<p>Choose from your photo library. Taking a new photo does not work on this page, so take it with the camera first.</p>
<label class="add">Add photos<input id="pick" type="file" accept="image/*" multiple></label>
<div id="status"></div>
<div id="grid"></div>
<script>
const W = 240, H = 280;
const status = document.getElementById('status');
const grid = document.getElementById('grid');

function show(names) {
  grid.innerHTML = '';
  for (const name of names) {
    const tile = document.createElement('div');
    tile.className = 'tile';
    const img = document.createElement('img');
    img.src = '/photo?n=' + name;
    const del = document.createElement('button');
    del.textContent = '×';
    // Two taps to remove: the first turns the button red, the second deletes
    del.onclick = async () => {
      if (!del.classList.contains('sure')) {
        del.classList.add('sure');
        del.textContent = 'Delete?';
        setTimeout(() => { del.classList.remove('sure'); del.textContent = '×'; }, 3000);
        return;
      }
      status.textContent = 'Removing...';
      show(await (await fetch('/delete?n=' + name, { method: 'POST' })).json());
      status.textContent = 'Photo removed.';
    };
    tile.append(img, del);
    grid.append(tile);
  }
}

async function refresh() { show(await (await fetch('/list')).json()); }

// Crops the photo to the screen's shape and shrinks it, returning a JPEG
function shrink(file) {
  return new Promise((resolve, reject) => {
    const img = new Image();
    img.onload = () => {
      const scale = Math.max(W / img.naturalWidth, H / img.naturalHeight);
      const w = img.naturalWidth * scale, h = img.naturalHeight * scale;
      const canvas = document.createElement('canvas');
      canvas.width = W; canvas.height = H;
      canvas.getContext('2d').drawImage(img, (W - w) / 2, (H - h) / 2, w, h);
      URL.revokeObjectURL(img.src);
      canvas.toBlob(blob => blob ? resolve(blob) : reject(new Error('could not convert')), 'image/jpeg', 0.85);
    };
    img.onerror = () => reject(new Error('could not open'));
    img.src = URL.createObjectURL(file);
  });
}

document.getElementById('pick').onchange = async event => {
  const files = [...event.target.files];
  if (!files.length) return;
  status.textContent = 'Getting ready...';
  let sent = 0;
  for (const file of files) {
    status.textContent = 'Sending ' + (sent + 1) + ' of ' + files.length + '...';
    try {
      const form = new FormData();
      form.append('photo', await shrink(file), 'photo.jpg');
      const reply = await fetch('/upload', { method: 'POST', body: form });
      if (!reply.ok) throw new Error(await reply.text());
      sent++;
    } catch (error) {
      status.textContent = 'Stopped: ' + error.message;
      await refresh();
      return;
    }
  }
  status.textContent = sent + (sent === 1 ? ' photo added.' : ' photos added.');
  event.target.value = '';
  await refresh();
};

refresh();
</script>
</body>
</html>
)HTML";
