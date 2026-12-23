# SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
#
# SPDX-License-Identifier: MulanPSL-2.0

"""Check or fix changed C and C++ lines in RVISS."""

import argparse
import os
import re
import subprocess
from pathlib import Path


def git(*args):
    return subprocess.check_output(["git", *args])


def files(*args):
    patterns = [f"{root}/*.{ext}" for root in ("src", "include")
                for ext in ("c", "h", "cc", "cpp", "hpp")]
    paths = git(*args, "--", *patterns)
    return {os.fsdecode(name) for name in paths.split(b"\0") if name}


def changed_lines(base, name):
    # A zero-context hunk gives the exact range on the new side of the diff.
    patch = git("diff", "--no-ext-diff", "--no-color", "--no-renames", "-U0",
                base, "--", ":(literal)" + name)
    for match in re.finditer(rb"^@@ -[0-9,]+ \+(\d+)(?:,(\d+))? @@", patch, re.M):
        start, count = map(int, match.groups(default=b"1"))
        if count:
            yield f"--lines={start}:{start + count - 1}"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("base")
    parser.add_argument("--fix", action="store_true")
    args = parser.parse_args()

    cmd = ["clang-format-14", "--style=file:.clang-format"]
    subprocess.run([*cmd, "--dump-config"], check=True, stdout=subprocess.DEVNULL)
    cmd += ["-i"] if args.fix else ["--dry-run", "--Werror"]
    changed = files("diff", "--no-renames", "-z", "--name-only", "--diff-filter=AMT", args.base)
    new = files("ls-files", "-z", "--others", "--exclude-standard")
    ok = True
    for name in sorted(changed | new):
        if Path(name).is_symlink():
            continue
        lines = [] if name in new else list(changed_lines(args.base, name))
        if name not in new and not lines:
            continue
        if subprocess.run([*cmd, *lines, name]).returncode:
            ok = False
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
