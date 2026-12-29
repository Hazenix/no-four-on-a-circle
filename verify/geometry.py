"""Check every four-point subset for a common line or circle using integers."""

import argparse
import json
from itertools import combinations
from pathlib import Path


def verify(n, k, points):
    if type(n) is not int or type(k) is not int or n <= 0 or k < 0:
        raise ValueError("N must be positive and K must be nonnegative")
    if not isinstance(points, list) or len(points) != k:
        raise ValueError(f"expected an array of {k} points")
    seen = set()
    for index, point in enumerate(points):
        if (not isinstance(point, list) or len(point) != 2
                or any(type(coordinate) is not int for coordinate in point)):
            raise ValueError(f"point {index} must be a pair of integers")
        x, y = point
        if not (0 <= x < n and 0 <= y < n):
            raise ValueError(f"point {index} lies outside the grid")
        if (x, y) in seen:
            raise ValueError(f"duplicate point at index {index}")
        seen.add((x, y))

    checked = circles = lines = 0
    first = None
    for i, j, third in combinations(range(k - 1), 3):
        x0, y0 = points[i]
        ux, uy = points[j][0] - x0, points[j][1] - y0
        vx, vy = points[third][0] - x0, points[third][1] - y0
        area = ux * vy - uy * vx
        if area:
            # In coordinates relative to p_i, (a, b) is twice the center times area.
            u2, v2 = ux * ux + uy * uy, vx * vx + vy * vy
            a, b = u2 * vy - v2 * uy, v2 * ux - u2 * vx
        else:
            # The same equation with zero quadratic term uses a line normal.
            a, b = -uy, ux
        for point in points[third + 1:]:
            checked += 1
            x, y = point[0] - x0, point[1] - y0
            if area * (x * x + y * y) != a * x + b * y:
                continue
            if area:
                circles += 1
            else:
                lines += 1
            if first is None:
                first = {"kind": "circle" if area else "line",
                         "points": [points[i], points[j], points[third], point]}

    violations = circles + lines
    return {"valid": violations == 0, "checked": checked, "violations": violations,
            "circles": circles, "lines": lines, "first": first}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("N", help="grid side length (coordinates run from 0 to N-1)")
    parser.add_argument("K", help="expected point count")
    parser.add_argument("file", type=Path, help="JSON array of [x, y] pairs")
    args = parser.parse_args()
    try:
        points = json.loads(args.file.read_text(encoding="utf-8"))
        result = verify(int(args.N), int(args.K), points)
    except (ValueError, OSError, RecursionError) as error:
        print(json.dumps({"valid": False, "checked": 0, "violations": None,
                          "error": str(error)}))
        return 2
    print(json.dumps(result))
    return 0 if result["valid"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
