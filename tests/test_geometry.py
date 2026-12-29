"""Black-box regression tests for the independent geometry verifier."""

import json
from math import comb
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


VERIFIER = Path(__file__).resolve().parents[1] / "verify" / "geometry.py"


class GeometryTests(unittest.TestCase):
    def run_verifier(self, n, k, contents, expected_exit):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "points.json"
            path.write_bytes(contents)
            process = subprocess.run(
                [sys.executable, "-I", "-S", "-B", str(VERIFIER), str(n), str(k), str(path)],
                capture_output=True, text=True,
            )
        self.assertEqual(process.returncode, expected_exit, process.stderr or process.stdout)
        result = json.loads(process.stdout)
        self.assertIs(result["valid"], expected_exit == 0)
        return result

    def check_geometry(self, n, points, circles=0, lines=0):
        count = len(points)
        result = self.run_verifier(n, count, json.dumps(points).encode(), int(circles + lines > 0))
        self.assertEqual(result["checked"], comb(count, 4))
        self.assertEqual(result["violations"], circles + lines)
        self.assertEqual(result["circles"], circles)
        self.assertEqual(result["lines"], lines)
        if circles + lines:
            self.assertEqual(result["first"]["kind"], "circle" if circles else "line")
            self.assertEqual(result["first"]["points"], points[:4])
        else:
            self.assertIsNone(result["first"])

    def test_circles(self):
        # These four points satisfy 3(x^2 + y^2) = 7x + 9y.
        self.check_geometry(4, [[0, 0], [0, 3], [3, 1], [3, 2]], circles=1)
        self.check_geometry(5, [[0, 0], [4, 0], [4, 2], [0, 2]], circles=1)

    def test_lines_and_exhaustion(self):
        self.check_geometry(5, [[x, 4 - x] for x in range(5)], lines=5)
        self.check_geometry(4, [[1, y] for y in range(4)], lines=1)

    def test_late_conflicts_of_both_kinds(self):
        points = [[0, 0], [1, 0], [2, 0], [0, 1], [3, 0], [1, 1]]
        result = self.run_verifier(4, 6, json.dumps(points).encode(), 1)
        self.assertEqual(result["checked"], 15)
        self.assertEqual(result["violations"], 2)
        self.assertEqual((result["lines"], result["circles"]), (1, 1))
        self.assertEqual(result["first"], {"kind": "line", "points": points[:3] + [points[4]]})

    def test_three_collinear_points_are_allowed(self):
        points = [[0, 0], [1, 1], [2, 2]]
        self.check_geometry(3, points)
        self.check_geometry(3, points + [[2, 1]])
        self.check_geometry(3, [[2, 1]] + points)

    def test_nearly_cyclic_large_coordinates(self):
        size = 10**20
        points = [[0, 0], [size, 0], [size, size], [0, size - 1]]
        self.check_geometry(size + 1, points)

    def test_rejects_invalid_input_before_enumeration(self):
        cases = [
            (3, 2, b"[[0,0],[0,0]]"),
            (3, 1, b"[[-1,0]]"), (3, 1, b"[[0,3]]"),
            (3, 1, b"[[true,0]]"), (3, 1, b"[[1,false]]"),
            (3, 1, b"[[1.0,0]]"), (3, 1, b"[[0,1.5]]"),
            (3, 1, b'[[0,"1"]]'), (3, 1, b"[[0,null]]"),
            (3, 1, b"[[0]]"), (3, 1, b"[[0,1,2]]"), (3, 1, b"[null]"),
            (3, 2, b"[[0,0]]"), (3, 0, b"[[0,0]]"), (3, 0, b"{}"),
            (0, 0, b"[]"), (3, -1, b"[]"), ("3.5", 0, b"[]"),
            (3, 0, b""), (3, 0, b"["), (3, 0, b"\xff"),
        ]
        for n, k, contents in cases:
            with self.subTest(n=n, k=k, contents=contents):
                result = self.run_verifier(n, k, contents, 2)
                self.assertEqual(result["checked"], 0)
                self.assertIsNone(result["violations"])
                self.assertTrue(result["error"])


if __name__ == "__main__":
    unittest.main()
