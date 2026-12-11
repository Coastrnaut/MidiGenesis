"""400 USD study, design v7.1 section 21 item 1 (b183-G5): the G1 profile manifest script. Writer: EL.

It lists every RC1 request-record file under the locked manifest roots whose mtime is before T_cut, with its
sha256. Nothing is chosen by hand and nothing is filtered by status, lane, arm, brief, effort or outcome.

Rules, in order:
  1. The roots come from the roots record (roots_record.py output, copied into the H1 lock block): every line
     that starts with "(" and holds ": " gives one class; the text after the last ": " is a list of folders split on "; ".
     "none" means the class has no folder.
  2. A request-record file is a file named "wire.jsonl" or "wire-<anything>.jsonl" (the studio's provider request
     log, the same names src/analysis/corpus.cpp reads).
  3. Only committed files count: the file list is `git ls-tree -r HEAD` of the output repository (paths only).
  4. A file is listed when it lies under a root, exists in the checkout, its bytes equal the committed blob, and its
     modification time (from the checkout named in the header, design note N-c) is before T_cut.
  5. Holdout folders are never read: a path with a folder named "holdout" or "r6-holdout" is skipped by name.
It reads file bytes only to hash them; it parses no record content.

Usage: python -I manifest.py --repo DIR --roots FILE --t-cut 2026-12-11T09:00:00-05:00 --out FILE
Exit: 0 manifest written; 1 a listed root holds a committed request-record file that is missing from the checkout or
differs from its committed blob (the manifest is still written, marked INVALID); 2 usage error.
"""
import argparse
import datetime
import hashlib
import os
import subprocess
import sys


def is_request_record(name):
    return name == "wire.jsonl" or (name.startswith("wire-") and name.endswith(".jsonl"))


def read_roots(path):
    roots = []
    with open(path, encoding="utf-8") as f:
        for line in f:
            line = line.rstrip("\n")
            if line.startswith("(") and ": " in line:
                for root in line.rsplit(": ", 1)[1].split("; "):
                    root = root.strip().strip("/")
                    if root and root != "none":
                        roots.append(root)
    return roots


def under(path, root):
    return path == root or path.startswith(root + "/")


def git_blob_id(data):
    return hashlib.sha1(b"blob %d\0" % len(data) + data).hexdigest()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--repo", required=True)
    ap.add_argument("--roots", required=True)
    ap.add_argument("--t-cut", required=True, help="ISO time with a UTC offset")
    ap.add_argument("--out", required=True)
    a = ap.parse_args()

    t_cut = datetime.datetime.fromisoformat(a.t_cut)
    if t_cut.tzinfo is None:
        sys.exit("--t-cut needs a UTC offset, for example -05:00")
    roots = read_roots(a.roots)
    head = subprocess.run(["git", "-C", a.repo, "rev-parse", "HEAD"], capture_output=True, text=True, check=True).stdout.strip()
    tree = subprocess.run(["git", "-C", a.repo, "ls-tree", "-r", "-z", "HEAD"], capture_output=True, check=True).stdout

    listed, late, problems = [], 0, []
    for entry in tree.split(b"\0"):
        if not entry:
            continue
        meta, path = entry.decode("utf-8").split("\t", 1)
        blob = meta.split()[2]
        parts = path.split("/")
        if "holdout" in parts[:-1] or "r6-holdout" in parts[:-1]:
            continue
        if not is_request_record(parts[-1]) or not any(under(path, r) for r in roots):
            continue
        full = os.path.join(a.repo, path)
        if not os.path.isfile(full):
            problems.append("missing in checkout: " + path)
            continue
        with open(full, "rb") as f:
            data = f.read()
        if git_blob_id(data) != blob:
            problems.append("differs from committed blob: " + path)
            continue
        mtime = datetime.datetime.fromtimestamp(os.stat(full).st_mtime, datetime.timezone.utc)
        if mtime >= t_cut:
            late += 1
            continue
        listed.append((path, hashlib.sha256(data).hexdigest(), mtime.strftime("%Y-%m-%dT%H:%M:%S.%fZ")))

    listed.sort()
    with open(__file__, "rb") as f:
        script_sha = hashlib.sha256(f.read()).hexdigest()
    lines = [
        "# G1 profile manifest (design v7.1 section 21 item 1)" + (" INVALID" if problems else ""),
        "# manifest script sha256: " + script_sha,
        "# output repository checkout (mtime source, note N-c): " + os.path.abspath(a.repo).replace("\\", "/"),
        "# output repository HEAD: " + head,
        "# T_cut: " + a.t_cut,
        "# roots: " + ("; ".join(roots) if roots else "none"),
        "# listed: %d; committed request-record files under the roots with mtime at or after T_cut: %d; problems: %d"
        % (len(listed), late, len(problems)),
    ]
    lines += ["# problem: " + p for p in problems]
    lines += ["%s  %s  %s" % (sha, mtime, path) for path, sha, mtime in listed]
    os.makedirs(os.path.dirname(os.path.abspath(a.out)), exist_ok=True)
    with open(a.out, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    print("\n".join(lines[:7 + len(problems)]))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
