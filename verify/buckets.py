"""Independent, exact circle-by-column enumeration of all admissible insertions.
Run from the repository root with Python assertions enabled.
"""
import itertools, json, math, pathlib
from collections import defaultdict
from itertools import combinations, product

def completions(points, n):
    rows = defaultdict(list)
    for a,b,c in combinations(sorted(points),3):
        triple = frozenset((a,b,c))
        x,y = a
        u,v = b[0]-x,b[1]-y
        s,t = c[0]-x,c[1]-y
        d = 2*(u*t-v*s)
        if d:
            l = (u*u+v*v)*t-(s*s+t*t)*v
            m = (s*s+t*t)*u-(u*u+v*v)*s
            radius = l*l+m*m
            for i in range(n):
                q = radius-(d*(i-x)-l)**2
                if q<0: continue
                r = math.isqrt(q)
                if r*r!=q: continue
                for j in {m+r,m-r}:
                    if j%d==0 and 0<=y+j//d<n:
                        rows[i,y+j//d].append(triple)
        else:
            for i in range(n):
                if not u:
                    rows[x,i].append(triple)
                elif (i-x)*v%u==0 and 0<=y+(i-x)*v//u<n:
                    rows[i,y+(i-x)*v//u].append(triple)
    return rows

def check(n,k):
    def read(folder):
        path = pathlib.Path('data')/folder/f'n{n}-k{k}.json'
        raw = json.loads(path.read_bytes())
        assert len(raw)==k and all(len(p)==2 and all(type(v)==int and 0<=v<n
                                    for v in p) for p in raw)
        points = frozenset(map(tuple,raw))
        assert len(points)==k
        return points

    solution, old = read('solutions'), read('predecessors')
    grid = set(product(range(n),repeat=2))
    rows = completions(solution,n)
    assert all(len(rows[p])==math.comb(k-1,2) for p in solution)
    costs = [len(rows[p]) for p in grid-solution]
    print(n, 'outside',len(costs),min(costs),max(costs),sum(costs))
    assert min(costs)>0
    rows = completions(old,n)
    bad = {tr|{p} for p in old for tr in rows[p] if p not in tr}
    radius = len(old-solution)
    print(n, 'bad',len(bad), 'distance', radius)
    eligible = defaultdict(set)
    for p in grid-old:
        masks = {frozenset()}
        for edge in itertools.chain(bad,rows[p]):
            next_masks = set()
            for mask in masks:
                if not edge.isdisjoint(mask):
                    next_masks.add(mask)
                elif len(mask)<radius:
                    next_masks.update(mask|{v} for v in edge)
            masks = next_masks
            if not masks: break
        for mask in masks:
            for count in range(1+radius-len(mask)):
                for extra in combinations(old-mask,count):
                    eligible[mask.union(extra)].add(p)
    for d in range(1,radius+1):
        sizes = [len(v) for m,v in eligible.items() if len(m)==d]
        print(n,d,len(sizes),max(sizes,default=0),sum(size>=d for size in sizes))
    enough = {m:v for m,v in eligible.items() if len(v)>=len(m)}
    assert enough=={old-solution:solution-old}

if __name__ == "__main__":
    if not __debug__:
        raise SystemExit("Run without -O, assertions are required")
    for n,k in [(32,62),(33,64),(48,90)]:
        check(n,k)
