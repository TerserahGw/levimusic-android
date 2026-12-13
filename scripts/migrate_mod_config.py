"""Offline config migration: dry-run by default, never replace existing files."""
from pathlib import Path
import argparse
import os
import shutil

def migrate(source, destination, apply=False):
    source, destination = Path(source), Path(destination)
    if source.is_symlink() or destination.is_symlink():
        raise ValueError("config symlinks are not supported")
    source, destination = source.resolve(), destination.resolve()
    if source == destination or source in destination.parents or destination in source.parents:
        raise ValueError("config directories must be separate")
    if not source.is_dir() or not (source / "settings.conf").is_file():
        raise ValueError("source must be an existing Aurelis Lyra config directory")
    if destination.exists() and not destination.is_dir():
        raise ValueError("destination must be a directory")
    files = []
    for root, dirs, names in os.walk(source, followlinks=False):
        root = Path(root)
        dirs[:] = [d for d in dirs if not (root / d).is_symlink()]
        for name in names:
            path = root / name
            if path.is_symlink() or not path.is_file() or name.endswith((".tmp", ".log", "Debug.txt")):
                continue
            target = destination / path.relative_to(source)
            if any(parent.is_symlink() for parent in [target, *target.parents]):
                raise ValueError("destination contains a symlink")
            files.append((path, target))
    copied, skipped = 0, 0
    for path, target in files:
        if target.exists():
            skipped += 1
            continue
        if apply:
            target.parent.mkdir(parents=True, exist_ok=True)
            with path.open("rb") as inp:
                try:
                    out = target.open("xb")
                except FileExistsError:
                    skipped += 1
                    continue
                try:
                    with out:
                        shutil.copyfileobj(inp, out)
                except BaseException:
                    target.unlink(missing_ok=True)
                    raise
        copied += 1
    return copied, skipped

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source")
    parser.add_argument("destination")
    parser.add_argument("--apply", action="store_true")
    args = parser.parse_args()
    copied, skipped = migrate(args.source, args.destination, args.apply)
    print(f"{'Copied' if args.apply else 'Would copy'} {copied} files; preserved {skipped} existing files.")
