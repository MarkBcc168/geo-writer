"""Time full triangle trials. Run from a checkout with a built executable."""
from pathlib import Path
from subprocess import DEVNULL, run
from time import perf_counter

root = Path(__file__).resolve().parents[1]
for points in (100, 150, 200):
    source = f"seed=1\npoints={points}\ntriangle(A,B,C)\n"
    start = perf_counter()
    run([root / "geo-writer"], cwd=root, input=source, text=True,
        stdout=DEVNULL, check=True)
    print(f"+{points} points in {perf_counter() - start:.2f} s", flush=True)
