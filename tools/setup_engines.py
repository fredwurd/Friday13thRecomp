#!/usr/bin/env python3
"""Check out the engine repositories at the exact commits this project uses.

Usage:
    python tools/setup_engines.py

Run this once from the project root, in a Git clone or in an extracted source
zip. It needs Git and network access. It creates or updates nesrecomp/,
recomp-ui/ and rl-achievements/, fetches the nested NESRecomp repositories,
and checks that every checkout is at the recorded commit.
"""
from __future__ import annotations

import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

ENGINES = [
    {
        "path": "nesrecomp",
        "url": "https://github.com/mstan/nesrecomp.git",
        "commit": "f05a10a2064801fc685d746ca267b7dea5db6591",
        "nested": {
            "lib/recomp-net": "1982ad0a085c9373d738f7e5d756e1ff2197f00c",
            "lib/retcomm-rbengine": "2a03e73693acee0fb78076ea058642c931bef12e",
            "external/shared-cores/recomp-audio-core": "71ad70dcb2f142cc9f387c445d5fcfe67cc6826f",
            "external/shared-cores/recomp-diagnostics-core": "d725451ed713ed3005b2c7b7682855a0f0820748",
            "external/shared-cores/recomp-input-core": "9eb46f920365d14f544c28b653cfe07e21687670",
            "external/shared-cores/recomp-mod-core": "7bf874d692243bba04edba9c277bb6b28153a5d8",
            "external/shared-cores/recomp-persistence-core": "860aee5313b36cba444de04007c09200ed79274a",
            "external/shared-cores/recomp-presentation-core": "3a2126baead8d294d42894127c295e5ba15e7895",
        },
    },
    {
        "path": "recomp-ui",
        "url": "https://github.com/RetroPortingToolKit/recomp-ui.git",
        "commit": "6b3e908b713008bcc28b50940aa6af585eab6fdf",
        "nested": {},
    },
    {
        "path": "rl-achievements",
        "url": "https://github.com/elripalda/RecompAchievements.git",
        "commit": "3b95f14d195a56e24cc12608d52b408398bd561a",
        "nested": {},
    },
]


def fail(message: str) -> None:
    print(f"error: {message}", file=sys.stderr)
    raise SystemExit(1)


def git(*args: str) -> str:
    command = ["git", "-c", "advice.detachedHead=false", *args]
    result = subprocess.run(
        command,
        cwd=ROOT,
        text=True,
        encoding="utf-8",
        errors="replace",
        capture_output=True,
    )
    if result.returncode != 0:
        if result.stdout.strip():
            print(result.stdout.rstrip(), file=sys.stderr)
        if result.stderr.strip():
            print(result.stderr.rstrip(), file=sys.stderr)
        fail(f"Git command failed ({result.returncode}): {' '.join(command)}")
    return result.stdout.strip()


def head_of(repo: Path) -> str:
    return git("-C", str(repo), "rev-parse", "HEAD")


def ensure_engine(entry: dict) -> None:
    relative = entry["path"]
    dest = ROOT / relative
    url = entry["url"]
    commit = entry["commit"]

    if dest.exists() and not dest.is_dir():
        fail(f"{relative} exists and is not a folder.")
    if dest.is_dir() and any(dest.iterdir()):
        if not (dest / ".git").exists():
            fail(
                f"{relative} exists but is not a Git checkout. "
                "Move it away, then run this script again."
            )
        if head_of(dest) != commit:
            print(f"{relative}: fetching {commit}")
            if git("-C", str(dest), "rev-parse", "--is-shallow-repository") == "true":
                git("-C", str(dest), "fetch", "--quiet", "--unshallow", "origin")
            else:
                git("-C", str(dest), "fetch", "--quiet", "origin")
            git("-C", str(dest), "checkout", "--quiet", "--detach", commit)
    else:
        if dest.exists():
            dest.rmdir()
        print(f"{relative}: cloning {url}")
        git("clone", "--quiet", url, str(dest))
        git("-C", str(dest), "checkout", "--quiet", "--detach", commit)

    head = head_of(dest)
    if head != commit:
        fail(f"{relative} is at {head}, expected {commit}.")

    if (dest / ".gitmodules").exists():
        git("-C", str(dest), "submodule", "update", "--init", "--recursive", "--quiet")

    # Submodule folders are checked below, so ignore them in the top-level
    # status. This lets a pin bump update nested checkouts instead of
    # reporting them as local changes before submodule update runs.
    if git("-C", str(dest), "status", "--porcelain", "--untracked-files=no", "--ignore-submodules=all"):
        fail(f"{relative} has local changes. Restore or move them away, then run this script again.")

    for nested_path, nested_commit in entry["nested"].items():
        nested = dest / nested_path
        if not (nested / ".git").exists():
            fail(f"{relative}/{nested_path} is missing. Run git -C {relative} submodule update --init --recursive.")
        got = head_of(nested)
        if got != nested_commit:
            fail(f"{relative}/{nested_path} is at {got}, expected {nested_commit}.")
        if git("-C", str(nested), "status", "--porcelain", "--untracked-files=no", "--ignore-submodules=all"):
            fail(f"{relative}/{nested_path} has local changes. Restore or move them away, then run this script again.")

    print(f"{relative}: OK at {commit}")
    for nested_path, nested_commit in entry["nested"].items():
        print(f"  {nested_path}: OK at {nested_commit}")


def main() -> int:
    if not shutil.which("git"):
        fail("Git was not found. Install Git and run this script again.")
    for entry in ENGINES:
        ensure_engine(entry)
    print("All engine repositories are at the pinned commits.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
