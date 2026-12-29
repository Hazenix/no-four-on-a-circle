# 方格上任意四点不共圆、不共线

[English](README.md) · [交互点阵](https://hazenix.github.io/no-four-on-a-circle/) · [英文论文 PDF](report/note.pdf) · [中文研究报告](report/research.zh-CN.md) · [通俗解读](report/intro.zh-CN.md)

在 $n\times n$ 方格里选点，每个圆和每条直线上都至多有三个选中的点，最多能选多少个？下面三张图分别给出 **62、64、90** 个点的构造。橙色方块是最后一次修复补进的点。

![三组方格上合法的中心对称点阵](docs/figures/overview.png)

```sh
python3 verify_all.py
```

在仓库根目录运行这一条命令即可。只用 Python 3.9 或更新版本的标准库，无需联网、编译或重新搜索。下载项目后在本地打开 [docs/index.html](docs/index.html)，可查看坐标、任选三点画圆或直线、回放最后一次替换、下载 JSON 并在浏览器独立验算。

## 结论和范围

用 $f(n)$ 表示 $\{0,\ldots,n-1\}^2$ 内合法集合的最大点数。允许三点共线，圆心和半径可以是任意实数。点表中每项为整数坐标 `[x,y]`，图形以左上角为原点，向右、向下分别为正方向。

| 棋盘 | [P104 固定版本](https://github.com/lshhhhhhh/minmaxarena.com/blob/5e3d2ae2882165b8ee3c38e74631163588f62c7a/records/no-four-on-a-circle.json) | 本次下界 | 提高 | 四元组数 | 违规 | 已知上界 |
|---|---|---:|---:|---:|---:|---:|
| 32 × 32 | 61 · Joost de Winter | [62](data/solutions/n32-k62.json) | 1 | 557,845 | 0 | 78 |
| 33 × 33 | 63 · Joost de Winter | [64](data/solutions/n33-k64.json) | 1 | 635,376 | 0 | 81 |
| 48 × 48 | 89 · joegun | [90](data/solutions/n48-k90.json) | 1 | 2,555,190 | 0 | 118 |

2026 年 12 月 29 日复核了 [MinMax Arena 数据](https://minmaxarena.com/data/no-four-on-a-circle.json)。三组结果与 [Thiele 上界](https://doi.org/10.1016/0097-3165%2895%2990007-1) 分别还差 16、17、28 点。这里不主张全局最优、全球首创或已获平台认证。

[行列式验证器](verify/determinant.py)以 $(x,y,x^2+y^2,1)$ 为行计算四阶行列式。行列式为零当且仅当这四点满足同一个非平凡方程 $ax+by+c(x^2+y^2)+d=0$。若 $c=0$，它表示直线，否则配方得到一个圆。[另一套验证器](verify/geometry.py)直接求经过前三点的圆或直线的整数系数。两套程序各自穷举了 3,748,411 个四元组，并正确检出了[三个前态](data/predecessors)的全部违规。[原始结果和 SHA-256](evidence/verification.json)可单独复核。

## 删掉冲突点后，为什么还要多换两个点

![48 阶从六个违规四元组到 90 个合法点的过程](docs/figures/repair48.svg)

48 阶修复前有 90 个点，删四点就能打破六个旧冲突。可是任何这样的删法最多只留下一个可以单独补进的外点。删五点时最多三个。要回到 90 点，至少得换六点。恰好只有一种删六点的方式能留下六个候选，它们一起加入后合法。

对三份指定前态，保持原点数的最近合法终局分别唯一，需替换 2、4、6 个点。计算按实际坐标进行，不要求终局对称。[C++ 搜索](verify/distance.cpp)和[独立 Python 枚举](verify/buckets.py)从不同方向检查这一结论。三份终局都已无法直接再加一个点，其他排布仍可能容纳更多点。

## 方法与复现

MinMax Arena 求解说明见 [32 阶](https://minmaxarena.com/en/problems/no-four-on-a-circle/threads/thr-2a69ffd2-90a9-4d03-a3f5-8853fac2cdb4)、[33 阶](https://minmaxarena.com/en/problems/no-four-on-a-circle/threads/thr-517563a4-4304-4cd9-8895-573944576bef)和 [48 阶](https://minmaxarena.com/en/problems/no-four-on-a-circle/threads/thr-d64b3aae-8e2a-47f0-841c-8c2b26a6ee41)。

搜索把 $(x,y)$ 和 $(n-1-x,n-1-y)$ 配成一对，按违规四元组的半转轨道计分，增量更新一次交换的代价。[32、33 阶](src/search/packed)低分时检查替换一对或两对点的可能性。[48 阶](src/search/v19)允许删三对再逐点回填，用 2,906 个不合法样本中的共现次数处理同分选择。其中一行改编自 joegun 的站内答案，详见[来源与署名](NOTICE.md)。

[Ghosal 等](https://arxiv.org/abs/2607.05255v1)给出了渐近下界及至 30 阶的有限构造。[IRSI](https://irsi.ai/records.html#circle) 和 [de Winter](https://github.com/JoostdeWinter/minmax-arena-records/blob/c7c8adfa1affedf55bed407e9a6f78f785a017a2/no-four-on-a-circle/README.md)已有对称禁忌搜索的先例。三次成功运行不能证明某一启发式能提高成功率。

- [复现实验](REPRODUCE.md)、[种子与计时](evidence/discovery.csv)、[局部枚举结果](evidence/experiments.txt)、[矢量图](docs/figures)。
- [英文 LaTeX 源码](report/note.tex)、[参考文献](report/references.bib)、[图表生成程序](src/tools/figures.py)。

## 作者与贡献

**Hazenix** · 中南大学 · [ORCID 0009-0004-4953-1512](https://orcid.org/0009-0004-4953-1512)

Hazenix 负责选题、提出初始研究思路和指导研究方向。OpenAI Codex 设计算法、编写并运行搜索程序、推导证明、编写验证器、查阅文献、制图和撰写修订文稿，主要记录模型为 GPT-6.3 Astra。多个 AI 代理分别复核了研究结果，尚未经人类同行评审。

v1.0.1 软件与数据已存档至 Zenodo，版本 DOI 为 [10.5281/zenodo.25746756](https://doi.org/10.5281/zenodo.25746756)。存档保留了包括原版论文在内的全部 5 份发布文件。

[软件与数据引用](CITATION.cff) · [版本下载](https://github.com/Hazenix/no-four-on-a-circle/releases) · [许可说明](LICENSING.md) · [来源与署名](NOTICE.md)

程序按 MIT 许可发布。研究报告、数据和图表采用 CC BY 4.0。
