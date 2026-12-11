# FilmwërkEOS web preview

The simulator uses the camera UI compiled to WebAssembly. The page links to FilmwërkEOS releases. The inherited installation guide, downloads, social accounts and donation flow belong to M-Film by HNGSeries. Darkrooms remains a separate upstream product.

The fork’s project-site path is `/filmwerk-eos/`. The Pages workflow builds and tests the preview on eligible changes. Publishing the fork requires a manual dispatch on `main` with `deploy` selected and GitHub Pages configured for Actions. Live deployment has not been verified.

## Run it here

```bash
ml-dev/filmos/web/build.sh
```

```bash
python3 -m http.server -d site 8000
```

then open http://localhost:8000. Building needs clang, lld, `wasi-libc`,
`libclang-rt-18-dev-wasm32` and `binaryen` (Ubuntu packages), and numpy for
the films' colour tables. It fetches the Film-Luts LUTs once
(`ml-dev/films/getluts.py`, about 40 MB); `MFILM_PLAIN=1` builds without them,
for a try on a computer that can't, with those films' colour mixed from their look.

## Does it still develop?

`ml-dev/filmos/web/pagetest.mjs` uses the built page as a visitor does, in a
headless browser: it loads a roll of Portra 400, shoots it and develops it, and
fails unless every frame comes out of the darkroom with its colour table. When
the Film-Luts tables were built, a roll of Portra 160 goes through too. CI runs
it after every build of the page (`pages.yml`), and a page that fails it twice
isn't published (#143).

```bash
npm install --no-save playwright && npx playwright install chromium
```

```bash
node ml-dev/filmos/web/pagetest.mjs site
```

With Chrome or Edge already on the computer, `playwright-core` and
`MFILM_BROWSER=chrome` (or `msedge`) do without the download.

## What to replace

- **The cameras**: every camera M-Film runs on is in `js/bodies.js`, each a
  photo of its back in `img/backs/<id>.webp` (`PHOTOS`): 1400 px wide, the
  background cut away, room left above the body for the shutter button. Its
  screen is the glass in the photo's pixels (a 4:3 screen letterboxes the
  3:2 picture), and each control the film OS uses is a page button sitting
  unseen over the photo's own (`.cam.photo` in `css/site.css`), lighting up
  when pointed at or pressed. A new photo needs the screen and the buttons
  measured again. Without a photo a body is drawn from its family's shape
  (Rebel, 60D/70D/6D, 5D/50D; the EOS M `img/eosm-back.svg`). `web_config`
  tells the film OS which camera it is: its name, a DSLR (top plate until the
  LV button), a swivel screen, exposure simulation.
- **LiveView**: `media/liveview.mp4`, a short loop, plays under the screen if
  it is there. Without it, the stills in `img/samples/` drift by instead.
- **Developing pace**: the browser develops far faster than the camera; the
  film OS is held to about a second a frame (`web_dev_pace` in `web.c`).

## Files

- `js/camera.js` runs `fos/mfilm.wasm`: its screen onto a canvas, the keys
  into it, the shutter. `fos_port_sleep` waits on the page through Binaryen's
  Asyncify, so the film OS's own loop runs as on the camera.
- `js/wasi.js` is the memory card: an in-memory file system behind the WASI
  calls of `mfilm.wasm` and `mkcr2.wasm`. Everything shot is lost on reload.
- `fos/tables/LOOKnn.LUT` are the films' colour tables, the same bytes as in a
  camera's `ML/DARKROOM` (`ml-dev/filmos/tools/gentables.py`). The darkroom
  makes none itself, so `js/camera.js` puts a film's table on the card when a
  roll of it is loaded, and developing waits for it on a slow connection.
- `js/liveview.js` is what the sensor sees, and the photo each frame is made from.
- `js/download.js` is the download: camera, pay what you want (US$0–99). Over $0 it asks the Darkrooms
  licence server (`/v1/donate`) for a Stripe Checkout page of that amount; Stripe comes back with `?thanks=1`.
  Its camera list follows `ml-dev/cameras.txt`.
- `install.html` / `js/install.js`: installing, step by step, for the camera picked there.
- `js/main.js` wires the buttons, the dial, the keyboard and the guide; `js/i18n.js` has the English and Thai.
