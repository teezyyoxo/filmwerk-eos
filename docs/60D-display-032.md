# EOS 60D · Sensor cleaning image after startup

**FilmwërkEOS 0.3.2 · Canon firmware 1.1.1 · Monitoring**

On one EOS 60D, the sensor icon and “Sensor cleaning” stayed faintly visible after startup. The photographer saw them on both Home and the rear shooting display. **Both screens were clear after another power cycle.** The effect has not been reproduced consistently, and its cause is unknown.

The same photographer also saw Canon’s shooting screen and the cleaning screen alternate briefly. The flicker stopped on its own. Whether the two observations share a cause is unknown.

## What to look for

These reconstructions use the FilmwërkEOS simulator and the project’s 60D back panel. Both show Gold 200 in Digital mode at frame 12 of batch 004. The first illustration adds a faint copy of the startup graphic to show where it appeared.

### Home during the incident

The sensor outline crosses **Change film**. Look for the faint lettering just above **Darkroom**.

![Reconstructed EOS 60D Home screen with a faint sensor outline and Sensor cleaning text across the middle](images/60d-032-home-ghost.png)

### Shooting display after the power cycle

The area between the exposure settings and the meter is clear. The dim, unused segments inside the digits are part of the seven-segment design.

![Clean EOS 60D rear shooting display showing 1/200 second, f/1.8 and frame 12, with no cleaning overlay](images/60d-032-shooting-clear.png)

## What the simulator checked

In a two-buffer simulation, switching buffers during cleaning could leave the graphic in the inactive buffer. When that buffer returned to the screen, Home and the shooting display each restored all 720 × 480 pixels on redraw. The check did not reproduce a persistent ghost. Physical LCD behavior and the timing of Canon’s own redraws remain unverified.

## If it happens again

1. Note whether the image stays still or the screens alternate. Record which screens are affected, whether the LCD started dark and whether **Direct to camera** was on.
2. If **Advanced → Debug log** was enabled, save the relevant section of `ML/FILMROLL.LOG`. Include `60D boot: cover`, any `60D plate` entries and any buffer changes. [How to read the startup values](60D-DIGITAL.md#checking-the-032-display-update)
3. Record whether the image clears on the next normal power cycle. Include the ZIP name and, if available, the checksums for `autoexec.bin`, `ML/modules/60D_111.sym` and `ML/modules/filmos.mo` in a [report](https://github.com/teezyyoxo/filmwerk-eos/issues).
