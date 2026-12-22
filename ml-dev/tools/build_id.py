"""Short build identifier for About, diagnostics and test card packages."""
from hashlib import sha256
import os
from pathlib import Path
import sys
import time

root = Path(__file__).resolve().parents[1]
# Distinguish even two test builds from a dirty tree. A pinned epoch allows
# repeated builds of the same inputs to opt into a repeatable identifier.
stamp = os.environ.get("SOURCE_DATE_EPOCH", str(time.time_ns()))
h = sha256(f"{sys.argv[1]}:{stamp}\n".encode())
h.update((root.parent / "VERSION").read_bytes())
for pattern in ("filmos/fos*.[ch]", "fork/src/*.[ch]", "filmos/web/web.c", "filmos/sim/sim.c"):
    for path in sorted(root.glob(pattern)):
        h.update(path.relative_to(root).as_posix().encode() + b"\0")
        h.update(sha256(path.read_bytes()).digest())
print("FW-" + h.hexdigest()[:12])
