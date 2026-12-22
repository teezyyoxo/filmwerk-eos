# Digital mode on the Canon EOS 60D

FilmwërkEOS 0.3.2 targets **60D.111**, the EOS 60D running Canon firmware **1.1.1**. Basic remains the default. The Digital option appears in **Settings → Film mode**.

## Shooting and development

1. Set Canon image quality to RAW or RAW+JPEG. Select **Digital**. If a film is already loaded, the camera starts a fresh batch with that stock and keeps the previous roll available in the Darkroom. Otherwise choose a film from the shelf.
2. Shoot normally. After frame 36 the next exposure starts frame 1 of the next batch. A change of Canon DCIM folder also starts a new batch. The shooting display and Live View HUD show completed shots in the current batch as `0/∞`, `1/∞`, and so on. After `36/∞`, the next shot displays `1/∞` in the new batch. The stock stays selected across batches and restarts. Use **Home → Change film** to select another.
3. Open **Home → Darkroom** whenever you want prints. Press **SET** to mark individual batches, or leave them unmarked to select all waiting batches on the displayed page. Your marks persist when you change pages. Press **INFO**, check the number of batches on this page and the number of frames to process, choose the print size, then press **SET** to confirm. You can include a partially exposed batch. If selected, it closes and the same stock is ready for the next shot. Opening the Darkroom alone leaves the batch open.
4. **PLAY** searches across pages for available prints. Turn the wheel on a contact sheet to browse batches across page boundaries. Each batch has its own contact sheet. The Darkroom offers prints-only deletion for Digital batches, including after you switch back to Basic or Realistic.

## Display settings

In Settings, **Menu appearance** controls the M-Film pages and **Live View appearance** controls the shooting overlay. **Shooting display → Display appearance** controls the rear LCD when you use the optical finder. Choose the Live View font in Settings and the rear readout font in Shooting display. Select Menu theme, Live View theme and Display theme independently. **Reset colours and fonts** restores Dark, Classic and seven-segment. Your film, batch and layout settings are kept.

For the quickest return to a loaded film, choose **Advanced → Start screen → Direct to camera** (formerly Off). On the next power-up the module skips its startup UI and begins normal shooting as soon as it is ready. Canon controls the LCD before Magic Lantern and the M-Film module load.

### Checking the 0.3.2 display update

Back up the complete working card and keep it intact. For the [0.3.2 release](https://github.com/teezyyoxo/filmwerk-eos/releases/tag/0.3.2), read `README-60D.txt` in the full card ZIP. On a clean, already bootable spare, copy `autoexec.bin` and the entire `ML` folder together. Return to the original card to roll back.

The smaller developer test ZIP assumes a duplicate card with the font, film data and module settings already present. Only on that duplicate, replace all three startup files together from the same test ZIP.

- `autoexec.bin`
- `ML/modules/60D_111.sym`
- `ML/modules/filmos.mo`

Keep automatic cleaning enabled. Use the optical finder, load a Digital film, enable the rear shooting display and startup animation, and leave **Direct to camera** off. Power up with the LCD open and facing you. Let cleaning finish without touching the shutter.

The new boot code covers the first idle shooting screen it can access. A white sensor symbol and “Sensor cleaning” appear on black while Canon reports cleaning. If cleaning has already finished, the screen stays black until the animation. The animation hands off to the Filmwërk shooting display. Canon can still draw before Magic Lantern initializes. If the LCD was switched off with INFO before shutdown, the code leaves it dark through cleaning and requests one wake for the animation. The interactive shelf still uses Canon’s menu mode.

With **Advanced → Debug log** enabled, find `60D boot: cover` in `ML/FILMROLL.LOG`. A cover value of 1 means the animation inherited the screen, 0 means normal startup, and −1 means the cover was interrupted or timed out. A sweep value of 2 means the indicator was drawn, 1 means cleaning was detected without drawing it, and 0 means no cleaning signal was observed. A wake value of 1 means a wake was requested.

Compare a cold start with the animation and a separate start using **Direct to camera**, which skips the animation. Try a single shot and a short burst through the optical finder. Check for a flash of Canon’s settings as the LCD wakes and again about half a second later. The log records `60D plate visible` and `60D plate reclaimed`. Check MENU, Q, INFO, playback, a half-press during startup, Live View and power-off.

For the Trap Focus check, start in manual focus and open Canon’s AF mode dialog during power-up. Hold the dialog open through startup. Canon can interrupt the animation. There should be no Trap Focus notification or simulated half-press. Close the dialog and wait for the shooting display. A fresh AF mode dialog in manual focus should toggle Trap Focus once. Restore your previous setting after testing. The guard preserves the setting already saved on the card.

If “Sensor cleaning” remains visible over the next screen, see the [illustrated 60D field report](https://github.com/teezyyoxo/filmwerk-eos/blob/0.3.2/docs/60D-display-032.md). It includes the startup details to save if the issue returns.

### Checking the branding update on the camera

**Historical 0.3.0 candidate only.** Skip to [card layout](#card-layout-and-capture-state) if you are using 0.3.2. The older two-file procedure below is incompatible with the 0.3.2 startup changes.

Use a duplicate of a working 60D.111 FilmwërkEOS/M-Film card. Verify **EOS 60D** and **Firmware Ver. 1.1.1** in Canon’s menu. The update uses the installed Magic Lantern boot files, existing film data and module settings. Its two card files are `ML/modules/filmos.mo` and `ML/data/FOSFONT.BIN`. Updating this card requires neither the firmware-update menu nor formatting.

**Candidate built on December 11, 2026.** The local ARM module uses the branding working tree based on `fe088c2`, Magic Lantern `ed3e7c0dfacfdeaf3349dee73edf9e3621217462`, and Arm GNU 13.3.Rel1. The macOS build invoked the upstream module Makefile with `FILMOS_PLATFORM=60D.111` and `FATAL_WARNINGS=y`. It generated module information strings from the module README locally because docutils was unavailable. All 105 imports resolved against the reference card’s `60D_111.sym`. No export collisions or ARM unwind sections were found. The loader and physical camera have yet to run this candidate.

| File | Bytes | SHA-256 |
| --- | ---: | --- |
| `ML/modules/filmos.mo` | 313464 | `2858a2c617cf63e155c0548242facca4e6f4d6135ff0c95e7e1f7940a8436d4c` |
| `ML/data/FOSFONT.BIN` | 88452 | `2c99875092671555185d7693949ba25016b11b5e206f2630704a5b1d4bfda34b` |

**Install this candidate on the duplicate card.** For macOS, start in the repository root, with the duplicate mounted at `/Volumes/EOS_DIGITAL`. Use the ZIP whose SHA-256 matches the build report. This procedure checks both payload hashes and the reference symbol file before copying. It also saves the original module and font together in a fresh backup directory and prints its path.

```bash
(
  set -eu
  card=/Volumes/EOS_DIGITAL
  package=ml-dev/out/filmwerk-eos-60d-111-0.3.0-branding-update.zip
  update=$(mktemp -d)
  unzip -q "$package" -d "$update"
  (cd "$update" && shasum -a 256 -c SHA256SUMS)
  (cd "$update" && shasum -a 256 -c <<'HASHES'
2858a2c617cf63e155c0548242facca4e6f4d6135ff0c95e7e1f7940a8436d4c  ML/modules/filmos.mo
2c99875092671555185d7693949ba25016b11b5e206f2630704a5b1d4bfda34b  ML/data/FOSFONT.BIN
HASHES
  )
  (cd "$card" && echo '7dbda3287b1a83d1b2c69df6066e4950081057b5f2e4f27bfe1420e23f61564e  ML/modules/60D_111.sym' | shasum -a 256 -c -)
  backup=$(mktemp -d "$HOME/filmwerk-60d-backup.XXXXXX")
  cp "$card/ML/modules/filmos.mo" "$card/ML/data/FOSFONT.BIN" "$backup/"
  printf 'Rollback files: %s\n' "$backup"
  for file in ML/data/FOSFONT.BIN ML/modules/filmos.mo; do
    cp "$update/$file" "$card/$file"
    cmp "$update/$file" "$card/$file"
  done
  diskutil eject "$card"
)
```

**Physical test record.** Record the module hash, firmware and pass/fail for each item. Stop on a hang, reset, corrupted display or failed write and restore the backup.

1. With the boot animation enabled and a non-direct start selected, cold boot. Check that both dots of ë are legible, EOS is red and the controls respond. Repeat with Direct to camera. Record how long the early Canon screen is visible and verify access to Canon settings and playback.
2. Select FilmwërkEOS on one surface at a time, leaving the others on different palettes. Check light/dark contrast, both shooting readouts, low-battery text and the frame strip. Power-cycle and verify all three selections. Reset colours and fonts and compare the roll and count before and after.
3. Shoot RAW in Basic and Realistic. Verify finite roll counting and the expected wind/rewind or finish behavior. In Digital, cross frames 36 and 37 on the same stock. Verify `36/∞` then `1/∞` on the rear display and Live View, including a burst across the boundary.
4. Restart with the same card, compare the selected stock, batch and count, and develop the batches. Match each frame entry in `DCIM/*/ROLL_*.TXT` to a distinct CR2. Check the JPEGs and contact sheets against the log and keep the original RAWs. Save `ML/FILMROLL.LOG` and LCD photos with the test record.

**Rollback.** Power off and wait for card activity to finish before removing the card. The untouched original card is the quickest way back. To restore the duplicate, set `backup` to the directory printed above and run the following with the duplicate in the reader.

```bash
(
  set -eu
  card=/Volumes/EOS_DIGITAL
  cp "${backup:?Set backup to the printed backup directory}/filmos.mo" "$card/ML/modules/filmos.mo"
  cp "$backup/FOSFONT.BIN" "$card/ML/data/FOSFONT.BIN"
  cmp "$backup/filmos.mo" "$card/ML/modules/filmos.mo"
  cmp "$backup/FOSFONT.BIN" "$card/ML/data/FOSFONT.BIN"
  diskutil eject "$card"
)
```

## Card layout and capture state

Canon writes the original CR2s in its numbered DCIM folders. M-Film writes a neighboring `ROLL_nnn.TXT` with the stock key, Digital marker and one-based frame entries. It writes the previews and contact sheet under `ML/DARKROOM/Rnnn` and developed JPEGs in a separate tagged DCIM folder. When the date-based names are occupied, the fallback is `DCIM/PRINTnnn`.

The camera uses the existing film simulations, RAW decoder and print pipeline. Each batch fits inside the existing 40-frame allocation and six-column contact sheet. The darkroom holds up to 48 roll records at once. Turn the wheel past the last or first row to change pages. Mark and develop one page at a time. The card format has 999 roll IDs. If they are all occupied, the camera reports a logging error. Archive the card and continue on a fresh prepared card.

Magic Lantern retains its module settings in `filmos.cfg`. Digital additionally records the active mode, stock, batch, DCIM folder and starting Canon file number in alternating checksummed `ML/SETTINGS/DIGITAL0.BIN` and `DIGITAL1.BIN` files. These change when the batch changes. Each exposure appends to the roll log. At startup the firmware reads the newest valid checkpoint and replays complete log entries to restore the count and file cursor. A burst crossing a batch boundary keeps its original Canon filenames.

## Recovery

- **After an ordinary power cycle**, leave the same card in the camera. The selected stock and open batch resume. Check the stock and batch number on Home. A full batch advances on the next shot.
- **If Home shows Logging paused**, stop shooting and check the card. The camera retries after three seconds. Select the warning and press **SET** to retry immediately. Verify the active stock and batch before continuing. If the warning persists, follow the backup steps below.
- **If the camera reports a counter gap**, review the files and logs on a backup. After a large counter jump, a forward folder change or a restart with a mismatched counter, the camera waits for writes to settle and logs matching CR2 or JPEG filenames. Missing numbers are skipped.
- **After an interrupted development**, mark the batch in Darkroom and develop it again. The Darkroom skips frames with a matching preview and JPEG. It checks the preview size, header and frame number, and the JPEG start and end markers. These checks can miss damage inside the image. If a print still looks wrong, delete only the batch’s prints and redevelop from the CR2s.
- **After a logging error, missing batch message or unexpected power loss**, stop shooting on that card. Switch the camera off, open the card door and wait for the activity light to go out and at least five seconds before removing it. Copy the entire card to a computer, including DCIM, ML/SETTINGS and ML/DARKROOM. Work on a duplicate. Match each numbered log entry to its CR2 in the corresponding DCIM folder. A CR2 whose final log entry never reached the card is still an original photo. Keep it and recover it directly with a RAW converter.
- **To resume when the saved state is unusable**, retain the backup and the original logs. On a writable card with free space, select Digital and load the intended stock again. This starts a fresh, unused batch. If the camera cannot read DCIM or has exhausted its roll IDs, use a fresh prepared card and keep the affected card for recovery.
- **To return to the previous camera build**, power down and use your known-good M-Film card or a backup of it. Keep the Digital card intact. Older builds can lack its Digital RAW-deletion protection.

## Verification and build

From `ml-dev/filmos/sim`, run `python3 reliabilitytest.py`, `python3 digitaltest.py` and `bash cardtest.sh --sanitize`. The reliability suite tests card isolation, print repair, page selection, folder reads and failed film loads. The Digital test compiles the camera capture and recovery routines with simulated Canon file-counter and card I/O, then drives the existing desktop Darkroom with scripted keys. It checks 36, 37, 41, 101 and 1,001 exposures, a DCIM rollover, failed and short checkpoint writes, gaps, stale counters, restart without saved module settings, a stock change, catalog paging, full and partial contact sheets, and preservation of all linked test CR2s. Basic and Realistic still end their 36-frame rolls. The simulator uses generated test RAWs. Physical shutter timing, battery removal during a card write, camera memory pressure and boot behavior require a 60D for verification.

The camera build uses `bash ml-dev/build_fork.sh 60D.111` with the Magic Lantern revision pinned in `ml-dev/setup_wsl.sh`. The companion source archive includes the pinned checkout and the M-Film build inputs. On a Linux host with the dependencies listed in that script, create `$HOME/ml`, set `ML_SRC` to the absolute path of the extracted `magiclantern_simplified` directory and run the build script from `mfilm`. The build modifies that checkout. Redistributable camera code and separately licensed data carry their existing license texts and notices.


For a fresh Linux 60D.111 build, create a developer update with `python3 ml-dev/tools/package_60d_update.py ml-dev/out/fork-60D.111`. It contains the matching boot file, symbols, module and notices. It assumes the card already has the correct font and film data. The packager verifies the archive against its inputs and prints its SHA-256 and output path. Build timestamps can change the hashes on a rebuild.
