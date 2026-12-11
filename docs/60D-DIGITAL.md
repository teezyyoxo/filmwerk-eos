# Digital mode on the Canon EOS 60D

This build targets **60D.111**, the EOS 60D running Canon firmware **1.1.1**. Basic remains the default. The Digital option appears in **Settings → Film mode**.

## Shooting and development

1. Set Canon image quality to RAW or RAW+JPEG. Select **Digital**. If a film is already loaded, the camera starts a fresh batch with that stock and keeps the previous roll available in the Darkroom. Otherwise choose a film from the shelf.
2. Shoot normally. After frame 36 the next exposure starts frame 1 of the next batch. A change of Canon DCIM folder also starts a new batch. The shooting display and Live View HUD show completed shots in the current batch as `0/∞`, `1/∞`, and so on. After `36/∞`, the next shot displays `1/∞` in the new batch. The stock stays selected across batches and restarts. Use **Home → Change film** to select another.
3. Open **Home → Darkroom** whenever you want prints. Press **SET** to mark individual batches, or leave them unmarked to select all waiting batches on the displayed page. Press **INFO**, choose the print size, then press **SET** to confirm. You can include a partially exposed batch. If selected, it closes and the same stock is ready for the next shot. Opening the Darkroom alone leaves the batch open.
4. **PLAY** opens the prints. Each batch has its own contact sheet. The Darkroom offers prints-only deletion for Digital batches, including after you switch back to Basic or Realistic.

## Display settings in 0.3.0

In Settings, **Menu appearance** controls the M-Film pages and **Live View appearance** controls the shooting overlay. **Shooting display → Display appearance** controls the rear LCD when you use the optical finder. Choose the Live View font in Settings and the rear readout font in Shooting display. Select Menu theme, Live View theme and Display theme independently. **Reset colours and fonts** restores Dark, Classic and seven-segment. Your film, batch and layout settings are kept.

For the quickest return to a loaded film, choose **Advanced → Start screen → Direct to camera** (formerly Off). On the next power-up the module skips its startup UI and begins normal shooting as soon as it is ready. Canon controls the LCD before Magic Lantern and the M-Film module load.

### Checking the module update on the camera

Use an existing bootable M-Film card for a 60D running 1.1.1. With the card in a reader, replace `ML/modules/filmos.mo` with the file at that path in the 0.3.0 module update. Eject the card and power the camera on. The module reads the existing card assets and boot files.

1. Set the menus to Light with Ocean, Live View to Dark with Violet, and the shooting display to Light with Sunset. Pick different readout fonts for the two shooting displays. Check both with a loaded film, then power-cycle and check again.
2. Select Direct to camera in Advanced, power-cycle with the same card and check how long Canon's screen is visible. From M-Film Settings, open the Canon menu to verify normal access.
3. In Digital mode, take a RAW and check that the counter advances. Restart with the same card and compare the stock, batch and count. Reset colours and fonts in Settings and verify that the batch and count are preserved.

The supplied 60D photos confirm the earlier build's rear counter and light and dark screens. Appearance persistence, actual palette colours and startup timing for 0.3.0 still need a physical camera check. The 60D loads M-Film from its bootable SD card. With the card removed it starts Canon's firmware.

## Card layout and capture state

Canon writes the original CR2s in its numbered DCIM folders. M-Film writes a neighboring `ROLL_nnn.TXT` with the stock key, Digital marker and one-based frame entries. It writes the previews and contact sheet under `ML/DARKROOM/Rnnn` and developed JPEGs in a separate tagged DCIM folder. When the date-based names are occupied, the fallback is `DCIM/PRINTnnn`.

The camera uses the existing film simulations, RAW decoder and print pipeline. Each batch fits inside the existing 40-frame allocation and six-column contact sheet. The darkroom holds up to 48 roll records at once. Turn the wheel past the last or first row to change pages. Mark and develop one page at a time. The card format has 999 roll IDs. If they are all occupied, the camera reports a logging error. Archive the card and continue on a fresh prepared card.

Magic Lantern retains its module settings in `filmos.cfg`. Digital additionally records the active mode, stock, batch, DCIM folder and starting Canon file number in alternating checksummed `ML/SETTINGS/DIGITAL0.BIN` and `DIGITAL1.BIN` files. These change when the batch changes. Each exposure appends to the roll log. At startup the firmware reads the newest valid checkpoint and replays complete log entries to restore the count and file cursor. A burst crossing a batch boundary keeps its original Canon filenames.

## Recovery

- **After an ordinary power cycle**, leave the same card in the camera. The selected stock and open batch resume. Check the stock and batch number on Home. A full batch advances on the next shot.
- **After an interrupted development**, return to Darkroom, mark the affected batch and develop it again. The existing pipeline skips frames whose output files are already present. If a print looks truncated, use the Digital batch’s prints-only deletion and redevelop from its CR2s.
- **After a logging error, missing batch message or unexpected power loss**, stop shooting on that card. Switch the camera off, open the card door and wait for the activity light to go out and at least five seconds before removing it. Copy the entire card to a computer, including DCIM, ML/SETTINGS and ML/DARKROOM. Work on a duplicate. Match each numbered log entry to its CR2 in the corresponding DCIM folder. A CR2 whose final log entry never reached the card is still an original photo. Keep it and recover it directly with a RAW converter.
- **To resume when the saved state is unusable**, retain the backup and the original logs. On a writable card with free space, select Digital and load the intended stock again. This starts a fresh, unused batch. If the camera cannot read DCIM or has exhausted its roll IDs, use a fresh prepared card and keep the affected card for recovery.
- **To return to the previous camera build**, power down and use your known-good M-Film card or a backup of it. Keep the Digital card intact. Older builds can lack its Digital RAW-deletion protection.

## Verification and build

From `ml-dev/filmos/sim`, run `python3 digitaltest.py` and `./cardtest.sh --sanitize`. The Digital test compiles the camera capture and recovery routines with simulated Canon file-counter and card I/O, then drives the existing desktop Darkroom with scripted keys. It checks 36, 37, 41, 101 and 1,001 exposures, a DCIM rollover, restart without saved module settings, a stock change, catalog paging, full and partial contact sheets, and preservation of all linked test CR2s. Basic and Realistic still end their 36-frame rolls. The simulator uses generated test RAWs. Physical shutter timing, battery removal during a card write, camera memory pressure and boot behavior require a 60D for verification.

The camera build uses `bash ml-dev/build_fork.sh 60D.111` with the Magic Lantern revision pinned in `ml-dev/setup_wsl.sh`. The companion source archive includes the pinned checkout and the M-Film build inputs. On a Linux host with the dependencies listed in that script, create `$HOME/ml`, set `ML_SRC` to the absolute path of the extracted `magiclantern_simplified` directory and run the build script from `mfilm`. The build modifies that checkout. Redistributable camera code and separately licensed data carry their existing license texts and notices.
