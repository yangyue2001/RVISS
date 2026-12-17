# SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
#
# SPDX-License-Identifier: MulanPSL-2.0

"""Reject CJK characters in repository text outside documentation and licenses."""

import os
import re
import subprocess
import sys
from pathlib import Path

# Match the Unicode ranges in AnserCore's no-cjk-code-check.
CJK = re.compile(
    r"[\u3000-\u30ff\u3400-\u4dbf\u4e00-\u9fff\uac00-\ud7ff"
    r"\uf900-\ufaff\uff00-\uffef\U00020000-\U00032fff]"
)


def main():
    files = subprocess.check_output([
        "git", "ls-files", "-z", "--cached", "--others", "--exclude-standard",
        "--", ":!LICENSE", ":!LICENSES/**", ":!*.md", ":!*.rst",
    ])
    failed = False
    for name in files.split(b"\0"):
        if not name:
            continue
        path = Path(os.fsdecode(name))
        if path.is_symlink() or not path.is_file():
            continue
        data = path.read_bytes()
        if b"\0" in data[:8000]:
            continue
        for number, line in enumerate(data.decode("utf-8", errors="replace").split("\n"), 1):
            if CJK.search(line):
                print(f"{path}:{number}: {line}")
                failed = True
    if failed:
        print("Use English in source files, including comments and strings.", file=sys.stderr)
    return int(failed)


if __name__ == "__main__":
    raise SystemExit(main())
