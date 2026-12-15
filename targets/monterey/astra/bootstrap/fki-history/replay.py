"""Reconstruct the unbound source at each recorded transition."""
from pathlib import Path
from hashlib import sha256
from tempfile import TemporaryDirectory
import argparse
import json
import shutil
import subprocess


def digest(path):
    return sha256(path.read_bytes()).hexdigest()


def main():
    here = Path(__file__).resolve().parent
    index = json.loads((here / "history.json").read_text())
    steps = index["steps"]
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--stage", choices=[s["stage"] for s in steps])
    parser.add_argument("--out", type=Path)
    args = parser.parse_args()
    if bool(args.stage) != bool(args.out):
        parser.error("Use --stage and --out together")
    if args.out and (args.out.exists() or args.out.is_symlink()):
        parser.error("Choose a new directory")

    with TemporaryDirectory() as scratch:
        work = Path(scratch) / "source"
        for key in index["paths"]:
            if Path(key).is_absolute() or ".." in Path(key).parts:
                raise SystemExit("Invalid path " + key)
            src = here.parents[1] / key
            if src.is_symlink() or not src.is_file():
                raise SystemExit("Missing regular source " + key)
            (work / key).parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(src, work / key)
        for row in reversed(steps):
            actual = sorted(str(p.relative_to(work)) for p in work.rglob("*") if p.is_file())
            lines = "".join(digest(work / k) + "  " + k + "\n" for k in actual)
            if actual != index["paths"] or sha256(lines.encode()).hexdigest() != row["sha256"]:
                raise SystemExit("Source mismatch at " + row["stage"])
            print(row["stage"], row["sha256"])
            if args.stage == row["stage"]:
                shutil.copytree(work, Path(scratch) / "selected")
            if "patch" in row:
                patch = here / row["patch"]
                if patch.is_symlink() or digest(patch) != row["patch_sha256"]:
                    raise SystemExit("Patch mismatch at " + row["stage"])
                subprocess.run(["patch", "--batch", "--silent", "--fuzz=0", "-R", "-p1"],
                               cwd=work, input=patch.read_bytes(), check=True)
        if args.out:
            shutil.copytree(Path(scratch) / "selected", args.out)
        print("Verified", len(steps), "stages and", len(actual), "paths per stage")


if __name__ == "__main__":
    main()
