"""Independent integer determinant verifier. Coordinates are [x,y], origin top left."""
from itertools import combinations
from math import comb
from pathlib import Path
import argparse
import json

def verify(points, n, size):
    if type(n) is not int or type(size) is not int or n <= 0 or size < 0:
        raise ValueError("invalid grid size or point count")
    if not isinstance(points, list) or len(points) != size:
        raise ValueError('wrong point count')
    for p in points:
        if not isinstance(p, list) or len(p) != 2 or any(type(v) is not int or not 0 <= v < n for v in p):
            raise ValueError(f'invalid coordinates {p}')
    if len(set(map(tuple, points))) != size:
        raise ValueError('duplicate points')
    rows = [(x,y,x*x+y*y,i) for i,(x,y) in enumerate(points)]
    conflicts = []
    checked = 0
    for (a,b,c,i),(d,e,f,j),(g,h,l,k),(x,y,z,t) in combinations(rows,4):
        # Subtract the last row from the other three and expand along column four.
        det = ((a-x)*((e-y)*(l-z)-(h-y)*(f-z))
               -(b-y)*((d-x)*(l-z)-(g-x)*(f-z))
               +(c-z)*((d-x)*(h-y)-(g-x)*(e-y)))
        if det == 0:
            conflicts.append([points[u] for u in (i,j,k,t)])
        checked += 1
    assert checked == comb(size,4)
    return dict(n=n, size=size, checked=checked, violations=len(conflicts), valid=not conflicts, conflicts=conflicts)

if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('n',type=int)
    parser.add_argument('size',type=int)
    parser.add_argument('path',type=Path)
    args = parser.parse_args()
    result = verify(json.loads(args.path.read_text()),args.n,args.size)
    print(json.dumps(result))
    raise SystemExit(0 if result['valid'] else 1)
