"""Try the proposed pairs on copies of the two papers.  python -X utf8 -I pairs.py REPO SCRATCH"""
import re, subprocess, sys
from pathlib import Path
repo, scratch = Path(sys.argv[1]), Path(sys.argv[2])
paper = repo / "docs/lab/paper"
text = (Path(__file__).parent / "pairs.md").read_text(encoding="utf-8")
pairs = re.findall(r"`([a-z-]+\.md)`\*\*\n\n```text\nOLD: (.*)\nNEW: (.*)\n```", text)
fixed = next(l for l in (paper / "manuscript.md").read_text(encoding="utf-8").splitlines() if "Consequences fixed before the runs" in l)
docs, bad = {}, 0
for number, (name, old, new) in enumerate(pairs, 1):
    now = docs.setdefault(name, (paper / name).read_text(encoding="utf-8"))
    source = (paper / name).read_text(encoding="utf-8")
    if source.count(old) != 1 or now.count(old) != 1 or old in fixed:
        bad += 1
        print("pair", number, name, "found", source.count(old), "times")
    docs[name] = now.replace(old, new, 1)
print(len(pairs), "pairs,", text.count("OLD: "), "OLD lines,", bad, "bad")
scratch.mkdir(parents=True, exist_ok=True)
for name, new in docs.items():
    old = (paper / name).read_text(encoding="utf-8")
    copy = scratch / name
    copy.write_text(new, encoding="utf-8", newline="\n")
    print(name, "lines", old.count("\n"), new.count("\n"))
    print(subprocess.run([sys.executable, "-X", "utf8", str(paper / "tools/check_tables.py"), str(copy)], capture_output=True, text=True, encoding="utf-8").stdout.strip())
