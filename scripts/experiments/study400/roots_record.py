"""400 USD study, design v7.1 section 21 item 1 roots rule (b194-C1, research rulings 137-141; red team of the H1
step B1, B2, B5): the EL roots record. Writer: EL.

It turns the RC1 lane list (rc1_lanes.json) into the roots record. EL commits the record in a path with eol=lf; the
H1 lock-block field "manifest roots" holds the sha256 of that committed file's git blob (B1), which this script prints.
It reads paths, first-add commit times, and from each run's records only two fields: the binary sha256 and the
active key. It never reads request content. Everything comes from one pinned commit of the output repository (B5),
never from a working tree. The file list, the first-add times and the record's hash come from mg_evidence (`lane-files`,
which leaves holdout folders out by name before the listing descends, and `sha256`); MG_EVIDENCE names that program or
its folder.

Rules, in order:
  1. Request-record files are the files of the pinned commit (`mg_evidence lane-files`) named "wire.jsonl" or
     "wire-<anything>.jsonl", the same names as manifest.py. Holdout folders are skipped by name. Only files whose file
     time (committer time of the first commit that added the path, as in manifest.py) is before T_cut count.
  2. A record's run folder is the folder that holds it. Its lane is the first lane in rc1_lanes.json with a folder
     pattern that matches ("midi/M*": * matches inside one folder name). Only the "outside" entries (made before the
     freeze) are left out; a run in no lane is classed as an unlisted lane (rule 4) and flagged. An outside entry
     with "only_if_records_before" (research ruling 144 item 3) leaves a run out only when every line of its request
     records carries a "utc" time before that instant; otherwise the run joins the entry's "else_lane" and is flagged.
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
  6. Only a request-record path with no first-add commit makes the record INVALID (exit 1). Flags do not.

Usage: MG_EVIDENCE=<mg_evidence> python -I roots_record.py --repo DIR --rev SHA --lanes rc1_lanes.json --t-cut 2026-12-11T03:00:00-05:00 --out FILE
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


def fail(text):
    """Usage error or blob mismatch: print the reason, exit 2."""
    print(text)
    sys.exit(2)


def match_folder(folder, pattern):
    """True when `folder` is the pattern's folder or lies below it."""
    want = pattern.strip("/").split("/")
    have = folder.split("/")
    return len(have) >= len(want) and all(fnmatch.fnmatchcase(h, w) for h, w in zip(have, want))


def git(repo, *args):
    return subprocess.run(["git", "-C", repo] + list(args), capture_output=True, check=True).stdout


class Source:
    """Reads files of one pinned commit through one `git cat-file --batch` process."""

    def __init__(self, repo, rev):
        self.rev = rev
        self.p = subprocess.Popen(["git", "-C", repo, "cat-file", "--batch"], stdin=subprocess.PIPE, stdout=subprocess.PIPE)

    def text(self, path):
        self.p.stdin.write(("%s:%s\n" % (self.rev, path)).encode("utf-8"))
        self.p.stdin.flush()
        header = self.p.stdout.readline().split()
        if header[-1] == b"missing":
            return ""
        data = self.p.stdout.read(int(header[2]))
        self.p.stdout.read(1)
        return data.decode("utf-8", errors="replace")


def evidence(*args):
    """stdout of `mg_evidence <args>`; MG_EVIDENCE names the program or its folder."""
    tool = os.environ.get("MG_EVIDENCE", "")
    if os.path.isdir(tool):
        tool = os.path.join(tool, "mg_evidence.exe" if os.name == "nt" else "mg_evidence")
    if not os.path.isfile(tool):
        fail("set MG_EVIDENCE to the mg_evidence program or its folder")
    return subprocess.run([tool] + list(args), capture_output=True, check=True).stdout.decode("utf-8")


def lane_files(repo, rev, *options):
    """[{path, ...}] of the pinned commit, holdout folders left out (mg_evidence lane-files --root .)."""
    return json.loads(evidence("lane-files", "--repo", repo, "--rev", rev, "--root", ".", "--json", *options))["result"]["files"]


def operator_log_lines(src, paths):
    """(out folder, binary sha256, cited file) for every operator-binary.log line that has both fields."""
    lines = []
    for path in paths:
        if path.split("/")[-1] != "operator-binary.log":
            continue
        for line in src.text(path).splitlines():
            sha = re.search(r"binary_sha256=([0-9a-f]{64})", line)
            out = re.search(r"--out (\S+)", line)
            if sha and out:
                folder = OUT_PREFIX.sub("", out.group(1).replace("\\", "/")).strip("/")
                lines.append((folder, sha.group(1), path))
    return lines


def find_binary(run, lane, log_lines, src):
    record = lane.get("binary_record")
    if record:
        for line in src.text(record["file"]).splitlines():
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


def find_key(run, committed, src):
    candidates = key_candidates(run)
    for path in candidates:
        if path in committed:
            key = re.search(r"active\W{0,4}(key-\d+)", src.text(path))
            if key:
                return key.group(1), path + " (key ring active)"
    return None, "searched " + ", ".join(candidates)


def records_predate(src, files, instant):
    """(True, newest time) when every line of the files carries a "utc" time before instant, else (False, reason)."""
    newest = None
    for path in files:
        for raw in src.text(path).splitlines():
            if not raw.strip():
                continue
            try:
                stamp = datetime.datetime.fromisoformat(json.loads(raw)["utc"].replace("Z", "+00:00"))
                if stamp.tzinfo is None:
                    raise ValueError("no UTC offset")
            except (ValueError, KeyError, TypeError, AttributeError):
                return False, "a line of %s has no readable utc time" % path
            if stamp >= instant:
                return False, "%s has a line at %s" % (path, stamp.isoformat())
            newest = stamp if newest is None or stamp > newest else newest
    return True, newest.isoformat() if newest else "no lines"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--repo", required=True, help="the output repository")
    ap.add_argument("--rev", required=True, help="the pinned output-repository commit")
    ap.add_argument("--lanes", required=True)
    ap.add_argument("--t-cut", required=True, help="ISO time with a UTC offset")
    ap.add_argument("--out", required=True)
    a = ap.parse_args()

    t_cut = datetime.datetime.fromisoformat(a.t_cut)
    if t_cut.tzinfo is None:
        fail("--t-cut needs a UTC offset, for example -05:00")
    with open(a.lanes, encoding="utf-8") as f:
        cfg = json.load(f)
    rev = git(a.repo, "rev-parse", "--verify", a.rev + "^{commit}").decode().strip()
    committed = [f["path"] for f in lane_files(a.repo, rev)]
    committed_set = set(committed)
    src = Source(a.repo, rev)
    records = lane_files(a.repo, rev, "--name", "wire.jsonl", "--name", "wire-*.jsonl", "--first-add")
    log_lines = operator_log_lines(src, committed)
    ring = cfg["ring_rule"]

    runs, run_files, late, problems, late_files = {}, {}, 0, [], []  # run folder -> record count, record paths
    for record in records:
        path, added = record["path"], record["first_add"]
        if added is None:
            problems.append("no first-add commit found: " + path)
        elif datetime.datetime.fromtimestamp(added, datetime.timezone.utc) < t_cut:
            run = path.rpartition("/")[0]
            runs[run] = runs.get(run, 0) + 1
            run_files.setdefault(run, []).append(path)
        else:
            late += 1
            late_files.append("%s (first added %s)" % (path, datetime.datetime.fromtimestamp(added, datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")))

    order = ["(a)", "(b)", "(c)", "(d)"]
    classes = {}  # (class, name) -> {run folder: citation}
    for c in order[:1]:
        classes[(c, ring["name"])] = {}
    flags, outside_notes = ["COMMITTED AFTER T_cut, listed and not counted: " + f for f in late_files], []
    for run in sorted(runs):
        lane = next((l for l in cfg["lanes"] if any(match_folder(run, p) for p in l["folders"])), None)
        if lane is None:
            entry = next((o for o in cfg["outside"] if any(match_folder(run, p) for p in o["folders"])), None)
            if entry is not None and "only_if_records_before" not in entry:
                continue
            if entry is not None:
                before = datetime.datetime.fromisoformat(entry["only_if_records_before"])
                predates, detail = records_predate(src, run_files[run], before)
                if predates:
                    outside_notes.append("  outside: %s (every record line before %s; newest %s)" % (run, entry["only_if_records_before"], detail))
                    continue
                lane = entry["else_lane"]
                flags.append("OUTSIDE ENTRY NOT SHOWN BEFORE THE FREEZE: %s (%s) -> %s" % (run, detail, lane["name"]))
        if lane is None:
            lane = {"lane": "unlisted " + "/".join(run.split("/")[:2]), "class": "ring"}
            flags.append("UNLISTED LANE: %s (classed by its binary)" % run)
        binary, binary_src = find_binary(run, lane, log_lines, src)
        key, key_src = find_key(run, committed_set, src)
        if binary is None:
            flags.append("BINARY NOT RECORDED: %s (%s)" % (run, binary_src))
        if key is None:
            flags.append("KEY NOT RECORDED: %s (%s)" % (run, key_src))
        if binary == ring["frozen_binary_sha256"]:  # research ruling 146: each run's build commit
            build = ring["frozen_build_commit"]
        elif binary and lane.get("binary_record", {}).get("build_commit"):
            build = lane["binary_record"]["build_commit"]
        else:
            build = "not recorded"
        cite = "binary %s from %s; key %s from %s; build %s" % (binary or "not recorded", binary_src, key or "not recorded",
                                                               key_src, build)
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
    for lane in cfg["lanes"] + [o["else_lane"] for o in cfg["outside"] if "else_lane" in o]:  # fixed-class lanes: "none" when empty
        if lane["class"] != "ring":
            classes.setdefault((lane["class"], lane["name"]), {})

    keys = sorted(classes, key=lambda k: (order.index(k[0]), k[1]))
    lines = ["Writer: EL. manifest roots (EL roots record, design v7.1 section 21 item 1 roots rule, research rulings 137, 139 and 140)" + (" INVALID" if problems else "")]
    for k in keys:
        lines.append("%s %s: %s" % (k[0], k[1], "; ".join(sorted(classes[k])) or "none"))
    lines.append("")
    lines.append("Basis: T_cut %s; output repository %s at pinned commit %s; file time = committer time of the first"
                 " commit that added the path; request-record files = wire.jsonl and wire-*.jsonl; counted %d in %d run"
                 " folders, at or after T_cut %d." % (a.t_cut, os.path.abspath(a.repo).replace("\\", "/"), rev,
                                                     sum(runs.values()), len(runs), late))
    lines.append("Class (a) rule (rulings 137, 139): binary sha256 %s (%s), read from the run's records; the key is cited"
                 " where recorded (ring keys %s)." % (ring["frozen_binary_sha256"], ring["source"], ", ".join(ring["ring_keys"])))
    lines.append("N-b: every run folder is listed; no parent folder is a root.")
    lines.append("Lanes and the lane records that name their folders:")
    for lane in cfg["lanes"]:
        lines.append("  %s (%s): %s -> %s" % (lane["lane"], lane["class"], ", ".join(lane["folders"]), lane["named_by"]))
    for o in cfg["outside"]:
        lines.append("  outside every class: %s (%s)" % (", ".join(o["folders"]), o["reason"]))
    lines += outside_notes
    lines.append("Run manifest field cited for each run folder:")
    for k in keys:
        for run in sorted(classes[k]):
            lines.append("  %s %s" % (k[0], classes[k][run]))
    lines += ["flag: " + f for f in flags]
    lines += ["problem: " + p for p in problems]

    os.makedirs(os.path.dirname(os.path.abspath(a.out)), exist_ok=True)
    data = ("\n".join(lines) + "\n").encode("utf-8")
    with open(a.out, "wb") as f:
        f.write(data)
    for k in keys:
        print("%s %s: %d run folders" % (k[0], k[1], len(classes[k])))
    print("counted %d, late %d, flags %d, problems %d -> %s" % (sum(runs.values()), late, len(flags), len(problems), a.out))
    print("record sha256 (equals its git blob once committed under eol=lf): " + evidence("sha256", a.out).strip())
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
