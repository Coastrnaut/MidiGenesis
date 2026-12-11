"""400 USD study, design v7.1 section 21 item 1 roots rule (b194-C1): the EL roots record. Writer: EL.

It turns the RC1 lane list (rc1_lanes.json) into the roots record that research copies byte for byte into the
H1 lock-block field "manifest roots". It reads paths, modification times and counts only, never record content.

Rules, in order:
  1. Request-record files are the committed files (`git ls-tree -r HEAD` of the output repository) named
     "wire.jsonl" or "wire-<anything>.jsonl", the same names as manifest.py. Holdout folders are skipped by name.
  2. Only files whose checkout modification time is before T_cut count (note N-c: the checkout is named in the record).
  3. Each lane folder pattern ("midi/M*": * matches inside one folder name) is expanded to the real folders that hold
     a counted file. The root of a class is every such folder of its lanes, sorted, joined with "; " (note N-b: when a
     lane's records lie in more than one folder, every folder is listed, never a common parent that could hold other
     lanes' files). A class with no counted file gets the root "none".
  4. Classes are written in the order of rc1_lanes.json, which is the design's order (a), (b), (c), (d).
  5. Checks: a counted file outside every class and outside every "outside" entry is UNCLASSIFIED; a file inside two
     classes is OVERLAP. Either one makes the record INVALID (exit 1) until EL fixes the lane list.

Usage: python -I roots_record.py --repo DIR --lanes rc1_lanes.json --t-cut 2026-12-11T09:00:00-05:00 --out FILE
Exit: 0 record written and valid; 1 record written but INVALID (see its problem lines); 2 usage error.
"""
import argparse
import datetime
import fnmatch
import json
import os
import subprocess
import sys


def is_request_record(name):
    return name == "wire.jsonl" or (name.startswith("wire-") and name.endswith(".jsonl"))


def match_folder(path, pattern):
    """Return the folder of `path` that matches `pattern` (one * per folder name at most), or None."""
    want = pattern.strip("/").split("/")
    have = path.split("/")[:-1]
    if len(have) < len(want):
        return None
    if all(fnmatch.fnmatchcase(h, w) for h, w in zip(have, want)):
        return "/".join(have[:len(want)])
    return None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--repo", required=True)
    ap.add_argument("--lanes", required=True)
    ap.add_argument("--t-cut", required=True, help="ISO time with a UTC offset")
    ap.add_argument("--out", required=True)
    a = ap.parse_args()

    t_cut = datetime.datetime.fromisoformat(a.t_cut)
    if t_cut.tzinfo is None:
        sys.exit("--t-cut needs a UTC offset, for example -05:00")
    with open(a.lanes, encoding="utf-8") as f:
        cfg = json.load(f)
    head = subprocess.run(["git", "-C", a.repo, "rev-parse", "HEAD"], capture_output=True, text=True, check=True).stdout.strip()
    names = subprocess.run(["git", "-C", a.repo, "ls-tree", "-r", "-z", "--name-only", "HEAD"],
                           capture_output=True, check=True).stdout.decode("utf-8").split("\0")

    counted, late, missing = [], 0, []
    for path in names:
        parts = path.split("/")
        if not path or "holdout" in parts[:-1] or "r6-holdout" in parts[:-1] or not is_request_record(parts[-1]):
            continue
        full = os.path.join(a.repo, path)
        if not os.path.isfile(full):
            missing.append(path)
            continue
        mtime = datetime.datetime.fromtimestamp(os.stat(full).st_mtime, datetime.timezone.utc)
        if mtime < t_cut:
            counted.append(path)
        else:
            late += 1

    classes = cfg["classes"]
    roots = [dict() for _ in classes]  # per class: folder -> file count
    problems = ["MISSING in checkout: " + p for p in missing]
    for path in counted:
        hits = []
        for i, c in enumerate(classes):
            folders = [match_folder(path, p) for lane in c["lanes"] for p in lane["folders"]]
            folders = [f for f in folders if f is not None]
            if folders:
                hits.append((i, folders[0]))
        if len({i for i, _ in hits}) > 1:
            problems.append("OVERLAP (in %s): %s" % (", ".join(classes[i]["class"] + " " + classes[i]["name"] for i, _ in hits), path))
        elif hits:
            i, folder = hits[0]
            roots[i][folder] = roots[i].get(folder, 0) + 1
        elif not any(match_folder(path, p) for o in cfg.get("outside", []) for p in o["folders"]):
            problems.append("UNCLASSIFIED: " + path)

    lines = ["manifest roots (EL roots record, design v7.1 section 21 item 1 roots rule)" + (" INVALID" if problems else "")]
    for c, r in zip(classes, roots):
        lines.append("%s %s: %s" % (c["class"], c["name"], "; ".join(sorted(r)) if r else "none"))
    lines.append("")
    lines.append("Basis: T_cut %s; output repository checkout %s at HEAD %s (mtime source, note N-c); request-record files ="
                 " committed wire.jsonl and wire-*.jsonl; counted %d, at or after T_cut %d."
                 % (a.t_cut, os.path.abspath(a.repo).replace("\\", "/"), head, len(counted), late))
    lines.append("N-b resolution: a class whose records lie in more than one folder lists every folder, sorted, joined with \"; \".")
    lines.append("Lane records that name each folder:")
    for c, r in zip(classes, roots):
        for lane in c["lanes"]:
            lines.append("  %s %s: %s -> %s" % (c["class"], lane["lane"], ", ".join(lane["folders"]), lane["named_by"]))
        for folder in sorted(r):
            lines.append("    %s files: %d" % (folder, r[folder]))
    for o in cfg.get("outside", []):
        lines.append("  outside every class: %s (%s)" % (", ".join(o["folders"]), o["reason"]))
    lines += ["problem: " + p for p in problems]

    os.makedirs(os.path.dirname(os.path.abspath(a.out)), exist_ok=True)
    with open(a.out, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    print("\n".join(lines[:len(classes) + 1]))
    print("counted %d, late %d, problems %d -> %s" % (len(counted), late, len(problems), a.out))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
