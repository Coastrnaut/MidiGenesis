"""RP-489: are the 22 works (26 counted links) that REV-01 found outside MG-doc now in it?
Usage: python -I backup_check.py <docs/lab folder> <MG-doc folder>. Reads only; hashes the archive copy of each file it finds."""
import csv, hashlib, sys
from pathlib import Path

lab, archive = Path(sys.argv[1]), Path(sys.argv[2])
sys.stdout.reconfigure(encoding="utf-8")
with open(lab / "research-review-audit/rev01-link-ledger.csv", encoding="utf-8") as f:
    links = list(csv.DictReader(f))
with open(archive / "index.csv", encoding="utf-8") as f:
    index = {}
    for row in csv.DictReader(f):
        index.setdefault(row["sha256"].lower(), []).append(row["file"])
outside = [r for r in links if "archive bytes" not in r["match"] and "local" in (r["file"] + r["location"]).lower()
           or "cached bytes" in r["match"] or "working-folder" in r["match"]]
works = {}
for r in outside:
    sha = r["recorded_sha256"].lower() or r["match"].split("sha256 ")[-1].strip(" ;.").lower()
    works.setdefault((r["work_key"], sha), 0)
    works[(r["work_key"], sha)] += 1
print(len(outside), "links outside the archive on 2026-12-07,", len(works), "works")
present = 0
for (work, sha), count in sorted(works.items()):
    names = [n for s, ns in index.items() if sha and s.startswith(sha) for n in ns]
    names = [n for n in names if "holdout" not in n.lower() and "steer" not in n.lower()]
    good = False
    for n in names:
        path = next((p for p in (archive / n, archive / "pdf" / n) if p.is_file()), None)
        good = good or (path is not None and hashlib.sha256(path.read_bytes()).hexdigest().startswith(sha))
    present += good
    print("ok     " if good else "MISSING", count, work, sha[:12], ";".join(names[:2]))
print(present, "of", len(works), "works: bytes in the archive hash to the recorded value")
