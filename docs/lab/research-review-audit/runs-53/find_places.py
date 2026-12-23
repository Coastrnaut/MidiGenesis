"""List every place in the two papers that names a part of the product's code.

Run from the repository root:
  python -I docs/lab/research-review-audit/runs-53/find_places.py            writes places.tsv and prints counts
  python -I docs/lab/research-review-audit/runs-53/find_places.py --planted  runs two made-up statements

A place is one name in backticks (or a bare source file name) on one line of a paper. For each name the script asks
git, at the commit the line belongs to, whether the name exists in the code. It never judges behaviour.
"""
import re
import subprocess
import sys

PAPERS = ["docs/lab/paper/manuscript.md", "docs/lab/paper/technical-report.md"]
PIN = "f30c9b8d"
FOLDERS = ["src", "include", "tests", "tools", "cmake", "scripts", "CMakeLists.txt", "CMakePresets.json"]
CLOSED = ("holdout", "steer", "codex-wave", "codex-exchange", "docs/lab/owner")
SOURCE = re.compile(r"[\w./-]+\.(?:cpp|h|cmake|hpp|qml)(?::[\d,\- ]+)?")
COMMIT = re.compile(r"\b(?=[0-9a-f]*[0-9])(?=[0-9a-f]*[a-f])[0-9a-f]{8,12}\b")
OUT = "docs/lab/research-review-audit/runs-53/places.tsv"


def git(*args):
    done = subprocess.run(["git", *args], capture_output=True, text=True, encoding="utf-8", errors="replace")
    return done.stdout if done.returncode in (0, 1) else ""


def is_commit(name, known={}):
    if name not in known:
        known[name] = git("cat-file", "-t", name).strip() == "commit"
    return known[name]


def kind_of(text):
    """Say what sort of product name a backticked text is, or None when it is not one."""
    if SOURCE.fullmatch(text):
        return "file"
    if re.fullmatch(r"--[a-z][\w-]*(?:[ =].*)?", text):
        return "option"
    if re.fullmatch(r"[A-Z]{2,5}\d{3,4}|[A-Z]+(?:-[A-Z0-9]+)+", text):
        return "code"
    if re.fullmatch(r"[a-z]+(?:[._][a-z0-9_]+)+", text) and not re.search(r"\.(py|md|json|tsv|txt|csv|exe|mid|mgl)$", text):
        return "dotted"
    if re.fullmatch(r"[A-Za-z_][\w:]*(?:\(\))?", text) and re.search(r"[a-z][A-Z]|::|\(\)", text):
        return "symbol"
    if re.fullmatch(r"[A-Z][A-Z_]+", text):
        return "keyword"
    if re.fullmatch(r"[a-z][\w-]*(?: [\w<>=.-]+)*", text):
        return "command"
    return None


def places(lines):
    for number, line in enumerate(lines, 1):
        found = re.findall(r"`([^`]+)`", line)
        bare = SOURCE.findall(re.sub(r"`[^`]+`", " ", line))
        for text in found + bare:
            kind = kind_of(text.strip())
            if kind and not is_commit(text):
                commits = [c for c in COMMIT.findall(line) if is_commit(c)]
                yield number, text.strip(), kind, commits, line.strip()


def exists(items, commit):
    """Return the names of items that occur in the product's code at a commit, with one git grep."""
    files = [f for f in git("ls-tree", "-r", "--name-only", commit, "--", *FOLDERS).splitlines()
             if not any(word in f.lower() for word in CLOSED)]
    file_text = "\n".join(files)
    needles = {}
    for text, kind in items:
        if kind == "file":
            needles[text] = None
        else:
            needles[text] = re.sub(r"\(\)$", "", re.split(r"[ =]", text)[0] if kind == "option" else text).split("::")[-1]
    wanted = sorted({n for n in needles.values() if n})
    args = [a for n in wanted for a in ("-e", n)]
    grep = git("grep", "-h", "-o", "-F", *args, commit, "--", *FOLDERS,
               ":(exclude,icase)*holdout*", ":(exclude,icase)*steer*") if wanted else ""
    seen = set(grep.splitlines())
    joined = " ".join(seen)
    good = set()
    for text, needle in needles.items():
        if needle is None:
            name = text.split(":")[0]
            if re.search(r"(^|/)" + re.escape(name) + r"$", file_text, re.M):
                good.add(text)
        elif needle in seen or needle in joined:
            good.add(text)
    return good


def main():
    if "--planted" in sys.argv:
        lines = ["At the pin `llm_song_plan.cpp` holds `sanitizeRequest`.", "At the pin `mgl_wizard.cpp` holds `castSpellOnScore`."]
        rows = list(places(lines))
        good = exists({(r[1], r[2]) for r in rows}, PIN)
        for row in rows:
            print(row[0], row[1], row[2], "found" if row[1] in good else "NOT FOUND")
        return
    rows = [(p, *r) for p in PAPERS for r in places(open(p, encoding="utf-8").read().splitlines())]
    by_commit = {}
    for paper, number, text, kind, commits, line in rows:
        for commit in {PIN, *commits}:
            by_commit.setdefault(commit, set()).add((text, kind))
    good = {commit: exists(items, commit) for commit, items in by_commit.items()}
    with open(OUT, "w", encoding="utf-8", newline="\n") as out:
        out.write("paper\tline\tname\tkind\tat_pin\tother_commits_on_the_line\n")
        for paper, number, text, kind, commits, line in rows:
            others = " ".join(f"{c}:{'yes' if text in good[c] else 'no'}" for c in dict.fromkeys(commits) if c != PIN)
            out.write(f"{paper.split('/')[-1]}\t{number}\t{text}\t{kind}\t{'yes' if text in good[PIN] else 'no'}\t{others}\n")
    print(len(rows), "places on", len({r[:2] for r in rows}), "lines;", len({r[2] for r in rows}), "different names")


main()
