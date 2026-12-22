"""Package one matched 60D boot, symbol and Film OS set for an existing test card."""
import argparse
from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZIP_DEFLATED, ZipFile

ROOT = Path(__file__).resolve().parents[2]

GUIDE = """FilmwërkEOS {version}  |  Canon EOS 60D firmware 1.1.1 only
Trap Focus startup test for an existing bootable FilmwërkEOS card

Use a spare duplicate of your working 0.3.1 or earlier 0.3.2 test card.
Back up the complete card first. The duplicate needs the matching Barlow
font, the film data and ML/SETTINGS/filmos.en from the working card.
Keep the original card untouched. Use a charged battery.

Extract on your computer. Copy all three files below to the same paths on
the duplicate. Keep them together. A module-only update will not work.

    autoexec.bin
    ML/modules/60D_111.sym
    ML/modules/filmos.mo

Keep your other files, including your photos, logs, font and settings.
Verify the three copied files against SHA256SUMS before ejecting the card.
No formatting, setup FIR or Canon firmware update is involved.

Keep Canon auto sensor cleaning on. Use the optical finder, a loaded
Digital film, the rear display and the startup animation. Disable Direct
to camera for this test. Power up without touching the shutter. Check for
black, a sensor cleaning indicator while cleaning is detected, the
animation and the shooting display. Canon can still draw before Magic
Lantern starts. A dark LCD can stay off until the animation.

For a second boot in manual focus, open the AF mode dialog during startup.
Canon may show the dialog and skip the animation. Expect no Trap Focus
message or automatic half-press, even if the dialog stays open. Close it
and wait for the shooting screen. Opening it again in manual focus now
toggles Trap Focus normally. If testing that shortcut, restore your prior
setting afterward. This update preserves any setting saved on the card.

See 60D-DIGITAL.md for checks and the optional debug log. Test a single
shot and a burst to confirm the shooting display still returns cleanly.
To roll back, return to the untouched card or restore all three original
files together from the same backup.
"""


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path, help="60D.111 build directory containing ML/")
    args = parser.parse_args()
    modules = args.build / "ML/modules"
    files = {
        "autoexec.bin": args.build / "autoexec.bin",
        "ML/modules/60D_111.sym": modules / "60D_111.sym",
        "ML/modules/filmos.mo": modules / "filmos.mo",
        "LICENSE.txt": ROOT / "LICENSE",
        "Barlow-OFL.txt": ROOT / "ml-dev/filmos/fonts/OFL.txt",
        "THIRD_PARTY.md": ROOT / "THIRD_PARTY.md",
        "60D-DIGITAL.md": ROOT / "docs/60D-DIGITAL.md",
    }
    version = (ROOT / "VERSION").read_text().strip()
    dest = ROOT / "ml-dev/out" / f"filmwerk-eos-60d-111-{version}-startup-test.zip"
    dest.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=dest.parent) as temp:
        archive = Path(temp) / dest.name
        for path in files.values():
            if not path.is_file():
                parser.error(f"missing {path}")
        members = {name: path.read_bytes() for name, path in files.items()}
        symbols = members["ML/modules/60D_111.sym"].splitlines()
        module = members["ML/modules/filmos.mo"]
        hooks = (b"filmboot_finish", b"filmboot_ready")
        if (not all(any(line.split()[-1:] == [hook] for line in symbols)
                    and hook + b"\0" in module for hook in hooks)
                or version.encode() + b"\0" not in module
                or b"Sensor cleaning\0" not in members["autoexec.bin"]):
            parser.error("use a fresh 60D.111 build with the Trap Focus guard, its symbols and its module")
        members["START-HERE.txt"] = GUIDE.format(version=version).encode()
        members["SHA256SUMS"] = "".join(f"{sha256(data).hexdigest()}  {name}\n"
                                        for name, data in members.items()).encode()
        with ZipFile(archive, "w", ZIP_DEFLATED) as z:
            for name, data in members.items():
                z.writestr(name, data)
        with ZipFile(archive) as z:
            if z.namelist() != list(members) or any(z.read(n) != data for n, data in members.items()):
                raise ValueError("update archive differs from its build inputs")
        archive.replace(dest)
    print(f"{sha256(dest.read_bytes()).hexdigest()}  {dest} ({dest.stat().st_size} bytes)")


if __name__ == "__main__":
    main()
