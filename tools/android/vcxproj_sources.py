#!/usr/bin/env python3
"""Parse SexyAppBase.vcxproj ClCompile entries and print a normalized source list.

Usage:  python tools/android/vcxproj_sources.py [--json OUT]
Output: one source path per line (relative to repo root), sorted.
"""
import io
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
VCXPROJ = os.path.join(ROOT, "SexyAppFramework", "SexyAppBase.vcxproj")


def normalize(path: str) -> str:
    p = path.replace("\\", "/")
    while p.startswith("../"):
        p = p[3:]
    p = os.path.normpath(p).replace("\\", "/")
    return p


def main() -> int:
    with io.open(VCXPROJ, encoding="utf-8", errors="replace") as f:
        text = f.read()
    items = re.findall(r'<ClCompile\s+Include="([^"]+)"', text)
    sources = sorted({normalize(i) for i in items})
    if "--json" in sys.argv:
        out = sys.argv[sys.argv.index("--json") + 1]
        with io.open(out, "w", encoding="utf-8") as f:
            json.dump(sources, f, indent=2)
    for s in sources:
        print(s)
    print(f"# total: {len(sources)}", file=sys.stderr)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
