"""Verify the entire public set, with no solver, compiler or third-party packages."""
from hashlib import sha256
import json
from math import comb
from pathlib import Path

from verify import determinant, geometry

ROOT = Path(__file__).resolve().parent
CASES = {(32, 62): 4, (33, 64): 8, (48, 90): 6}


def check():
    report = {}
    for folder in ("solutions", "predecessors"):
        expected = {f"n{n}-k{k}.json" for n, k in CASES}
        if {p.name for p in (ROOT/"data"/folder).iterdir() if not p.name.startswith(".")} != expected:
            raise ValueError(f"missing or unregistered input in {folder}")
        for (n, k), bad in CASES.items():
            name = f"data/{folder}/n{n}-k{k}.json"
            raw = (ROOT/name).read_bytes()
            points = json.loads(raw.decode("utf-8"))
            det = determinant.verify(points, n, k)
            geo = geometry.verify(n, k, points)
            count = 0 if folder == "solutions" else bad
            if not (det["checked"] == geo["checked"] == comb(k, 4)
                    and det["violations"] == geo["circles"] == count
                    and geo["lines"] == 0 and det["valid"] == geo["valid"] == (count == 0)):
                raise ValueError(f"unexpected verification result for {name}")
            if any([n-1-x, n-1-y] not in points or (2*x == 2*y == n-1) for x,y in points):
                raise ValueError(f"incomplete pair in {name}")
            report[name] = dict(sha256=sha256(raw).hexdigest(), determinant=det, geometry=geo)
            print(name, det["checked"], "quadruples,", count, "violations", flush=True)
    return report


if __name__ == "__main__":
    result = check()
    if result != json.loads((ROOT/"evidence/verification.json").read_bytes()):
        raise ValueError("inputs or results differ from frozen verification record")
    print("OK. All three solutions passed both checks. All three predecessors were rejected as expected.")
