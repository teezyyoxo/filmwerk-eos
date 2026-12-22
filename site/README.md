# FilmwërkEOS web preview

[Open the FilmwërkEOS simulator](https://teezyyoxo.github.io/filmwerk-eos/). It starts on the Canon EOS 60D. Use `?camera=eosm` to try a different layout. The menu and darkroom code run as WebAssembly. Switching models starts a new temporary card.

The site credits @teezyyoxo, HNGSeries for the original M-Film, Magic Lantern, and the film and type designers. The camera release link goes to the 60D files. The upstream installer, payment flow and downloads are excluded from the public artifact.

## Publishing

### Stable releases

Starting with **0.3.3**, publishing the latest stable GitHub Release automatically updates [the simulator](https://teezyyoxo.github.io/filmwerk-eos/) after its checks pass. The tag must match `VERSION` (for example, `0.3.3` or `v0.3.3`). Keep the [Pages workflow](../.github/workflows/pages.yml) in the release commit. Relevant pushes to main and pull requests run checks only. Drafts, prereleases and bare tags do not publish the simulator.

The release event sends the tag and commit to the Pages workflow on `main`, the branch allowed to deploy. The [camera workflow](../.github/workflows/camera.yml) sends the same event explicitly when it publishes with `GITHUB_TOKEN`. The build verifies the commit and version, uses the tagged sources, and checks GitHub’s latest stable tag again before deploying. A failed check leaves the previous site live. Find both runs under [Actions](https://github.com/teezyyoxo/filmwerk-eos/actions/workflows/pages.yml).

### Manual previews

1. Open [FilmwërkEOS web preview](https://github.com/teezyyoxo/filmwerk-eos/actions/workflows/pages.yml), select **Run workflow** and keep the workflow branch on **main**.
2. Enter the branch, tag or full commit SHA containing the simulator to preview. Leave it blank to use main. The source must be available on GitHub.
3. Leave **Publish the verified preview to Pages** unchecked for a test run. Check it to replace the public simulator after tests pass.

A preview uses the same public URL until the next successful stable release or manual deployment. To switch back sooner, publish the latest compatible release tag manually. Neither action changes the camera release. Keep asset URLs relative to the project path `/filmwerk-eos/`.

While main is on 0.3.2, Pages uses the [pinned 0.3.3 browser sources](https://github.com/teezyyoxo/filmwerk-eos/tree/55f5dbcab0ae659aadf6eb402b369bb6a79076d8/ml-dev/filmos) for the Digital preview. This is a browser build only. Use main for the web shell and camera releases. Once main contains the Digital UI the workflow uses those sources directly.

## Digital mode in 0.3.3

The default is **Canon EOS 60D**. From the shelf press Delete for Home, then INFO for Settings. Set **Film mode → Digital**. Use MENU to return to Home and open the shelf. INFO pins or unpins a film, up/down switches shelves and SET loads the film. Use Space to shoot. After 36 shots, the next exposure starts a new batch with the same stock. Open the loaded film from Home to see recent shots or develop that batch.

The virtual card, pins and settings last for this page session. Reloading or switching camera models creates a fresh session. The simulator uses generated CR2s and does not test camera boot, physical card recovery or shutter timing.

## Run it here

To reproduce the live 0.3.3 preview in a clean scratch copy of main at 0.3.2, first run the source selection step from the workflow. It extracts VERSION and browser build inputs into that copy. Building straight from 0.3.2 gives the earlier UI. With the matching sources in place, run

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

Run `node ml-dev/filmos/web/digitaltest.mjs site` with the browser dependencies below. It checks Gold 200 on the 60D, cancellation, frame 37, development of the second batch, the switch back to Basic and mode availability on the EOS M.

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

## Browser checks

Run `node site/tests/preview.mjs` and `node ml-dev/filmos/web/i18ntest.mjs site` for the default camera, deep links and English/Thai text. A session uses generated RAW files and the same film tables as the darkroom. The included sample stills provide the Live View scene. Browser tests cannot measure physical display latency or verify a camera installation.
