"""Plant contradictions in scratch copies and show what numbers.py lists that it did not list before.

    python -I plants.py MANUSCRIPT REPORT SCRATCH_FOLDER
"""
import subprocess
import sys
from pathlib import Path

PLANTS = [("one digit pair swapped", 0, "of which 595 had", "of which 559 had"),
          ("a far-off number", 0, "736 of 1,064 counted paid cells gave no", "512 of 1,064 counted paid cells gave no"),
          ("a second far-off number, chosen after list F was added", 1, "recall 670 of 670 (0.997", "recall 512 of 670 (0.997"),
          ("words only", 0, "leg (deviation item 39) has not run", "leg (deviation item 39) has been run")]


def listed(files):
    script = Path(__file__).with_name("numbers.py")
    run = subprocess.run([sys.executable, "-X", "utf8", "-I", str(script), *map(str, files)], capture_output=True, encoding="utf-8", check=True)
    return run.stdout.splitlines()


papers, scratch = [Path(p) for p in sys.argv[1:3]], Path(sys.argv[3])
before = set(listed(papers))
for name, which, old, new in PLANTS:
    copies = [scratch / f"plant-{p.name}" for p in papers]
    for source, copy in zip(papers, copies):
        text = source.read_text(encoding="utf-8")
        if source == papers[which]:
            if text.count(old) != 1:
                print(name, "- old text found", text.count(old), "times")
            text = text.replace(old, new)
        copy.write_text(text, encoding="utf-8", newline="\n")
    fresh = [line for line in listed(copies) if line not in before]
    print(f"PLANT {name}: {old!r} -> {new!r}: {len(fresh)} new lines")
    for line in fresh[:12]:
        print("   ", line[:230])
