"""Apply the pairs of fresh-read-1223.md to scratch copies of the papers and check them.

    python -I check_pairs.py PAGE PAPER_FOLDER SCRATCH_FOLDER
"""
import re
import sys
from pathlib import Path

page, papers, scratch = map(Path, sys.argv[1:4])
pairs = re.findall(r"\*\*(\d+)\. [^`\n]*`([\w.-]+)`\*\*\n```text\nOLD: (.*?)\nNEW: (.*?)\n```", page.read_text(encoding="utf-8"), re.S)
texts, problems = {}, 0
for number, name, old, new in pairs:
    source = (papers / name).read_text(encoding="utf-8")
    found = source.count(old)
    text = texts.setdefault(name, source)
    if found != 1 or text.count(old) != 1 or old.count("\n") != new.count("\n") or old == new:
        problems += 1
        print(f"pair {number}: old text {found}x in the file, {text.count(old)}x after earlier pairs, "
              f"lines {old.count(chr(10))} -> {new.count(chr(10))}")
    texts[name] = text.replace(old, new)
for name, text in texts.items():
    (scratch / name).write_text(text, encoding="utf-8", newline="\n")
    print(name, "lines", (papers / name).read_text(encoding="utf-8").count("\n"), "->", text.count("\n"))
print("pairs", len(pairs), "problems", problems)
