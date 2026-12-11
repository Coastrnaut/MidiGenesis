"""400 USD study, design v7.1 section 21 item 1 (b183-G5; red team of the H1 step B1, B2, B5): the G1 profile
manifest script. Writer: EL.

It lists every RC1 request-record file under the locked manifest roots whose file time is before T_cut, with its
sha256. Nothing is chosen by hand and nothing is filtered by status, lane, arm, brief, effort or outcome.

Rules, in order:
  1. Roots (B1): read from the committed roots record file itself, given as <repo> and <rev>:<path>. The H1 lock value
     is the sha256 of that file's git blob, printed in the header. Every class line of the record counts: the lines
     after the first line and before the first blank line, each "(<class>) <name>: <folder>; <folder>; ...", split at
     the last ": "; "none" means the class has no folder.
  2. One pinned commit of the output repository (B5), given with --rev and taken after the paid lanes ended. Every
     file list, file time and byte comes from that commit (`git ls-tree`, `git log`, `git cat-file`), never from a
     working tree.
  3. A request-record file is a file named "wire.jsonl" or "wire-<anything>.jsonl" (the studio's provider request
     log, the same names src/analysis/corpus.cpp reads).
  4. File time = the committer time of the first commit that added the path, up to --rev. A file is listed when it
     lies under a root and its file time is before T_cut.
  5. Holdout folders are never read: a path with a folder named "holdout" or "r6-holdout" is skipped by name (standing
     safety rule, not a hand selection).
  6. Every hash is taken over git blob bytes (B2), this script's own hash included: the script refuses to run when its
     file differs from its blob at HEAD of the repository that holds it.
It reads file bytes only to hash them; it parses no record content.

Usage: python -I manifest.py --repo DIR --rev SHA --roots-repo DIR --roots REV:PATH --t-cut 2026-12-11T03:00:00-05:00 --out FILE
Output: a writer line and "#" header lines, then one line per file: "<sha256>  <file time, UTC>  <path>", sorted by path.
Exit: 0 manifest written; 1 the roots record is marked INVALID or a listed path has no first-add commit (the manifest
is still written, marked INVALID); 2 usage error, including a script that differs from its committed blob.
"""
import argparse
import datetime
import hashlib
import os
import subprocess
import sys


def fail(text):
    """Usage error or blob mismatch: print the reason, exit 2."""
    print(text)
    sys.exit(2)


def git(repo, *args):
    return subprocess.run(["git", "-C", repo] + list(args), capture_output=True, check=True).stdout


def committed_self_sha256():
    here = os.path.dirname(os.path.abspath(__file__))
    top = git(here, "rev-parse", "--show-toplevel").decode().strip()
    rel = os.path.relpath(os.path.abspath(__file__), top).replace("\\", "/")
    blob = git(top, "cat-file", "blob", "HEAD:" + rel)
    with open(__file__, "rb") as f:
        if f.read() != blob:
            fail("this script differs from its committed blob at HEAD; commit it (eol=lf) before running")
    return hashlib.sha256(blob).hexdigest()


def is_request_record(name):
    return name == "wire.jsonl" or (name.startswith("wire-") and name.endswith(".jsonl"))


def read_roots(text):
    roots = []
    for line in text.split("\n\n")[0].splitlines()[1:]:
        if line.startswith("(") and ": " in line:
            for root in line.rsplit(": ", 1)[1].split("; "):
                root = root.strip().strip("/")
                if root and root != "none":
                    roots.append(root)
    return roots


def first_add_times(repo, rev):
    """path -> committer time (seconds) of the first commit up to rev that added it, for request-record names."""
    out = git(repo, "-c", "core.quotepath=off", "log", "--reverse", "--diff-filter=A", "--format=@%ct", "--name-only",
              rev, "--", ":(glob)**/wire.jsonl", ":(glob)**/wire-*.jsonl",
              ":(exclude,glob)**/holdout/**", ":(exclude,glob)**/r6-holdout/**").decode("utf-8")
    times, current = {}, None
    for line in out.splitlines():
        if line.startswith("@"):
            current = int(line[1:])
        elif line and line not in times:
            times[line] = current
    return times


class Blobs:
    """Reads blobs at one revision through one `git cat-file --batch` process."""

    def __init__(self, repo):
        self.p = subprocess.Popen(["git", "-C", repo, "cat-file", "--batch"], stdin=subprocess.PIPE, stdout=subprocess.PIPE)

    def read(self, rev, path):
        self.p.stdin.write(("%s:%s\n" % (rev, path)).encode("utf-8"))
        self.p.stdin.flush()
        header = self.p.stdout.readline().split()
        if header[-1] == b"missing":
            return None
        data = self.p.stdout.read(int(header[2]))
        self.p.stdout.read(1)
        return data


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--repo", required=True, help="the output repository")
    ap.add_argument("--rev", required=True, help="the pinned output-repository commit")
    ap.add_argument("--roots-repo", required=True, help="the repository holding the committed roots record")
    ap.add_argument("--roots", required=True, help="REV:PATH of the committed roots record")
    ap.add_argument("--t-cut", required=True, help="ISO time with a UTC offset")
    ap.add_argument("--out", required=True)
    a = ap.parse_args()

    script_sha = committed_self_sha256()
    t_cut = datetime.datetime.fromisoformat(a.t_cut)
    if t_cut.tzinfo is None:
        fail("--t-cut needs a UTC offset, for example -05:00")
    rev = git(a.repo, "rev-parse", "--verify", a.rev + "^{commit}").decode().strip()
    roots_blob = git(a.roots_repo, "cat-file", "blob", a.roots)
    roots_text = roots_blob.decode("utf-8")
    roots = read_roots(roots_text)
    names = git(a.repo, "ls-tree", "-r", "-z", "--name-only", rev).decode("utf-8").split("\0")
    times = first_add_times(a.repo, rev)
    blobs = Blobs(a.repo)

    listed, late, problems, late_files = [], 0, [], []
    if " INVALID" in roots_text.splitlines()[0]:
        problems.append("the roots record is marked INVALID")
    for path in names:
        parts = path.split("/")
        if not path or "holdout" in parts[:-1] or "r6-holdout" in parts[:-1] or not is_request_record(parts[-1]):
            continue
        if not any(path.startswith(r + "/") for r in roots):
            continue
        if times.get(path) is None:
            problems.append("no first-add commit found: " + path)
            continue
        added = datetime.datetime.fromtimestamp(times[path], datetime.timezone.utc)
        if added >= t_cut:
            late += 1
            late_files.append("%s (first added %s)" % (path, added.strftime("%Y-%m-%dT%H:%M:%SZ")))
            continue
        listed.append((path, hashlib.sha256(blobs.read(rev, path)).hexdigest(), added.strftime("%Y-%m-%dT%H:%M:%SZ")))

    listed.sort()
    lines = [
        "Writer: EL. G1 profile manifest (design v7.1 section 21 item 1)" + (" INVALID" if problems else ""),
        "# manifest script sha256 (git blob): " + script_sha,
        "# roots record: %s in %s, sha256 (git blob) %s" % (a.roots, os.path.abspath(a.roots_repo).replace("\\", "/"),
                                                          hashlib.sha256(roots_blob).hexdigest()),
        "# output repository: %s at pinned commit %s" % (os.path.abspath(a.repo).replace("\\", "/"), rev),
        "# file time: committer time of the first commit that added the path",
        "# T_cut: " + a.t_cut,
        "# roots: " + ("; ".join(roots) if roots else "none"),
        "# listed: %d; under the roots with file time at or after T_cut: %d; problems: %d" % (len(listed), late, len(problems)),
    ]
    lines += ["# problem: " + p for p in problems]
    lines += ["# committed after T_cut, not listed: " + f for f in late_files]
    lines += ["%s  %s  %s" % (sha, added, path) for path, sha, added in listed]
    os.makedirs(os.path.dirname(os.path.abspath(a.out)), exist_ok=True)
    with open(a.out, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    print(lines[0])
    print(lines[-1] if not listed else "listed %d, late %d, problems %d -> %s" % (len(listed), late, len(problems), a.out))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
