"""Replay a frozen run from its initial seed. No writes outside a temporary directory."""
import argparse
from hashlib import sha256
from pathlib import Path
import os
import platform
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parent
RUNS = {
    32: (62, 32132, 400, 250000, 90, 3508),
    33: (64, 33009, 130, 200000, 37, 89470),
    48: (90, 4815488, 264, 168000, 225, 162639),
}

def replay(n, trace=False):
    k, seed, starts, steps, restart, step = RUNS[n]
    name = f"n{n}-k{k}"
    source = ROOT / "src/search"
    flags = [os.environ.get("CXX", "clang++"), "-O3", "-std=c++17"]
    training = "-"
    if n == 48:
        if platform.machine() in ("arm64", "aarch64"):
            flags.append("-mcpu=native")
        flags.extend("-DDEEPER -DEXTRA_CENTER -DJOIN -DISLAND -DREFIT -DLEARN -DPOLICIES".split())
        training = ROOT / "data/training/elite48.txt"
        if sha256(training.read_bytes()).hexdigest() != "1057a86c1e2f5355cc3c5be823bc2dd5d3a7f35d4d89e50a4bd618bb4450baf2":
            raise ValueError("the frozen training file has changed")
        flags.append(source / "v19/walk.cpp")
        limits = ["512", "5", "4"]
    else:
        flags.extend(["-DPACKED", "-DPREFETCH", source / "packed/tabu.cpp"])
        limits = ["512", "9"]
    with tempfile.TemporaryDirectory() as folder:
        run = Path(folder)
        if trace:
            # Copy the original solver. Instrument just the winning restart.
            body = flags.pop().read_text()
            loop = "for(int run=0;run<runs;run++){"
            stop = "if(!raw)return 0;"
            if body.count(loop) != 1 or body.count(stop) != 1:
                raise RuntimeError("unexpected solver source")
            body = body.replace(loop, "for(int run=225;run<runs;run++){")
            body = body.replace(stop, r"""if(!raw){
                assert(run==225 && step==162639 && value==3);
                ofstream(prefix+"-before.json")<<state.json(target)<<'\n';
                return 0;
            }""")
            (run/"trace.cpp").write_text(body)
            flags.extend(["-I", source/"v19", "trace.cpp"])
        subprocess.run([*flags, "-o", "solver"], cwd=run, check=True)
        args = ["./solver", *map(str, (n,k,seed,starts,steps,0,2,1,1,1)), training, name, *limits]
        print(f"{name} seed={seed} starts={starts} steps={steps}", flush=True)
        with subprocess.Popen(args, cwd=run, text=True, stdout=subprocess.PIPE) as process:
            last = ""
            for line in process.stdout:
                if line.startswith("run ") and int(line.split()[1]) % 20 == 0:
                    print(line.strip(), flush=True)
                if line.startswith("best 0 "):
                    last = line.split("[")[0].strip()
            if process.wait():
                raise RuntimeError(f"solver exited with {process.returncode}")
        print(last, flush=True)
        moves = step if trace else restart*steps+step
        if not last.startswith(f"best 0 run {restart} step {step} moves {moves} "):
            raise RuntimeError("trajectory changed, check compiler and C++ standard library")
        got = (run / (name+"-0.json")).read_bytes()
        if got != (ROOT/"data/solutions"/(name+".json")).read_bytes():
            raise ValueError("replayed certificate differs")
        if (n != 48 or trace) and (run / (name+"-before.json")).read_bytes() != (ROOT/"data/predecessors"/(name+".json")).read_bytes():
            raise ValueError("replayed predecessor differs")
        print(name, "identical", sha256(got).hexdigest(), flush=True)

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("order", choices=sorted(RUNS), type=int, nargs="?")
    parser.add_argument("--trace", action="store_true", help="only replay restart 225 of order 48, checking its predecessor")
    options = parser.parse_args()
    if options.trace and options.order != 48:
        parser.error("--trace requires order 48")
    for order in ([options.order] if options.order else RUNS):
        replay(order, options.trace)
