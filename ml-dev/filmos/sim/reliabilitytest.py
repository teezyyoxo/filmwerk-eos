"""Regression tests for two cards, resumable development, paging and failed loads.
Run on Linux or macOS. The simulator works entirely inside the temporary directory.
"""
from pathlib import Path
import os
import re
import shutil
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent
SIM = HERE / "out/sim-san"
subprocess.run(["make", "-s", "out/sim-san", "out/mkcr2", "out/tables/TABLES.txt"],
               cwd=HERE, check=True)


def run(scene, mode=0, **env):
    (work / "scene").write_text(scene)
    p = subprocess.run([SIM, "scene", "-"], cwd=work, text=True, capture_output=True,
                       env=dict(os.environ, FOS_MODE=str(mode), FOS_CARD="B:/", FOS_SIZE="0", **env))
    assert p.returncode == 0 and "runtime error:" not in p.stderr, p.stderr[-4000:]
    return p.stderr


def card(letter):
    root = work / (letter + ":")
    (root / "DCIM/100CANON").mkdir(parents=True)
    shutil.copytree(HERE / "out/tables", root / "ML/DARKROOM")
    return root


def roll(root, number, files, stock="portra400", digital=False):
    header = (f"roll = {number:03d}\nfilm = {stock}\nexposures = 36\n"
              "loaded = 2026-12-10 00:00:00\n")
    if digital:
        header += "mode = Digital\n"
    path = root / f"DCIM/100CANON/ROLL_{number:03d}.TXT"
    path.write_text(header + "".join(f"{i}  IMG_{num:04d}.CR2  2026-12-10 00:00:00  f/2.8\n"
                                     for i, num in enumerate(files, 1)))
    return path


def snapshot(root):
    return {p.relative_to(root): p.read_bytes() for p in root.rglob("*") if p.is_file()}


DELETE = "noroll\nopen darkroom\n1200 left\n2100 set\n4500 end\n"
DEVELOP = "noroll\nopen darkroom\n1200 info\n2100 set\n25000 end\n"

with tempfile.TemporaryDirectory(dir=HERE / "out") as temp:
    work = Path(temp)
    (work / "out").mkdir()
    for f in ("FOSFONT.BIN", "FOSFILMS.BIN"):
        shutil.copyfile(HERE / "out" / f, work / "out" / f)
    raw = work / "source.CR2"
    subprocess.run([HERE / "out/mkcr2", raw, "--small"], check=True, stderr=subprocess.DEVNULL)
    a, b = card("A"), card("B")
    ad, bd = a / "DCIM/100CANON", b / "DCIM/100CANON"
    os.link(raw, ad / "IMG_0042.CR2")
    orphan = roll(b, 1, [42])
    before = snapshot(a)
    run(DELETE)
    assert snapshot(a) == before, "deleted a similarly named file on another card"
    assert orphan.exists(), "removed the only log for a fallback match"
    orphan.rename(work / "orphan.TXT")
    roll(a, 2, [42], "ektar100")
    own = roll(b, 2, [43])
    os.link(raw, bd / "IMG_0043.CR2")
    before = snapshot(a)
    run(DELETE)
    assert snapshot(a) == before and not own.exists() and not (bd / "IMG_0043.CR2").exists()

    # A and B can each develop the same ID, and deleting B's prints leaves A intact.
    roll(b, 2, [44], digital=True)
    os.link(raw, bd / "IMG_0044.CR2")
    log = run(DEVELOP, 2)
    assert "queued 2 rolls, 2 frames" in log, log
    assert (a / "ML/DARKROOM/R002/SHEET.BMP").exists()
    assert (b / "ML/DARKROOM/R002/SHEET.BMP").exists()
    unrelated = [next(b.glob("DCIM/*/ROLL002.TXT")).parent / "IMG_0777.JPG",
                 b / "ML/DARKROOM/R002/NOTES.BMP"]
    for path in unrelated:
        path.write_bytes(b"keep")
    before = snapshot(a)
    run(DELETE)
    assert snapshot(a) == before
    assert all(path.read_bytes() == b"keep" for path in unrelated)
    assert not list(b.glob("DCIM/*/IMG_0044.JPG"))
    assert not (b / "ML/DARKROOM/R002/SHEET.BMP").exists()
    assert (bd / "IMG_0044.CR2").samefile(raw)
    print("Card isolation: missing originals, duplicate IDs, separate prints and deletion passed.")

    # Preserve the other card untouched, outside the simulated camera.
    a.rename(work / "archive-A")
    b.rename(work / "archive-B")
    b = card("B")
    bd = b / "DCIM/100CANON"
    batch = roll(b, 1, [1, 2, 3], digital=True)
    batch.write_text(batch.read_text().replace("2  IMG_", "2  IMG_0002.CR2  2026-12\n2  IMG_"))
    for i in range(1, 4):
        os.link(raw, bd / f"IMG_{i:04d}.CR2")
    assert "queued 1 rolls, 3 frames" in run(DEVELOP, 2)
    prints = sorted(b.glob("DCIM/*/*.JPG"))
    assert len(prints) == 3
    originals = [p.read_bytes() for p in prints]
    preview = b / "ML/DARKROOM/R001/F02.BMP"
    good = preview.read_bytes()
    preview.write_bytes(b"XX" + good[2:])
    log = run(DEVELOP, 2)
    assert re.findall(r"frame (\d+) developed in", log) == ["2"] and preview.read_bytes() == good
    for data in (b"", originals[1][:-2]):
        prints[1].write_bytes(data)
        log = run(DEVELOP, 2, FOS_TRACE_OPEN="1")
        assert "queued 1 rolls, 1 frames" in log
        assert re.findall(r"frame (\d+) developed in", log) == ["2"], log[-2000:]
        assert [p.read_bytes() for p in prints] == originals
        assert not re.search(r"write: .*/(IMG_000[13].JPG|F0[13].BMP)", log)
    for p in prints:
        p.unlink()
    log = run(DEVELOP, 2, FOS_FAIL_JPEG="1")
    assert "queued 1 rolls, 3 frames" in log and "can't write the JPEG" in log
    assert "developed in" not in log
    log = run(DEVELOP, 2)
    assert "queued 1 rolls, 3 frames" in log and log.count("developed in") == 3
    assert [p.read_bytes() for p in prints] == originals
    print("Output recovery: damaged previews and JPEGs, exact progress totals and write failures passed.")

    for k in range(2, 50):
        roll(b, k, [100 + k], digital=True)
    log = run("noroll\nopen prints\n2300 end\n", 2, FOS_TRACE_OPEN="1")
    # Each visited sheet gets one header check and one full read for display.
    assert log.count("read: B:/ML/DARKROOM/R001/SHEET.BMP") == 2
    keys = ["set"] + ["wr"] * 48 + ["wl", "info", "set"]
    scene = "noroll\nopen darkroom\n" + "".join(f"{1000 + j*350} {k}\n" for j, k in enumerate(keys))
    log = run(scene + "23000 end\n", 2)
    assert "queued 1 rolls, 1 frames" in log and "roll 049 (portra400)" in log, log[-2000:]
    log = run(DEVELOP, 2, FOS_TRACE_LIST="1")
    assert "queued 48 rolls, 48 frames" in log, log[-2000:]
    assert log.count("list: B:/DCIM/100CANON\n") == 2
    # Keep just one sheet on each page so one turn must cross the boundary.
    for k in range(2, 49):
        (b / f"ML/DARKROOM/R{k:03d}/SHEET.BMP").unlink()
    log = run("noroll\nopen prints\n1400 wr\n2600 wl\n4000 end\n", 2, FOS_TRACE_OPEN="1")
    assert re.findall(r"read: B:/ML/DARKROOM/R(\d+)/SHEET.BMP", log) == ["049", "049", "001", "001", "049", "049"]
    print("49 rolls: direct PLAY, wheel across pages, retained marks and two catalog passes passed.")

    log = run("roll 2 12 36 4\nopen shelf\n1200 set\n1700 set\n4000 end\n",
              2, FOS_FAIL_LOAD="1", FOS_RECENT="0x0402")
    assert log.count("action 0 (2,") == 2, log
    assert "after failed load: roll 4 stock 2 selected 0 recent 1026" in log
    print("A failed load keeps the previous roll, selected stock and recent shelf.")
