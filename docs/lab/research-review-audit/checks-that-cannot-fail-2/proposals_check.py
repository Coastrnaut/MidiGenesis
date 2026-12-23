"""Does each "now" text of checks-that-cannot-fail-2.md stand exactly once in the line it names? Run from the repository root."""
import re

page = open("docs/lab/research-review-audit/checks-that-cannot-fail-2.md", encoding="utf-8").read()
found = re.findall(r'^- \*\*(docs/[^:]+):(\d+)\*\*.*\n  - now: "(.*)"\n  - proposed: "(.*)"$', page, re.M)
bad = 0
for name, line, old, new in found:
    text = open(name, encoding="utf-8").read().split("\n")[int(line) - 1]
    if text.count(old) != 1:
        bad += 1
        print("NOT ONCE:", name, line, text.count(old), old[:60])
print(len(found), "proposals,", bad, "whose old text does not stand once in its line;", page.count("  - now: "), "old texts on the page")
