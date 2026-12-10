"""b56: re-hash paid-run song files against their own indexes (T6 C13 / XC-10).

Hash-only and read-only. Reads index.csv (columns path, sha256, plan_path, plan_sha256
only) and SHA256SUMS-style files ("<hex> *<path>"); never opens result files or song
content beyond hashing. Any path containing "holdout" is skipped and never walked.

Run below normal priority, at most 4 hash workers (children inherit the priority):
  cmd //c "start /belownormal /wait /b python -I -B verify_index_hashes.py C:/GIT/MidiGenesis-out [line ...]"
A line is a folder relative to the out root; every index under it is checked.
Output: one TSV row per index, then one row per fault. Exit 0 if no fault, 1 otherwise.
"""
import csv, hashlib, os, sys
from concurrent.futures import ProcessPoolExecutor

LINES = ["rp031/stage1", "rp031/stage2", "rc1-supp/songs", "rc1-supp/runner",
         "midi/M0", "midi/M1"] + [f"midi/M1c-{i}" for i in range(1, 11)] + [
         "midi/M2", "midi/M3", "midi/M4", "midi/M5a", "midi/M6a", "midi/T1-s2",
         "midi/T1-s3", "midi/T1b-L1", "midi/T2", "midi/briefs", "midi/runner"]
SUMS_NAMES = ("SHA256SUMS",)


def blocked(p):
    return "holdout" in p.lower()


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def walk(top):
    for root, dirs, files in os.walk(top):
        dirs[:] = [d for d in dirs if not blocked(d)]
        for name in files:
            if not blocked(name):
                yield os.path.join(root, name)


def read_index(path, out_root):
    """Return (rows, kind); rows are (listed_path, resolved_path, expected_hash)."""
    base = os.path.dirname(path)
    rows = []
    if os.path.basename(path) == "index.csv":
        with open(path, newline="", encoding="utf-8") as f:
            for r in csv.DictReader(f):
                for pk, hk in (("path", "sha256"), ("plan_path", "plan_sha256")):
                    p, h = (r.get(pk) or "").strip(), (r.get(hk) or "").strip().lower()
                    if p and h:
                        rows.append((p, os.path.join(base, p), h))
        return rows, "index.csv"
    with open(path, encoding="utf-8") as f:
        for line in f:
            line = line.strip()
            if not line:
                continue
            h, _, p = line.partition(" ")
            p = p.lstrip(" *")
            cand = os.path.join(base, p)
            if not os.path.exists(cand):
                cand = os.path.join(out_root, p)
            rows.append((p, cand, h.lower()))
    return rows, "SHA256SUMS"


def main():
    out_root = os.path.abspath(sys.argv[1])
    lines = sys.argv[2:] or LINES
    jobs, report = [], []
    for line in lines:
        top = os.path.join(out_root, line)
        if blocked(line) or not os.path.isdir(top):
            report.append(("index", line, "-", "absent", 0, 0, 0, 0, 0, 0))
            continue
        for idx in sorted(p for p in walk(top)
                          if os.path.basename(p) in ("index.csv",) + SUMS_NAMES):
            rows, kind = read_index(idx, out_root)
            listed = {os.path.normcase(os.path.abspath(r[1])) for r in rows}
            extra = []
            if kind == "index.csv":
                extra = sorted(p for p in walk(os.path.dirname(idx))
                               if p.lower().endswith(".mid")
                               and os.path.normcase(os.path.abspath(p)) not in listed)
            jobs.append((line, idx, kind, [r for r in rows if not blocked(r[1])], extra))
    with ProcessPoolExecutor(max_workers=4) as pool:
        for line, idx, kind, rows, extra in jobs:
            present = [r for r in rows if os.path.isfile(r[1])]
            missing = [r for r in rows if not os.path.isfile(r[1])]
            got = list(pool.map(sha256, [r[1] for r in present], chunksize=8))
            bad = [(r, g) for r, g in zip(present, got) if g != r[2]]
            mids = [r for r in rows if r[0].lower().endswith(".mid")]
            rel = os.path.relpath(idx, out_root).replace(os.sep, "/")
            report.append(("index", line, rel, kind, len(rows), len(mids), len(present),
                           len(present) - len(bad), len(missing), len(extra)))
            for r, g in bad:
                report.append(("mismatch", rel, r[0], "expected " + r[2][:12], "got " + g[:12]))
            for r in missing:
                report.append(("missing", rel, r[0], "expected " + r[2][:12]))
            for p in extra:
                report.append(("extra_mid", rel, os.path.relpath(p, os.path.dirname(idx)).replace(os.sep, "/")))
    print("\t".join(("kind", "line", "index", "type", "listed", "listed_mid", "present",
                     "match", "missing", "extra_mid")))
    faults = 0
    for row in report:
        faults += row[0] != "index"
        print("\t".join(str(x) for x in row))
    return 1 if faults else 0


if __name__ == "__main__":
    sys.exit(main())
