# No four on a circle or a line

[简体中文](README.zh-CN.md) · [Interactive grids](https://hazenix.github.io/no-four-on-a-circle/) · [Research note (PDF)](report/note.pdf) · [Coordinates](data/solutions) · [Reproduction guide](REPRODUCE.md)

How many points can you mark on an $n\times n$ lattice if every circle and every line may contain at most three marks? The three grids below give **62, 64 and 90 points**. Orange squares mark the last insertions.

![The 32, 33 and 48 square grids, with 62, 64 and 90 sites. Each marked site has a partner across the centre.](docs/figures/overview.png)

```sh
python3 verify_all.py
```

Run from the repository root with Python 3.9 or later. No packages, compiler, network access or random search are needed. To inspect a triple, replay the last exchange or verify in your browser, open [docs/index.html](docs/index.html) **locally** after downloading the project.

## What the coordinates prove

Let $f(n)$ denote the maximum size of an admissible set in $\{0,\ldots,n-1\}^2$. Three collinear points are allowed. A circle can have any real centre and radius. Each file is a JSON array of distinct integer pairs `[x,y]`. In the figures, the origin is at the upper left.

| Grid | [P104 snapshot](https://github.com/lshhhhhhh/minmaxarena.com/blob/5e3d2ae2882165b8ee3c38e74631163588f62c7a/records/no-four-on-a-circle.json) | Witness | Gain | Four-subsets | Violations | Upper bound |
|---|---|---:|---:|---:|---:|---:|
| 32 × 32 | 61 · Joost de Winter | [62](data/solutions/n32-k62.json) | +1 | 557,845 | 0 | 78 |
| 33 × 33 | 63 · Joost de Winter | [64](data/solutions/n33-k64.json) | +1 | 635,376 | 0 | 81 |
| 48 × 48 | 89 · joegun | [90](data/solutions/n48-k90.json) | +1 | 2,555,190 | 0 | 118 |

The [MinMax Arena export](https://minmaxarena.com/data/no-four-on-a-circle.json) was checked on 29 December 2026. These are lower bounds relative to a dated comparison. The gaps to [Thiele's upper bound](https://doi.org/10.1016/0097-3165%2895%2990007-1) remain open. We make no claim of global priority, optimality or platform certification.

For each four-subset, form a matrix with one row $(x,y,x^2+y^2,1)$ per point. A zero determinant gives a common equation $ax+by+c(x^2+y^2)+d=0$. If $c=0$ the points lie on a line. Otherwise completing squares gives a circle. [One checker](verify/determinant.py) computes the determinant. [Another](verify/geometry.py) solves for the circle or line through the first three points using integer coefficients. Both examine all **3,748,411** four-subsets and also reject three deliberately retained [invalid predecessors](data/predecessors). See the [counts, violations and SHA-256 digests](evidence/verification.json).

## Why removing the conflicts was not enough

![The 48-grid search state before deletion, the 84 surviving points and the admissible 90-point repair.](docs/figures/repair48.svg)

The 90-point predecessor had six forbidden quadruples. Four deletions can hit all six. Yet after any such four deletions at most **one** outside site is individually eligible. Even five deletions allow at most three. With six deletions exactly one choice of removed sites leaves six candidates, and those candidates work together.

For each of the three specified predecessors the nearest admissible set of the same size is unique in absolute coordinates. The replacement distances are 2, 4 and 6. Both [deletion enumeration](verify/distance.cpp) and a [separate grid-intersection method](verify/buckets.py) check the argument. Each final set is also maximal under inclusion. A larger set could still exist elsewhere on the grid.

## How the search works

The walk moves pairs related by $(x,y)\mapsto(n-1-x,n-1-y)$. It groups forbidden quadruples into half-turn orbits and updates the change in score when one pair replaces another. The [smaller searches](src/search/packed) test repairs removing one or two pairs. The [48-grid search](src/search/v19) also tries removing three pairs and inserting six sites individually. It breaks ties using pair co-occurrence counts from 2,906 invalid configurations. One example adapts joegun's 89-point grid. See [data provenance](NOTICE.md).

[Ghosal et al.](https://arxiv.org/abs/2607.05255v1) report finite constructions through order 30 alongside an asymptotic bound. [IRSI](https://irsi.ai/records.html#circle) and [Joost de Winter](https://github.com/JoostdeWinter/minmax-arena-records/blob/c7c8adfa1affedf55bed407e9a6f78f785a017a2/no-four-on-a-circle/README.md) describe earlier use of symmetry and tabu search. The contribution here consists of the specific constructions, reproducible searches and local repair results. The successful runs cannot isolate the effect of any one heuristic.

## Research files

- MinMax Arena solver notes for [32 × 32](https://minmaxarena.com/en/problems/no-four-on-a-circle/threads/thr-2a69ffd2-90a9-4d03-a3f5-8853fac2cdb4), [33 × 33](https://minmaxarena.com/en/problems/no-four-on-a-circle/threads/thr-517563a4-4304-4cd9-8895-573944576bef) and [48 × 48](https://minmaxarena.com/en/problems/no-four-on-a-circle/threads/thr-d64b3aae-8e2a-47f0-841c-8c2b26a6ee41).
- [English note](report/note.pdf), [LaTeX](report/note.tex), [BibTeX](report/references.bib), [Chinese report](report/research.zh-CN.md) and [Chinese introduction](report/intro.zh-CN.md).
- [Seeds and benchmark](evidence/discovery.csv), [local enumeration](evidence/experiments.txt), [vector plates](docs/figures) and [figure generator](src/tools/figures.py).

## Author and contributions

**Hazenix** · Central South University · [ORCID 0009-0004-4953-1512](https://orcid.org/0009-0004-4953-1512)

Hazenix chose the problem, proposed the initial approach and guided the research. OpenAI Codex (primary recorded model GPT-6.3 Astra) designed, implemented and ran the searches, developed proof arguments, wrote the verifiers, checked the literature, prepared the figures and drafted and revised the text. Separate AI agents reviewed the work. It has not undergone human peer review.

The software and data for v1.0.1 are archived on Zenodo at [10.5281/zenodo.25746756](https://doi.org/10.5281/zenodo.25746756). The archive preserves all five release files, including the original research note.

[Cite the software and data](CITATION.cff) · [Release files](https://github.com/Hazenix/no-four-on-a-circle/releases) · [Licensing](LICENSING.md) · [Credits](NOTICE.md)

The software is available under the MIT licence. The research note, data and figures are available under CC BY 4.0.
