<!-- FilmwërkEOS — independent fork of M-Film by HNGSeries. -->
<div align="center">
  <img src="docs/images/filmwerk-eos-hero.svg" alt="FilmwërkEOS — Analog soul. Digital precision. A new perspective on digital EOS." width="100%">
  <h1>FilmwërkEOS</h1>
  <p><strong>Film-inspired photography. On your terms.</strong></p>
  <p>A customizable, analog-inspired shooting environment for Canon EOS digital cameras.<br>Built on M-Film and Magic Lantern, with traditional film workflows and a continuous Digital mode.</p>

**[Try the EOS 60D simulator in your browser ↗](https://teezyyoxo.github.io/filmwerk-eos/)**

[![Releases](https://img.shields.io/badge/Releases-Filmw%C3%ABrkEOS-D63333?style=for-the-badge)](https://github.com/teezyyoxo/filmwerk-eos/releases)
[![License](https://img.shields.io/badge/License-GPL--2.0-141414?style=for-the-badge)](LICENSE)
[![EOS 60D release](https://img.shields.io/badge/0.3.2-EOS_60D-BCBCBC?style=for-the-badge&labelColor=141414)](https://github.com/teezyyoxo/filmwerk-eos/releases/tag/0.3.2)

[![Film stocks](https://img.shields.io/badge/Film_stocks-68-141414)](FILMS.md)
[![Shooting modes](https://img.shields.io/badge/Shooting_modes-3-D63333)](#shooting-modes)
[![Themes](https://img.shields.io/badge/Themes-7-141414)](#make-it-yours)
[![Upstream](https://img.shields.io/badge/Based_on-M--Film-141414)](https://github.com/HNGSeries/mfilm-canon-film-simulation)

[Features](#features) · [Digital mode](#digital-mode) · [Appearance](#make-it-yours) · [Cameras](#cameras) · [Installation](#installation) · [Development](#development) · [Credits](#credits-and-license)

English · [ภาษาไทย (inherited M-Film documentation)](README.th.md)
</div>

> [!IMPORTANT]
> **[FilmwërkEOS 0.3.2](https://github.com/teezyyoxo/filmwerk-eos/releases/tag/0.3.2) is for the Canon EOS 60D with firmware 1.1.1 only.** Keep the boot file, symbol file and Film OS module from the same ZIP together. Read the [60D guide](docs/60D-DIGITAL.md#checking-the-032-display-update) and [startup display field report](docs/60D-display-032.md) before testing.

## A different way to shoot

FilmwërkEOS brings the deliberate rhythm of analog photography to digital EOS hardware without making that rhythm mandatory. Choose a film stock, compose through a film-inspired viewfinder, and develop photographs when you are ready. Keep the discipline of a finite roll or shoot continuously with the same film look.

The project is an independent continuation of [M-Film](https://github.com/HNGSeries/mfilm-canon-film-simulation) by **HNGSeries**. It preserves the original film experience and extends it with greater flexibility, configurable displays and digital capture workflows. Magic Lantern remains the underlying camera platform; FilmwërkEOS is not a replacement for Canon firmware.

<p align="center"><img src="ml-dev/filmos/preview/shelf.gif" alt="Inherited M-Film animated film shelf" width="720"></p>

## Features

| Experience | What you get |
| --- | --- |
| Film shelf | 68 inherited film looks spanning color negative, slide, monochrome and cinema-inspired stocks. |
| Three shooting modes | Basic and Realistic film workflows, plus Digital on the 60D test target. |
| Film-inspired interface | Animated canisters, exposure counts, frame strips, viewfinder overlays and DSLR rear shooting display. |
| Independent appearance | Separate light/dark settings and seven palettes for menus, Live View and the rear shooting display. |
| Readout customization | Independent shooting-display fonts and supported visibility controls. |
| In-camera darkroom | Develop RAW photographs into JPEG prints, browse contact sheets and revisit rolls. |
| Capture-state recovery | Digital batch checkpoints and frame logs designed to restore film and capture state after restart. |
| Original negatives | Canon CR2 files remain the source photographs; development produces separate output files. |
| Canon integration | Retain access to Canon settings and stock operation through the established Magic Lantern workflow. |

<p align="center"><img src="docs/images/filmwerk-eos-startup.png" width="480" alt="Simulator startup screen showing FilmwërkEOS with the red brand theme"></p>

The host simulator renders this frame from the camera UI with the FilmwërkEOS menu theme selected. The startup animation uses the existing Barlow font files. Direct to camera skips it.

### The experience, in pictures

<table>
<tr>
<td width="50%"><img src="ml-dev/filmos/preview/shelf.png" alt="Film shelf"><br><strong>Choose your film.</strong><br>Browse and load a virtual stock.</td>
<td width="50%"><img src="ml-dev/filmos/preview/roll.png" alt="Roll status"><br><strong>Follow the roll.</strong><br>See the stock and exposure progress.</td>
</tr>
<tr>
<td><img src="ml-dev/filmos/preview/hud.png" alt="Film-inspired Live View"><br><strong>Compose with intent.</strong><br>Use a film-inspired shooting overlay.</td>
<td><img src="ml-dev/filmos/preview/plate.png" alt="Rear shooting display"><br><strong>Shoot through the finder.</strong><br>Use the rear LCD as a digital top plate.</td>
</tr>
<tr>
<td><img src="ml-dev/filmos/preview/developing.png" alt="In-camera development"><br><strong>Develop your negatives.</strong><br>Create JPEG prints from original RAWs.</td>
<td><img src="ml-dev/filmos/preview/prints-sheet.png" alt="Contact sheet"><br><strong>Rediscover your frames.</strong><br>Review a roll as a contact sheet.</td>
</tr>
</table>

<sub>These are inherited M-Film preview assets, credited to the upstream project. They illustrate the established workflow, not the new FilmwërkEOS camera branding or every 0.3.0 display option.</sub>

## Shooting modes

| | Basic | Realistic | Digital |
| --- | --- | --- | --- |
| Shooting experience | Simplified film | Traditional film | Continuous digital |
| Exposure capacity | 12 / 24 / 36 | 12 / 24 / 36 | No user-facing film-roll limit |
| End of roll | Completes automatically | Rewind before development | Automatic internal batch transition |
| Development | Finished roll | Rewound roll | Completed or selected partial batches |
| Original RAWs | Retained by development | Retained by development | Retained by development |
| Availability | Inherited camera targets | Inherited camera targets | EOS 60D / 1.1.1 test build |

Basic remains the default. The traditional modes retain their roll-based restrictions rather than adopting Digital behavior.

### Digital mode

**One film stock. Keep shooting. Develop when you choose.**

Digital mode removes the artificial end-of-roll interruption. Behind the scenes, exposures are grouped into batches of up to 36 for compatibility with the existing roll catalog and development pipeline. The selected stock carries over to the next batch.

```text
0/∞ → 1/∞ → 2/∞ → … → 36/∞ → 1/∞ → …
        Current batch             Next batch
```

The counter reports the current batch's completed exposures, not a lifetime or session total. A Canon DCIM folder transition may also start a new batch. Neither transition requires manually loading another virtual roll.

Select **Settings → Film mode → Digital**, then load a stock. To develop, visit **Home → Darkroom**, mark batches if desired, press **INFO**, choose a print size and confirm with **SET**. A selected partial batch is closed for development; the same stock is available for subsequent shots. Simply opening the Darkroom does not close a batch.

> [!NOTE]
> The infinity symbol represents the absence of a manual film-roll limit, not infinite storage. Card capacity, camera limits and available internal identifiers still apply. Continuous shooting and recovery under real hardware conditions remain part of the 60D validation work.

[Digital mode, card layout, module installation and recovery →](docs/60D-DIGITAL.md)

## Make it yours

The shooting experience and the menus no longer need to share the same appearance. Configure each surface independently without redesigning the original layouts.

| Surface | Appearance | Theme | Readout font |
| --- | --- | --- | --- |
| Home, Settings, shelf and Darkroom | Light / Dark | Independent | Existing menu typography |
| Live View overlay | Light / Dark | Independent | Independent |
| Rear LCD shooting display | Light / Dark | Independent | Independent |

### Seven palettes

Classic · Ocean · Forest · Violet · Sunset · Silver · FilmwërkEOS

FilmwërkEOS adds red accents and light/dark neutral tones. Classic remains the initial and reset selection. The camera maps colours to its display palette.

### Readout fonts

| Live View | Rear shooting display |
| --- | --- |
| Seven-segment | Seven-segment |
| Barlow Semibold | Barlow Condensed |
| Dot matrix | Dot matrix |
| Barlow Compact | Barlow Compact |

Live View retains the Classic, Minimal, Rangefinder and Clean styles, plus the option to disable the overlay. On the rear shooting display, adjust battery, exposure meter, frame strip, button hints and readout ink. Advanced controls include half-press illumination, decorative focusing aids and suppression of supported Canon graphics. Availability may vary by camera.

Use **Settings → Reset colours and fonts** to return to the original Dark / Classic / seven-segment appearance without deliberately clearing film or roll state. Persistence across cold boots is a validation requirement, not a completed hardware certification.

> [!TIP]
> Try a light menu with Silver, a dark Live View with Classic, and a rear display with Ocean and dot-matrix digits. The three surfaces can use different combinations.

## Film library

The inherited catalog includes 68 looks covering four film families. These examples use the existing upstream sample assets.

<table>
<tr>
<td width="33%"><img src="docs/samples/portra400.jpg" alt="Portra 400"><br><strong>Portra 400</strong></td>
<td width="33%"><img src="docs/samples/gold200.jpg" alt="Gold 200"><br><strong>Gold 200</strong></td>
<td width="33%"><img src="docs/samples/ektar100.jpg" alt="Ektar 100"><br><strong>Ektar 100</strong></td>
</tr>
<tr>
<td><img src="docs/samples/superia400.jpg" alt="Superia 400"><br><strong>Superia 400</strong></td>
<td><img src="docs/samples/velvia50.jpg" alt="Velvia 50"><br><strong>Velvia 50</strong></td>
<td><img src="docs/samples/kodachrome64.jpg" alt="Kodachrome 64"><br><strong>Kodachrome 64</strong></td>
</tr>
<tr>
<td><img src="docs/samples/cinestill800t.jpg" alt="CineStill 800T"><br><strong>CineStill 800T</strong></td>
<td><img src="docs/samples/pro400h.jpg" alt="Pro 400H"><br><strong>Pro 400H</strong></td>
<td><img src="docs/samples/trix400.jpg" alt="Tri-X 400"><br><strong>Tri-X 400</strong></td>
</tr>
</table>

**[Explore all film stocks →](FILMS.md)**

<!-- film-states:start -->
**None of the 68 film stocks is measured against the real film yet.** 65 are in the style of their film and not measured yet. 2 (Kodak HIE Infrared, Rollei Infrared 400) are impressions of infrared film: a Canon with its infrared filter in place does not record what that film does. 1 (CineStill 400T) is M-Film's own and stands for no real film. A film stock counts as measured when its colour and tone come within the pass marks of a lab scan of a roll of the real film, shot beside a Canon: [how a film stock becomes measured](docs/paired-shot.md). [Every film stock's state →](FILMS.md)
<!-- film-states:end -->

These are artistic simulations, not verified replacements for physical emulsions. The color tables and film models retain their upstream provenance and separate licensing where applicable.

## The darkroom

The on-camera darkroom develops the original CR2 files into separate JPEGs. Select a print size before development, review contact sheets, and use supported zoom controls to inspect larger prints. For an 18 MP sensor, the inherited output sizes are:

| Print size | Example dimensions |
| --- | --- |
| Small | 720 × 480 |
| Medium | 1728 × 1152 |
| Large | 2592 × 1728 |

Actual output dimensions depend on the sensor and camera memory. In-camera development does not overwrite the source RAW as part of normal development. Back up originals before testing, deleting prints or changing card software.

### Darkrooms on your computer

<p align="center"><img src="docs/images/app-rolls.jpg" alt="Upstream Darkrooms desktop application" width="720"></p>

[Darkrooms](https://github.com/HNGSeries/Darkrooms-app/releases/latest) is the original developer's separate desktop companion for full-resolution processing of M-Film rolls. It is closed-source, independently distributed and has its own licensing and usage limits. FilmwërkEOS does not include, rebrand or modify it. Compatibility with the new Digital batch workflow must be verified separately; the desktop application is not required for in-camera development.

## M-Film and FilmwërkEOS

FilmwërkEOS is a fork, not a ground-up rewrite. The original film catalog, visual system, darkroom, camera ports and Magic Lantern integration are inherited from M-Film.

| Area | M-Film 0.2.5 baseline | FilmwërkEOS 0.3.2 |
| --- | --- | --- |
| Shooting modes | Basic, Realistic | Adds Digital on 60D.111 |
| Roll organization | Finite film rolls | Adds automatic Digital batches |
| Exposure count | Finite roll progress | Adds current-batch `n/∞` |
| Appearance | Existing M-Film controls | Independent menu, Live View and rear display settings |
| Readout typography | Inherited fonts | Independent shooting-display font selection |
| Startup | Inherited startup flow | Direct-to-camera option; earlier Canon boot stage remains |
| State management | Inherited roll/settings behavior | Additional Digital checkpoint and log recovery |
| Releases | HNGSeries release stream | Separate fork release stream, beginning with 0.3.x development |

The project aims to stay compatible with upstream changes and retain the existing source layout, build process and camera-specific behavior. Fixes that are applicable upstream should remain separable from fork-specific branding and features.

## Cameras

### Hardware validation

**Primary development camera:** Canon EOS 60D, firmware 1.1.1 (`60D.111`).

| Check | Evidence / status |
| --- | --- |
| Rear shooting display and infinity counter | Photographed on earlier 60D prototypes |
| Earlier light and dark rear displays | Photographed on earlier 60D prototypes |
| Digital multi-batch capture and recovery | Simulator passed 1,001 exposures, 28 contact sheets and recovery of the active batch |
| Independent palettes and fonts after cold restart | Physical validation pending |
| Actual shutter timing, burst rollover and abrupt power interruption | Physical validation pending |
| Basic and Realistic regressions | Host coverage documented; camera regression pending |
| Direct-to-camera startup and Canon menu access | Physical validation pending for this revision |
| Shooting display between exposures | A 60D tester confirmed the previous 0.3.2 module restored the Filmwërk display between shots. Retest with the new boot files. |
| Sensor cleaning and startup animation | One 60D showed temporary ghosting and flicker during 0.3.2 testing. See the [field report](docs/60D-display-032.md). The full release ZIP still needs a camera test. |
| FilmwërkEOS startup, menu wordmark and embedded `ë` | Home and the rear readout were photographed on a 60D. Host renderer and 60D.111 module build checked. |

Build success, simulator success and physical-camera success are distinct milestones. A model listed below is not automatically certified for this fork.

### Inherited camera compatibility

**Automatic builds and official camera releases target the EOS 60D with Canon firmware 1.1.1 only.** The [browser simulator](https://teezyyoxo.github.io/filmwerk-eos/) keeps its full model selector. Other firmware targets are available through [manual builds](#manual-camera-builds).

The following table describes the M-Film baseline. FilmwërkEOS 0.3.2 still needs hardware validation. Full historical notes and upstream issue references are available in the [original M-Film camera table](https://github.com/HNGSeries/mfilm-canon-film-simulation/blob/7aad4c6/README.md#cameras) and the local [camera catalog](ml-dev/cameras.txt).

<!-- cameras:start -->
| Camera | Canon firmware | M-Film baseline | Notes | Card files |
| --- | --- | --- | --- | --- |
| EOS M | 2.0.2 | Working | Established module workflow | `mfilm-eosm-202-<version>.zip` |
| EOS 5D Mark II | 2.1.2 | Working | 0.2 darkroom unconfirmed | `mfilm-5d2-212-<version>.zip` |
| EOS 5D Mark III | 1.1.3 | Working | 0.2 module unconfirmed | `mfilm-5d3-113-<version>.zip` |
| EOS 5D Mark III | 1.2.3 | Working | 0.2 module unconfirmed | `mfilm-5d3-123-<version>.zip` |
| EOS 6D | 1.1.6 | Working | Canon display may appear during writes | `mfilm-6d-116-<version>.zip` |
| EOS 50D | 1.0.9 | Working | Latest Live View fix needs hardware confirmation | `mfilm-50d-109-<version>.zip` |
| EOS 60D | 1.1.1 | Working | Official FilmwërkEOS target | `filmwerk-eos-60d-111-<version>.zip` |
| EOS 70D | 1.1.2 | Working | Historical startup issue on one unit | `mfilm-70d-112-<version>.zip` |
| EOS 100D / SL1 | 1.0.1 | Working | Module support | `mfilm-100d-101-<version>.zip` |
| EOS 500D / T1i | 1.1.1 | Working | Display flicker/Canon write-screen caveats | `mfilm-500d-111-<version>.zip` |
| EOS 550D / T2i | 1.0.9 | Working | Module support | `mfilm-550d-109-<version>.zip` |
| EOS 600D / T3i | 1.0.2 | Working | In-camera development reported | `mfilm-600d-102-<version>.zip` |
| EOS 650D / T4i | 1.0.4 | Working | Module support | `mfilm-650d-104-<version>.zip` |
| EOS 700D / T5i | 1.1.5 | Known issue | Canon/menu overlap | `mfilm-700d-115-<version>_BETA.zip` |
| EOS 1100D / T3 | 1.0.5 | Working | Requires exact firmware | `mfilm-1100d-105-<version>.zip` |
| EOS 1200D / T5 | 1.0.2 | Testing | Startup reported, capture/develop pending | `mfilm-1200d-102-<version>_BETA.zip` |
| EOS 1300D / T6 | 1.1.0 | Testing | USB installation; port limitations | `mfilm-1300d-110-<version>_BETA.zip` |
| EOS M2 | 1.0.3 | Testing | Existing bootable card required | `mfilm-eosm2-103-<version>_BETA.zip` |
<!-- cameras:end -->

Package names are inherited build conventions, not a promise that downloads exist in the fork. All rows except the 60D have no independent FilmwërkEOS hardware validation recorded here. No support is claimed for unlisted models, including EOS 5DS/5DS R and EOS R-series cameras. EOS 5DS research is separate from this project.

## Installation

> [!WARNING]
> Experimental camera software. Verify your exact Canon model and firmware before installing. Use a charged battery, back up the entire card and keep a known-good card available. Do not use a test build for an irreplaceable shoot.

### First installation

1. Check **Canon MENU → Firmware ver.** against the camera and firmware table.
2. Obtain the exact matching package from [FilmwërkEOS releases](https://github.com/teezyyoxo/filmwerk-eos/releases) if available. For a development build, follow the documented build process instead. Do not install a package for another camera.
3. Follow the model-specific instructions in [TESTING.md](TESTING.md) to prepare the card and enable Magic Lantern boot. The standard installer uses Canon's firmware-update menu once to set up booting; some experimental ports use different methods.
4. Set Canon image quality to **RAW** or **RAW+JPEG** and disable automatic image review for the intended film experience.
5. Start the camera with the prepared card. Keep the complete matching `ML` directory, including the required color tables and font data.

### Updating an existing EOS 60D installation

For **0.3.2**, download `filmwerk-eos-60d-111-0.3.2.zip` and read `README-60D.txt` inside. On a clean, already bootable spare, copy `autoexec.bin` and the entire `ML` folder from this ZIP. Keep the original card intact for rollback. Mixing startup files from different builds can prevent Film OS from loading.

For complete package updates, follow the inherited clean-card procedure in [TESTING.md](TESTING.md) and the [upstream installation guidance](https://github.com/HNGSeries/mfilm-canon-film-simulation#updating-to-a-new-version). Finish or back up active rolls and all photographs first. Clean installations can reset settings and roll state.

### Recovery and stock operation

Use the documented model-specific removal process. On the 60D, FilmwërkEOS depends on the bootable SD card; without it the camera starts the normal Canon firmware. The Magic Lantern setup can change persistent boot flags, so removal of card files is not necessarily the same as removal of the boot flag.

Switch off, open the card door, and wait for the card activity light to stop and at least five seconds before removing the card. If a Digital logging problem occurs, stop shooting on that card, preserve a full backup and consult the [recovery guide](docs/60D-DIGITAL.md#recovery). Keep the CR2 files even if a roll log is incomplete.

## Development

### Source and build

```bash
git clone https://github.com/teezyyoxo/filmwerk-eos.git
cd filmwerk-eos
git switch main
```

The camera build uses the existing Magic Lantern checkout and pinned revision specified in [`ml-dev/setup_wsl.sh`](ml-dev/setup_wsl.sh). Follow the [porting guide](PORTING.md) and [60D build notes](docs/60D-DIGITAL.md#verification-and-build) to prepare a compatible Linux build environment. The build script modifies its Magic Lantern checkout; use a dedicated checkout, not an unrelated working tree.

```bash
bash ml-dev/build_fork.sh 60D.111
```

### Manual camera builds

1. Open [FilmwërkEOS camera](https://github.com/teezyyoxo/filmwerk-eos/actions/workflows/camera.yml) and choose **Run workflow** on **main**.
2. Pick one camera and firmware. Leave **Optional 60D release tag** blank. The `6D.116-nodark` option builds the experimental EOS 6D variant without the in-camera darkroom.
3. Download the matching artifact from the completed run. Other cameras appear under `experimental-<target>`. Extract the outer Actions archive to find the camera ZIP. A successful build only confirms that the code compiled and packaged.

### Regression testing

From the repository root, after installing the documented host dependencies:

```bash
cd ml-dev/filmos/sim
make out/brandtest out/hudtest
./out/brandtest
./out/hudtest --verify-brand
python3 appearancetest.py
python3 displaytest.py
python3 reliabilitytest.py
python3 digitaltest.py
./cardtest.sh --sanitize
```

The Digital regression covers synthetic capture, failed checkpoints, file-counter gaps, rollover, restart recovery, stock changes, development and RAW preservation. The reliability suite exercises two simulated cards, failed loads, print repair, page navigation and folder listing counts. Physical timing and memory use still need camera testing.

### Repository layout

| Path | Purpose |
| --- | --- |
| [`ml-dev/filmos/`](ml-dev/filmos/) | Film interface, HUD, themes, film library integration and darkroom |
| [`ml-dev/filmos/sim/`](ml-dev/filmos/sim/) | Host simulator and regression tests |
| [`ml-dev/fork/`](ml-dev/fork/) | Magic Lantern integration and camera-side capture logic |
| [`ml-dev/films/`](ml-dev/films/) | Film models and color resources |
| [`docs/`](docs/) | User documentation, validation and project assets |
| [`site/`](site/) | Web simulator, English/Thai preview and upstream installation guide |

### Upstream synchronization

```bash
git remote add upstream https://github.com/HNGSeries/mfilm-canon-film-simulation.git
# If upstream already exists, inspect it with git remote -v instead.
git fetch upstream
```

Keep `origin` pointed at `teezyyoxo/filmwerk-eos`. Review upstream changes in a dedicated integration branch, retain their authorship, resolve conflicts deliberately, and validate both inherited and fork-specific features before merging. Do not blindly replace the fork's main branch or publish Canon proprietary firmware.

### Release policy

[FilmwërkEOS releases](https://github.com/teezyyoxo/filmwerk-eos/releases) contain the EOS 60D 1.1.1 card ZIP and its corresponding source archive. The camera workflow publishes only for a matching `vX.Y.Z` tag or an explicit 60D release run with that tag. The version must match [VERSION](VERSION). Experimental builds, test updates and standalone color tables stay in Actions. The [simulator publishing guide](site/README.md#publishing) covers releases and manual previews.

## Roadmap

| Area | Direction / state |
| --- | --- |
| Digital shooting | Implementation present on 60D; complete physical rollover, recovery and burst testing |
| Display customization | Implementation present; validate persistence, legibility and additional granular controls |
| Brand identity | Startup animation, status bar, rear plate, About, web preview and optional brand theme implemented. Verify on the 60D LCD |
| Embedded typography | Embedded ë, text measurement, fitting and legacy-card fallback covered by host tests |
| Compatibility | Extend independent camera validation without assuming upstream test results transfer |
| Build automation | Automatic EOS 60D builds, manual experimental targets, and darkroom and display checks |
| Startup | Measure Canon screen exposure; improve the post-load transition without unsafe firmware modifications |
| Release engineering | Complete 60D.111 card ZIP and companion source archive. Physical validation of the full package remains open |

## Contributing and reporting issues

Development is welcome, especially reproducible tests on real hardware. For a camera issue include the camera model, exact Canon firmware, FilmwërkEOS commit/version, shooting mode, reproduction steps and whether the problem also occurs under stock Canon operation. When relevant, attach `ML/FILMROLL.LOG`, `ROLL_*.TXT` and redacted filenames or screenshots. Avoid sharing private photographs unnecessarily.

[Open an issue](https://github.com/teezyyoxo/filmwerk-eos/issues) (if enabled) · [Pull requests](https://github.com/teezyyoxo/filmwerk-eos/pulls) · [Testing guide](TESTING.md) · [Porting guide](PORTING.md)

## Credits and license

**FilmwërkEOS** is maintained independently by [teezyyoxo](https://github.com/teezyyoxo). **M-Film**, the original project and foundation of this work, is authored by **HNGSeries** and its contributors. FilmwërkEOS builds upon their work and the [Magic Lantern](https://www.magiclantern.fm/) project. Existing authorship, source history, copyright notices and license files are retained.

- Camera-side code: [GPL-2.0](LICENSE), subject to the existing notices and applicable third-party licenses.
- Film color resources: 53 inherited looks use adaptations of [Pat David's](https://patdavid.net) tables via [Film-Luts](https://github.com/YahiaAngelo/Film-Luts); nine use data from Andrea Volpato's [spektrafilm](https://github.com/andreavolpato/spektrafilm). These resources retain their CC BY-SA 4.0 terms.
- Barlow typography: Jeremy Tribby, SIL Open Font License; other inherited dependencies and notices are documented in [THIRD_PARTY.md](THIRD_PARTY.md).
- Darkrooms: separate proprietary software by the upstream developer, not part of the fork's GPL codebase.

Support the original project directly: [M-Film repository](https://github.com/HNGSeries/mfilm-canon-film-simulation) · [Official M-Film website](https://hngseries.github.io/mfilm-canon-film-simulation/) · [Support HNGSeries](https://buy.stripe.com/7sY14p8d93QE5Ny5M58so02).

FilmwërkEOS is an independent community project, not affiliated with or endorsed by Canon, Kodak, Fujifilm or other film and camera manufacturers. Product and film names identify the hardware and looks being referenced.

---

<div align="center">
  <strong>FilmwërkEOS</strong><br>
  <sub>ANALOG SOUL. DIGITAL PRECISION.</sub><br><br>
  <a href="https://github.com/teezyyoxo/filmwerk-eos">Project repository</a> · <a href="https://github.com/HNGSeries/mfilm-canon-film-simulation">Original M-Film</a>
</div>
