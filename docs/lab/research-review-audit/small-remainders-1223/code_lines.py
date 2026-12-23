"""RP-735: do the places "file.cpp:12-20" in a paper still show what the text beside them names?
Usage, in the repository: python -I code_lines.py PAPER.md [COMMIT ...]     (default commits: f30c9b8d 3190b5597)
For every place: the file is looked up at the commits named in the same paragraph or table row, then at the default ones.
  ok       a name written in backticks beside the place stands within 5 lines of it
  look     file and lines exist, but none of those names is near: a person reads it
  WRONG    no such file at any of the commits, or fewer lines than the number says
It does not say that the sentence is true. Exit 1 when a place is WRONG."""
import re, subprocess, sys
from functools import lru_cache

PLACE = re.compile(r"([A-Za-z0-9_][A-Za-z0-9_/.-]*\.(?:cpp|h|py|cmake)):(\d+)(?:-(\d+))?")
CLOSED = ("steer", "holdout", "codex-wave", "codex-exchange", "docs/lab/owner")


def git(*args):
    done = subprocess.run(["git", *args], capture_output=True)
    return done.stdout.decode("utf-8", "replace") if done.returncode == 0 else ""


@lru_cache(None)
def names_at(commit):
    return [n for n in git("ls-tree", "-r", "--name-only", commit).splitlines() if not any(c in n.lower() for c in CLOSED)]


@lru_cache(None)
def lines_of(commit, name):
    return git("show", f"{commit}:{name}").splitlines()


def judge(name, first, last, words, commits):
    best = "WRONG"
    for commit in commits:
        for path in [n for n in names_at(commit) if n == name or n.endswith("/" + name)]:
            text = lines_of(commit, path)
            if last > len(text):
                continue
            near = "\n".join(text[max(0, first - 6):last + 5])
            if any(w in near for w in words):
                return "ok"
            best = "look"
    return best


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    default = sys.argv[2:] or ["f30c9b8d", "3190b5597"]
    count = {"ok": 0, "look": 0, "WRONG": 0}
    lines = open(sys.argv[1], encoding="utf-8").read().splitlines()
    for number, line in enumerate(lines):
        for place in PLACE.finditer(line):
            block = line if line.startswith("|") else "\n".join(lines[max(0, number - 6):number + 4])
            commits = [c for c in re.findall(r"\b[0-9a-f]{8,12}\b", block) if re.search("[a-f]", c) and names_at(c)] + default
            spans = re.findall(r"`([^`]+)`", block)
            words = {w for s in spans if not PLACE.search(s) for w in re.findall(r"[A-Za-z_][A-Za-z0-9_]{3,}", s)}
            words -= {"docs", "tests", "include", "midigenesis", "tools", "main"}
            first, last = int(place[2]), int(place[3] or place[2])
            verdict = judge(place[1], first, last, words, commits)
            count[verdict] += 1
            if verdict != "ok":
                print(f"{verdict:6} line {number + 1}: {place[0]}")
    print(sys.argv[1], count)
    return 1 if count["WRONG"] else 0


if __name__ == "__main__":
    sys.exit(main())
