"""Package the two branding files from a fresh 60D.111 build for an existing bootable card."""
import argparse
from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZIP_DEFLATED, ZipFile

ROOT = Path(__file__).resolve().parents[2]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path, help="60D.111 build directory containing ML/")
    args = parser.parse_args()
    modules = args.build / "ML/modules"
    if not (modules / "60D_111.sym").is_file():
        parser.error("the selected build is missing ML/modules/60D_111.sym")
    files = {
        "ML/modules/filmos.mo": modules / "filmos.mo",
        "ML/data/FOSFONT.BIN": args.build / "ML/data/FOSFONT.BIN",
        "LICENSE.txt": ROOT / "LICENSE",
        "Barlow-OFL.txt": ROOT / "ml-dev/filmos/fonts/OFL.txt",
        "THIRD_PARTY.md": ROOT / "THIRD_PARTY.md",
        "60D-DIGITAL.md": ROOT / "docs/60D-DIGITAL.md",
    }
    version = (ROOT / "VERSION").read_text().strip()
    dest = ROOT / "ml-dev/out" / f"filmwerk-eos-60d-111-{version}-branding-update.zip"
    dest.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=dest.parent) as temp:
        archive = Path(temp) / dest.name
        members = {name: path.read_bytes() for name, path in files.items()}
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
