"""Try the pairs of argument-map-against-papers.md on a copy of the repository's docs, never on the repository itself.

    python -X utf8 try_pairs.py PAGE COPY      COPY holds docs/lab/paper; its files are changed

Each old text must occur once, no line may be added or removed, and every .json must still parse.
"""
import json
import re
import sys
from pathlib import Path

page = Path(sys.argv[1]).read_text(encoding="utf-8")
paper = Path(sys.argv[2]) / "docs/lab/paper"
pairs = re.findall(r"\*\*\d+\. [^,]+, `([^`]+)`\*\*\n\n```text\nOLD: (.*)\nNEW: (.*)\n```", page)
problems = 0
for number, (name, old, new) in enumerate(pairs, 1):
    path = paper / name
    text = path.read_bytes()
    count = text.count(old.encode())
    if count != 1:
        problems += 1
        print(f"pair {number}, {name}: the old text occurs {count} times")
        continue
    changed = text.replace(old.encode(), new.encode())
    if changed.count(b"\n") != text.count(b"\n"):
        problems += 1
        print(f"pair {number}, {name}: the number of lines changed")
    path.write_bytes(changed)
for name in {name for name, _, _ in pairs if name.endswith(".json")}:
    json.loads((paper / name).read_text(encoding="utf-8"))
print(len(pairs), "pairs,", problems, "problems")
