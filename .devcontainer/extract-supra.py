#!/usr/bin/env python3
"""Extract a Supra archive into the devcontainer tool directory."""

import argparse
from pathlib import Path
import shutil
import tarfile


def extract(archive: Path, destination: Path) -> None:
    destination.mkdir()
    with tarfile.open(archive, "r:gz") as package:
        package.extractall(destination, filter="data")

    # Unwrap archives that contain one top-level directory.
    while True:
        entries = list(destination.iterdir())
        if len(entries) != 1 or not entries[0].is_dir() or entries[0].is_symlink():
            break
        wrapper = entries[0]
        if wrapper.name.lower() == "bin":
            break
        temporary = destination.with_name(destination.name + ".unwrap")
        wrapper.rename(temporary)
        for child in temporary.iterdir():
            shutil.move(str(child), destination / child.name)
        temporary.rmdir()

    # Expose bin/ when the archive keeps it in a nested platform directory.
    bin_dir = destination / "bin"
    if not bin_dir.exists() and not bin_dir.is_symlink():
        executable = next(
            (path for path in destination.rglob("af") if path.parent.name.lower() == "bin"),
            None,
        )
        if executable is None:
            raise FileNotFoundError("Supra archive has no bin/af")
        bin_dir.symlink_to(executable.parent.relative_to(destination), target_is_directory=True)

    print("Supra archive extracted.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path)
    parser.add_argument("destination", type=Path)
    args = parser.parse_args()
    extract(args.archive, args.destination)
