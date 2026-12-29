# Provenance and credits

## Comparison records

The comparison uses [MinMax Arena, No four on a circle, P104](https://minmaxarena.com/en/problems/no-four-on-a-circle), [public export](https://minmaxarena.com/data/no-four-on-a-circle.json) generated at `2026-12-29T06:30:55.643Z` and [matching archived records](https://github.com/lshhhhhhh/minmaxarena.com/blob/5e3d2ae2882165b8ee3c38e74631163588f62c7a/records/no-four-on-a-circle.json). The archived export carries `2026-12-27T11:55:08.291Z`. The [upstream licence](https://github.com/lshhhhhhh/minmaxarena.com/blob/5e3d2ae2882165b8ee3c38e74631163588f62c7a/LICENSE) assigns the record data to [Creative Commons Attribution 4.0 International](https://creativecommons.org/licenses/by/4.0/). We extracted the grid sizes, scores and credited names and computed differences.

- Joost de Winter, [order 32](https://minmaxarena.com/en/problems/no-four-on-a-circle/p104-n32-v1) and [order 33](https://minmaxarena.com/en/problems/no-four-on-a-circle/p104-n33-v1), 20 December 2026.
- joegun, [order 48](https://minmaxarena.com/en/problems/no-four-on-a-circle/p104-n48-v1), 21 December 2026, 00:35:34 UTC.

## Training data

Line 2 of [elite48.txt](data/training/elite48.txt) adapts joegun's 89-point record from the P104 export of `2026-12-28T03:41:22.134Z`. We converted binary rows to zero-based coordinates, added $(37,34)$ and sorted the points. The new point completes a rectangle with $(10,13),(37,13),(10,34)$. This modified example retains the source credit and [CC BY 4.0 licence](https://creativecommons.org/licenses/by/4.0/legalcode). The snapshot used for the data can also be checked against [revision 801b8bef](https://github.com/lshhhhhhh/minmaxarena.com/blob/801b8bef250a45655d9e264233656adc48e93ac0/records/no-four-on-a-circle.json). No endorsement is implied.

Each line contains the side, set size and flattened coordinate pairs. All 2,906 sets have 90 sites. None is admissible. The other 2,905 rows were collected from eight exploratory runs.

| Run | Retained examples |
|---|---:|
| p48 | 7 |
| long48 | 459 |
| tuning48 | 220 |
| optimized48 | 542 |
| train48 | 233 |
| gen48_1 | 282 |
| recency48 | 747 |
| relax48 | 415 |

The adapted row was also present in an earlier training pool. Some later exploratory models used configurations found with that pool. Thus indirect influence is possible. The final order-48 search used the frozen examples to rank tied exchanges and started from random pairs. The resulting certificate shares at most 20 sites with any training example, allowing all eight symmetries of the square. This overlap check does not imply independent provenance.

## Code, figures and literature

The project includes the specific search sources used for the three runs and separately written verification programs. The point diagrams and browser data were generated from the included coordinate lists. No third-party figure, external font file or web library is bundled with the viewer. Compilers, Python, Tectonic, the optional Sharp and Playwright packages, and the CI checkout action are external tools. The [bibliography](report/references.bib) credits prior mathematical results and search approaches.

## Author and contributions

Hazenix (Central South University, [ORCID 0009-0004-4953-1512](https://orcid.org/0009-0004-4953-1512)) chose the problem, proposed the initial approach and guided the research. The [original v1.0.0 release](https://github.com/Hazenix/no-four-on-a-circle/releases/tag/v1.0.0) credited the project account and included a research note without an individual byline.

OpenAI Codex, with GPT-6.3 Astra as the primary recorded model, designed, implemented and ran the searches, developed proof arguments, wrote the verification programs, checked sources, prepared the figures and drafted and revised the text. Separate AI agents reviewed the work. Neither the comparison platform nor the cited researchers reviewed or endorsed these results as part of this project.
