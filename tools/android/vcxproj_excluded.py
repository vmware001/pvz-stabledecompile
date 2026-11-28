#!/usr/bin/env python3
"""Inspect SexyAppBase.vcxproj: which ClCompile entries are excluded per config."""
import io
import os
import re
import sys
import xml.etree.ElementTree as ET

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
VCXPROJ = os.path.join(ROOT, "SexyAppFramework", "SexyAppBase.vcxproj")

NS = "{http://schemas.microsoft.com/developer/msbuild/2003}"


def main() -> int:
    tree = ET.parse(VCXPROJ)
    root = tree.getroot()
    config = sys.argv[1] if len(sys.argv) > 1 else "ReleaseGOTY|Win32"
    for item in root.iter(NS + "ClCompile"):
        inc = item.get("Include")
        if not inc:
            continue
        excluded = False
        for child in item:
            if child.tag == NS + "ExcludedFromBuild":
                cond = child.get("Condition", "")
                if config in cond and (child.text or "").strip().lower() == "true":
                    excluded = True
        print(("EXCL " if excluded else "KEEP ") + inc)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
