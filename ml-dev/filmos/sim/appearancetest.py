"""Exercise the three theme selectors and reset using Settings on the host simulator."""
import os
from pathlib import Path
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent
subprocess.run(["make", "-s", "out/sim-san"], cwd=HERE, check=True)

# Start on Home. Leave Live View dark with Ocean and the Barlow readout.
# Select the seventh palette independently on the menu and the rear display.
keys = ["info"] + ["down"] * 8 + ["set", "down", "down", "set", "down", "set", "down"]
keys += ["right"] * 6 + ["down", "set", "set", "down"] + ["right"] * 6
with tempfile.TemporaryDirectory() as temp:
    scene = Path(temp) / "settings.txt"
    for mode in range(3):
        for reset in (False, True):
            events = keys + (["menu", "down", "set"] if reset else [])
            scene.write_text("roll 1 12 36 4\nopen home\n" +
                             "".join(f"{700 + i * 800} {key}\n" for i, key in enumerate(events)) +
                             f"{1500 + len(events) * 800} end\n")
            result = subprocess.run(["out/sim-san", scene, "-"], cwd=HERE, text=True,
                                    env=dict(os.environ, FOS_MODE=str(mode), FOS_REPORT_APPEARANCE="1"),
                                    stderr=subprocess.PIPE, check=True)
            expected = ("themes 0 0 0, light 0 0 0, fonts 0 0" if reset else
                        "themes 6 1 6, light 1 0 1, fonts 1 0")
            assert f"{expected}, mode {mode}, shot 12" in result.stderr, result.stderr[-1000:]
print("Settings: independent palettes, appearance, fonts and reset passed in all three modes")
