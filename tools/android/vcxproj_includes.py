#!/usr/bin/env python3
"""Dump AdditionalIncludeDirectories blocks from SexyAppBase.vcxproj."""
import io
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
VCXPROJ = os.path.join(ROOT, "SexyAppFramework", "SexyAppBase.vcxproj")

with io.open(VCXPROJ, encoding="utf-8", errors="replace") as f:
    s = f.read()

for m in re.finditer(r"<AdditionalIncludeDirectories>(.*?)</AdditionalIncludeDirectories>", s, re.S):
    body = m.group(1).strip()
    if body and body != "%(AdditionalIncludeDirectories)":
        print("---")
        for part in body.split(";"):
            part = part.strip()
            if part:
                print(part)
