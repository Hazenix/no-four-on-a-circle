"""Regenerate web coordinates, SVG plates and all LaTeX tables and plots."""
from pathlib import Path
import csv
import json
import math

ROOT = Path(__file__).resolve().parents[2]
SITE = ROOT / "docs"
OUT = SITE / "figures"
TEX = ROOT / "report"
INK = "#142f38"
TEAL = "#00726b"
RUST = "#bf481f"
PAPER = "#fbfaf5"


def label(x, y, value, size=21, color=INK, family="Arial, sans-serif", weight=400):
    return f'<text x="{x}" y="{y}" font-family="{family}" font-size="{size}" fill="{color}" font-weight="{weight}">{value}</text>'


def grid(n, pts, x0, y0, width, accent, removed=False):
    step = width/(n-1)
    lines = []
    for i in range(n):
        x, y = x0+i*step,y0+i*step
        color = "#b0c4c1" if i in (0,n-1) else "#d5e0dd"
        lines.append(f'<path d="M{x:.3f} {y0}v{width}M{x0} {y:.3f}h{width}" stroke="{color}" stroke-width="1"/>')
    r = min(step*.347,width/90)
    for a,b in pts:
        x,y = x0+a*step,y0+b*step
        if [a,b] in accent:
            lines.append(f'<rect x="{x-r:.3f}" y="{y-r:.3f}" width="{2*r:.3f}" height="{2*r:.3f}" fill="{RUST}"/>')
        else:
            lines.append(f'<circle cx="{x:.3f}" cy="{y:.3f}" r="{r:.3f}" fill="{TEAL}"/>')
    if removed:
        for a,b in accent:
            x,y = x0+a*step,y0+b*step
            lines.append(f'<circle cx="{x:.3f}" cy="{y:.3f}" r="{r:.3f}" fill="{PAPER}" stroke="{RUST}" stroke-width="2"/>')
    return "\n".join(lines)


def save(name, title, w, h, body):
    svg = f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w} {h}" width="{w}" height="{h}" role="img"><title>{title}</title><rect width="100%" height="100%" fill="{PAPER}"/>\n{body}\n</svg>\n'
    (OUT/f"{name}.svg").write_text(svg, encoding="utf-8")


def opposite_reps(n, pts):
    reps = [(x,y) for x,y in pts if x+n*y < n*n-1-x-n*y]
    assert len(reps)*2 == len(pts) and all([n-1-x,n-1-y] in pts for x,y in reps)
    return sorted(reps,key=lambda p:p[::-1])


def make():
    rows = list(csv.DictReader((ROOT/"evidence/discovery.csv").read_text().splitlines()))
    evidence = json.loads((ROOT/"evidence/verification.json").read_bytes())
    audit = (ROOT/"evidence/experiments.txt").read_text().splitlines()
    cases, bounds, bench, distance, coords, plots, extension = {}, [], [], [], [], [], []
    overview = ""
    for i,row in enumerate(rows):
        n,k = int(row["n"]),int(row["k"])
        assert int(row["restart"])*int(row["steps_cap"])+int(row["step"]) == int(row["moves"])
        file = f'n{n}-k{k}.json'
        after = json.loads((ROOT/"data/solutions"/file).read_bytes())
        before = json.loads((ROOT/"data/predecessors"/file).read_bytes())
        violations = evidence["data/predecessors/"+file]["determinant"]["conflicts"]
        added = [p for p in after if p not in before]
        gone = [p for p in before if p not in after]
        core = [p for p in after if p in before]
        assert len(before)==len(after)==k and len(added)==len(gone)==2*(i+1)
        cases[n] = dict(after=after,before=before,bad=violations)
        title = f"{k} points on a {n} × {n} grid"
        base = i*520+55
        overview += label(base,60,f"{n} × {n}",36,INK,"Georgia, serif")
        overview += label(base+222,59,f"{k} points",26,TEAL,weight=600)
        overview += grid(n,after,base,101,410,added)
        save(f"n{n}",title,1000,1000,grid(n,after,44,44,912,added))
        repair = label(55,78,f"{n} × {n}    /    The final exchange",44,INK,"Georgia, serif")
        for j,(pts,accent,caption) in enumerate([(before,gone,f"{len(violations)} violations"),
                                                (core,gone,f"Remove {len(gone)} points"),
                                                (after,added,f"Insert {len(added)} points")]):
            left = 55+520*j
            repair += label(left,153,caption,28,TEAL,weight=600)+grid(n,pts,left,197,410,accent,j==1)
            repair += label(left,661,f"{len(pts)} points    /    "+("invalid" if j==0 else "valid"),25)
        save(f"repair{n}",f"Repair of the {n} by {n} predecessor. Open rings mark empty sites.",1560,708,repair)
        bounds.append(f"{n} & {row['arena']} & {k} & {(5*n-3)//2} & {math.comb(k,4):,} & 0")
        bench.append(f"{n} & {row['seed']} & {row['restart']} & {int(row['step']):,} & {int(row['moves']):,} & {row['wall_s']} & {int(row['max_rss_bytes'])/2**20:.1f}")
        start = next(j for j,line in enumerate(audit) if line.startswith(f"n {n} "))
        fields = audit[start].split()
        extension.append(f"{n} & {n*n-k} & {fields[3]} & {fields[5]} & {int(fields[7]):,}")
        for d in range(1,len(gone)+1):
            values = audit[start+1+d].split()
            assert values[:2] == ["distance",str(d)] and int(values[9])==int(d==len(gone))
            if values[3] != "0":
                distance.append(f"{n} & {d} & {int(values[3]):,} & {values[5]} & {values[7]} & {values[9]}")
        pairs = [f"({a},{b})" for a,b in opposite_reps(n,after)]
        for j in range(0,len(pairs),7):
            coords.append((str(n) if j==0 else "")+" & $"+r",\,".join(pairs[j:j+7])+"$")
        plots.append(r"\begin{tikzpicture}[x="+f"{44/(n-1):.6f}mm,y=-{44/(n-1):.6f}mm]")
        plots.append(r"\foreach \i in {0,...,"+str(n-1)+r"}{\draw[black!20,line width=.13pt] (\i,0)--(\i,"+str(n-1)+r") (0,\i)--("+str(n-1)+r",\i);}")
        for pts,cmd in [(core,r"circle[radius=.35mm]"),(added,r"++(-.39mm,-.39mm) rectangle ++(.78mm,.78mm)")]:
            for a,b in pts:
                plots.append(r"\fill[" + ("pine" if pts is core else "clay")+f"] ({a},{b}) "+cmd+";")
        plots.append(r"\end{tikzpicture}"+(r"\hfill" if i<2 else "")+"%")
    for file,lines in [("bounds",bounds),("bench",bench),("distance",distance),("coords",coords),("extension",extension)]:
        (TEX/f"{file}.tex").write_text("".join(line+r"\\"+"\n" for line in lines))
    (TEX/"plots.tex").write_text("\n".join(plots)+"\n")
    (SITE/"assets/points.js").write_text("const boards = "+json.dumps(cases,separators=(",",":"))+";\n")
    save("overview","Three admissible grids. Squares mark sites added in the final repair.",1560,563,overview)
    social = label(72,102,"No four on a circle or a line",70,INK,"Georgia, serif")
    social += label(74,164,"Three lower bounds for the Erdős–Purdy grid problem",32,TEAL)
    social += '<g transform="translate(20 215)">'+overview+'</g>'
    social += label(75,834,"3,748,411 quadruples checked    /    0 violations",31,INK,weight=600)
    social += label(1095,834,"■   Last points inserted",26,RUST)
    save("social","Three lower bounds for the Erdős–Purdy grid problem",1600,900,social)


if __name__ == "__main__":
    make()
