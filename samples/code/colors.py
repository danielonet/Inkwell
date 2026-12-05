#!/usr/bin/env python3
"""A short script to look at."""

import json
from dataclasses import dataclass


@dataclass
class File:
    name: str
    size: int = 0


def describe(files):
    # Comments, keywords, strings and numbers
    total = sum(f.size for f in files)
    return json.dumps({"count": len(files), "bytes": total, "ok": True})


print(describe([File("a.txt", 12), File('b.md', 34)]))
