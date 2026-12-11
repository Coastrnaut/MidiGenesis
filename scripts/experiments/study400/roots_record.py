"""400 USD study, design v7.1 section 21 item 1 roots rule (b194-C1, research rulings 137 and 139): the EL roots
record.
Writer: EL.

It turns the RC1 lane list (rc1_lanes.json) into the roots record that research copies byte for byte into the
H1 lock-block field "manifest roots". It reads paths, modification times, and from each run's records only two
fields: the binary sha256 and the active key. It never reads request content.

Rules, in order:
  1. Request-record files are the committed files (`git ls-tree -r HEAD` of the output repository) named
     "wire.jsonl" or "wire-<anything>.jsonl", the same names as manifest.py. Holdout folders are skipped by name.
     Only files whose checkout modification time is before T_cut count (note N-c: the checkout is named in the record).
  2. A record's run folder is the folder that holds it. Its lane is the first lane in rc1_lanes.json with a folder
     pattern that matches ("midi/M*": * matches inside one folder name). Only the "outside" entries (made before the
     freeze) are left out; a run in no lane is classed as an unlisted lane (rule 4) and flagged.
  3. Each run's records give (rulings 137 and 139):
       binary: the lane's "binary_record" line if the lane names one, else the last line of any committed
               operator-binary.log whose `--out` is the run folder or the nearest folder above it (field binary_sha256);
       key:    the first key snapshot found for the run folder (see key_candidates), field "active" of the key ring.
     When a field is not found it is written "not recorded" with the list of files searched, and the run is flagged.
  4. Class, first match wins (research ruling 140): (b) lane O and (c) lane P1, by the lane's own driver records;
     then (a) any other run whose binary is the frozen binary, on any key (the key is cited when recorded); then (d)
     everything else after the freeze: a fixed (d) lane keeps its name, a ring or unlisted lane becomes
     "<lane> (not the frozen ring)" or "<lane> (binary not recorded)". Nothing stays unclassed.
  5. Roots (note N-b, ruling 137 item 2): every run folder of a class, sorted, joined with "; ", never a parent
     folder. A class with no counted record gets the root "none". Classes come in the order (a), (b), (c), (d).
  6. Only a committed record missing from the checkout makes the record INVALID (exit 1). Flags do not.

Usage: python -I roots_record.py --repo DIR --lanes rc1_lanes.json --t-cut 2026-12-11T09:00:00-05:00 --out FILE
Exit: 0 record written and valid; 1 record written but INVALID (see its problem lines); 2 usage error.
"""
import argparse
import datetime
import fnmatch
import json
import os
import re
import subprocess
import sys

OUT_PREFIX = re.compile(r"^[A-Za-z]:/GIT/MidiGenesis-out/", re.IGNORECASE)


def is_request_record(name):
    return name == "wire.jsonl" or (name.startswith("wire-") and name.endswith(".jsonl"))


def match_folder(folder, pattern):
    """True when `folder` is the pattern's folder or lies below it."""
    want = pattern.strip("/").split("/")
    have = folder.split("/")
    return len(have) >= len(want) and all(fnmatch.fnmatchcase(h, w) for h, w in zip(have, want))


def read_text(repo, path):
    with open(os.path.join(repo, path), encoding="utf-8", errors="replace") as f:
        return f.read()


def operator_log_lines(repo, paths):
    """(out folder, binary sha256, cited file) for every operator-binary.log line that has both fields."""
    lines = []
    for path in paths:
        if path.split("/")[-1] != "operator-binary.log":
            continue
        for line in read_text(repo, path).splitlines():
            sha = re.search(r"binary_sha256=([0-9a-f]{64})", line)
            out = re.search(r"--out (\S+)", line)
            if sha and out:
                folder = OUT_PREFIX.sub("", out.group(1).replace("\\", "/")).strip("/")
                lines.append((folder, sha.group(1), path))
    return lines


def find_binary(run, lane, log_lines, repo):
    record = lane.get("binary_record")
    if record:
        for line in read_text(repo, record["file"]).splitlines():
            if record["line_has"] in line:
                sha = re.search(r"[0-9a-f]{64}", line)
                if sha:
                    return sha.group(0), "%s (line with %s)" % (record["file"], record["line_has"])
        return None, "searched " + record["file"]
    best = None
    for folder, sha, path in log_lines:  # later lines win among equal folders
        if run == folder or run.startswith(folder + "/"):
            if best is None or len(folder) >= len(best[0]):
                best = (folder, sha, path)
    if best:
        return best[1], "%s (binary_sha256, --out %s)" % (best[2], best[0])
    return None, "searched " + (", ".join(sorted({p for _, _, p in log_lines})) or "no operator-binary.log")


def key_candidates(run):
    """Every file that can hold a run's key snapshot, in search order: files named after the run folder or a folder
    above it, then the driver's numbered before-N file for runs named like p01_... or r001_..."""
    found = []
    folder = run
    while folder:
        parent, _, name = folder.rpartition("/")
        prefix = name.split("-")[0]
        for candidate in (parent + "/" + name + "-spend-before.json", parent + "/before-" + name + ".json",
                          folder + "/spend-before.json", parent + "/" + name + "-before.json",
                          parent + "/" + name + "-spend-before.txt", parent + "/" + name + "-before-seg1.json",
                          parent + "/" + name + "-spend-after.json", parent + "/" + name + "-spend-after.txt",
                          parent + "/" + prefix + "-spend-before.txt", parent + "/" + prefix + "-spend-after.txt"):
            found.append(candidate.lstrip("/"))
        folder = parent
    parent, _, name = run.rpartition("/")
    number = re.match(r"[a-z](\d+)_", name)  # driver row position, as in p01_... and r001_...
    if number:
        rerun = re.search(r"-a\d+$", name)
        k = str(int(number.group(1))) + (rerun.group(0) if rerun else "")
        found += [parent + "/before-" + k + ".json", parent + "/state/before-" + k + ".json"]
    return found


def find_key(run, committed, repo):
    candidates = key_candidates(run)
    for path in candidates:
        if path in committed:
            key = re.search(r"active\W{0,4}(key-\d+)", read_text(repo, path))
            if key:
                return key.group(1), path + " (key ring active)"
    return None, "searched " + ", ".join(candidates)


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
    committed = [p for p in subprocess.run(["git", "-C", a.repo, "ls-tree", "-r", "-z", "--name-only", "HEAD"],
                                           capture_output=True, check=True).stdout.decode("utf-8").split("\0") if p]
    committed_set = set(committed)
    log_lines = operator_log_lines(a.repo, committed)
    ring = cfg["ring_rule"]

    runs, late, problems = {}, 0, []  # run folder -> record count
    for path in committed:
        parts = path.split("/")
        if "holdout" in parts[:-1] or "r6-holdout" in parts[:-1] or not is_request_record(parts[-1]):
            continue
        full = os.path.join(a.repo, path)
        if not os.path.isfile(full):
            problems.append("MISSING in checkout: " + path)
        elif datetime.datetime.fromtimestamp(os.stat(full).st_mtime, datetime.timezone.utc) < t_cut:
            run = "/".join(parts[:-1])
            runs[run] = runs.get(run, 0) + 1
        else:
            late += 1

    order = ["(a)", "(b)", "(c)", "(d)"]
    classes = {}  # (class, name) -> {run folder: citation}
    for c in order[:1]:
        classes[(c, ring["name"])] = {}
    flags = []
    for run in sorted(runs):
        lane = next((l for l in cfg["lanes"] if any(match_folder(run, p) for p in l["folders"])), None)
        if lane is None:
            if any(match_folder(run, p) for o in cfg["outside"] for p in o["folders"]):
                continue
            lane = {"lane": "unlisted " + "/".join(run.split("/")[:2]), "class": "ring"}
            flags.append("UNLISTED LANE: %s (classed by its binary)" % run)
        binary, binary_src = find_binary(run, lane, log_lines, a.repo)
        key, key_src = find_key(run, committed_set, a.repo)
        if binary is None:
            flags.append("BINARY NOT RECORDED: %s (%s)" % (run, binary_src))
        if key is None:
            flags.append("KEY NOT RECORDED: %s (%s)" % (run, key_src))
        cite = "binary %s from %s; key %s from %s" % (binary or "not recorded", binary_src, key or "not recorded", key_src)
        if lane["class"] in ("(b)", "(c)"):
            target = (lane["class"], lane["name"])
        elif binary == ring["frozen_binary_sha256"]:
            target = ("(a)", ring["name"])
            if lane["class"] == "(d)":  # research ruling 141: the recorded binary decides, the lane name is flagged
                flags.append("lane name %s, frozen binary: %s" % (lane["name"], run))
        elif lane["class"] == "(d)":
            target = ("(d)", lane["name"])
        elif binary is None:
            target = ("(d)", "lane %s (binary not recorded)" % lane["lane"])
        else:
            target = ("(d)", "lane %s (not the frozen ring)" % lane["lane"])
        classes.setdefault(target, {})[run] = "%s [%d records; %s]" % (run, runs[run], cite)
    for lane in cfg["lanes"]:  # every fixed-class lane gets its line, "none" when empty
        if lane["class"] != "ring":
            classes.setdefault((lane["class"], lane["name"]), {})

    keys = sorted(classes, key=lambda k: (order.index(k[0]), k[1]))
    lines = ["manifest roots (EL roots record, design v7.1 section 21 item 1 roots rule, research rulings 137, 139 and 140)" + (" INVALID" if problems else "")]
    for k in keys:
        lines.append("%s %s: %s" % (k[0], k[1], "; ".join(sorted(classes[k])) or "none"))
    lines.append("")
    lines.append("Basis: T_cut %s; output repository checkout %s at HEAD %s (mtime source, note N-c); request-record files ="
                 " committed wire.jsonl and wire-*.jsonl; counted %d in %d run folders, at or after T_cut %d."
                 % (a.t_cut, os.path.abspath(a.repo).replace("\\", "/"), head, sum(runs.values()), len(runs), late))
    lines.append("Class (a) rule (rulings 137, 139): binary sha256 %s (%s), read from the run's records; the key is cited"
                 " where recorded (ring keys %s)." % (ring["frozen_binary_sha256"], ring["source"], ", ".join(ring["ring_keys"])))
    lines.append("N-b: every run folder is listed; no parent folder is a root.")
    lines.append("Lanes and the lane records that name their folders:")
    for lane in cfg["lanes"]:
        lines.append("  %s (%s): %s -> %s" % (lane["lane"], lane["class"], ", ".join(lane["folders"]), lane["named_by"]))
    for o in cfg["outside"]:
        lines.append("  outside every class: %s (%s)" % (", ".join(o["folders"]), o["reason"]))
    lines.append("Run manifest field cited for each run folder:")
    for k in keys:
        for run in sorted(classes[k]):
            lines.append("  %s %s" % (k[0], classes[k][run]))
    lines += ["flag: " + f for f in flags]
    lines += ["problem: " + p for p in problems]

    os.makedirs(os.path.dirname(os.path.abspath(a.out)), exist_ok=True)
    with open(a.out, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    for k in keys:
        print("%s %s: %d run folders" % (k[0], k[1], len(classes[k])))
    print("counted %d, late %d, flags %d, problems %d -> %s" % (sum(runs.values()), late, len(flags), len(problems), a.out))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
