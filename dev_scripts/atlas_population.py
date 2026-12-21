"""Exercise the scheduler, calls and social memory together on the host."""
from pathlib import Path
import os
import subprocess

root = Path(__file__).resolve().parents[1]
out = root / "build/atlas-tests"
out.mkdir(parents=True, exist_ok=True)
for size in (3, 10, 11, 20, 30, 50, 64):
    binary = out / f"population-{size}"
    subprocess.run([
        os.environ.get("CC", "cc"), "-std=c99", "-O1", "-Wall", "-Wextra", "-Werror",
        "-fsanitize=address,undefined", "-Itests/atlas/mocks", "-Iinclude",
        f"-DATLAS_POPULATION_TEST={size}", "tests/atlas/population.c", "tests/atlas/spatial.c",
        "src/atlas_actor_identity.c", "src/atlas_roam.c", "src/atlas_social.c", "src/atlas_sight.c", "src/atlas_calls.c", "src/atlas_relations.c", "-o", binary,
    ], cwd=root, check=True)
    subprocess.run([binary], check=True)
