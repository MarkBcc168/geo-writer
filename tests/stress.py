"""Run each seed independently to count groups left after proof filtering."""
import re
import subprocess
from pathlib import Path

root = Path(__file__).resolve().parents[1]
triangle = "triangle(A,B,C)"
cases = {
    "triangle": triangle,
    "symmetric": "symmetry=B,C\n" + triangle,
    "affine": "only=midpoint,reflect_point,parallelogram\n" + triangle,
    "cyclic": "cyclic_quadrilateral(A,B,C,D)",
}

for points, start in [(8, 1), (12, 31)]:
    for name, base in cases.items():
        counts = []
        for seed in range(start, start + 30):
            source = f"points={points}\nseed={seed}\n{base}\n"
            output = subprocess.check_output(
                [root / "geo-writer"], cwd=root, input=source, text=True, stderr=subprocess.PIPE
            )
            count = int(re.search(r"^(\d+) theorem groups?$", output, re.M)[1])
            counts.append(count)
            if count:
                print(f"{name} +{points} seed {seed}: {count} groups")
        print(f"TOTAL {name} +{points}: {sum(counts)} groups")
