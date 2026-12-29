"""Recheck the repair radius, all training examples, and complementary minors."""
from collections import Counter
from hashlib import sha256
from itertools import product
from math import comb
from pathlib import Path
import json
import os
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
TRAINING = ROOT / "data/training/elite48.txt"


def compile_cpp(name, work):
    program = Path(work)/name
    subprocess.run([os.environ.get("CXX", "c++"), "-O3", "-std=c++17",
                    ROOT/f"verify/{name}.cpp", "-o", program], check=True)
    return program


def images(points):
    for x, f, g in product(range(2), repeat=3):
        yield frozenset((47-p[x] if f else p[x], 47-p[1-x] if g else p[1-x]) for p in points)


def audit(work):
    minors = compile_cpp("minors", work)
    lines = []
    for folder in ("predecessors", "solutions"):
        for n,k in [(32,62),(33,64),(48,90)]:
            points = json.loads((ROOT/f"data/{folder}/n{n}-k{k}.json").read_bytes())
            lines.append(" ".join(map(str, [n,k]+[c for p in points for c in p]))+"\n")
    results = subprocess.check_output([minors], input="".join(lines), text=True)
    print(results, end="", flush=True)
    assert results.splitlines() == [f"{comb(k,4)} {bad}" for k,bad in
                                    [(62,4),(64,8),(90,6),(62,0),(64,0),(90,0)]]
    pairs = "".join(lines[i]+lines[i+3] for i in range(3))
    local = subprocess.check_output([compile_cpp("distance", work)], input=pairs, text=True)
    print(local, end="", flush=True)
    frozen = (ROOT/"evidence/experiments.txt").read_text().splitlines()
    assert (results + local).splitlines() == frozen[:-1]
    for malformed in ("32", "32 4 1 2", "32 4 1 2 1 2 1 3 1 4"):
        assert subprocess.run([minors], input=malformed, text=True).returncode != 0
    raw = TRAINING.read_bytes()
    assert sha256(raw).hexdigest() == "1057a86c1e2f5355cc3c5be823bc2dd5d3a7f35d4d89e50a4bd618bb4450baf2"
    answers = subprocess.check_output([minors], input=raw).splitlines()
    assert len(answers) == len(raw.splitlines()) == 2906
    target = list(images(json.loads((ROOT/"data/solutions/n48-k90.json").read_bytes())))
    counts, classes, overlap = Counter(), set(), 0
    for line, answer in zip(raw.splitlines(), answers):
        n,k,*xy = map(int, line.split())
        row = set(zip(xy[::2],xy[1::2]))
        assert n == 48 and len(xy) == 180 and len(row) == k == 90
        assert all((47-x,47-y) in row for x,y in row)
        checked, bad = map(int, answer.split())
        assert checked == comb(k,4)
        counts[bad] += 1
        classes.add(min(tuple(sorted(img)) for img in images(row)))
        overlap = max(overlap, max(len(img & row) for img in target))
    print("training classes", len(classes), "violation histogram", sorted(counts.items()), "max overlap", overlap)
    assert len(classes) == 2906 and counts == {1:2, 2:76, 3:80, 4:2748} and overlap == 20


if __name__ == "__main__":
    if not __debug__:
        raise SystemExit("Run without -O, assertions are required")
    with tempfile.TemporaryDirectory() as work:
        audit(work)
