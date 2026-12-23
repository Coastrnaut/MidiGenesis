"""Which headers that name a passed id does no window, command or MCP file reach through #include?

Usage: python -X utf8 unreached.py SOURCE_COPY IDS_TSV      (SOURCE_COPY holds src/ and include/ of main)
A hint for reading, not a verdict: an included header can still hold a function that nobody calls.
"""
import collections, os, re, sys

root, table = sys.argv[1:3]
text = {}
for top in ("src", "include"):
    for folder, _, names in os.walk(os.path.join(root, top)):
        for name in names:
            path = os.path.join(folder, name)
            if name.endswith((".cpp", ".h")):
                text[os.path.relpath(path, root).replace("\\", "/")] = open(path, encoding="utf8", errors="replace").read()
short = {p.split("include/", 1)[1]: p for p in text if p.startswith("include/")}


def included(path):
    for name in re.findall(r'#include "([^"]+)"', text[path]):
        near = os.path.normpath(os.path.join(os.path.dirname(path), name)).replace("\\", "/")
        yield short.get(name) or (near if near in text else None)


ENTRY = ("src/cli", "src/cli_ws", "src/gui", "src/mcp", "src/studio")
own_source = collections.defaultdict(set)      # header -> sources that implement it (same file stem)
for p in text:
    own_source[os.path.splitext(os.path.basename(p))[0]].add(p)
seen, todo = set(), [p for p in text if p.startswith(ENTRY) and p.endswith(".cpp")]
while todo:
    p = todo.pop()
    if p in seen:
        continue
    seen.add(p)
    for q in included(p):
        if q and q not in seen:
            todo.append(q)
            todo.extend(s for s in own_source[os.path.splitext(os.path.basename(q))[0]] if s.endswith(".cpp"))
assert "include/midigenesis/analysis/theme_check.h" in seen, "a header that a command uses must be reached"
passed = set(re.findall(r"(MG-\d+):pass", open(table, encoding="utf8").read()))
for p in sorted(text):
    if p.startswith("include/") and p not in seen:
        head = "\n".join(text[p].splitlines()[:6])
        for i in sorted(set(re.findall(r"MG-\d+", head)) & passed):
            print(i, p, sep="\t")
