"""Research tool (pilot P1): export the head score of an aisong workspace to .mgproj and .mid.

Reads the workspace SQLite read-only, takes the head revision of branch `main` (or --branch), writes the score blob
as a .mgproj (header line with contentSha256 over the body, then the JSON), then calls the CLI `midi-export`.
The exported song (OUTDIR/NAME/NAME.mid) is also kept with its .mgproj in out/experiments/p1-extract/<run-utc>/songs/
(RP-185, docs/lab/keep_songs.py), so a rerun that rewrites OUTDIR/NAME.mgproj loses nothing.

usage: python -I extract.py WORK/aisong.sqlite OUTDIR NAME [--branch main] [--exe PATH]
"""
import argparse
import hashlib
import json
import os
import sqlite3
import subprocess
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
from keep_songs import Songs, command_of  # noqa: E402


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("db")
    ap.add_argument("outdir")
    ap.add_argument("name")
    ap.add_argument("--branch", default="main")
    ap.add_argument("--exe", default=os.path.join("build", "windows-msvc", "Release", "midigenesis.exe"))
    a = ap.parse_args()

    con = sqlite3.connect("file:" + os.path.abspath(a.db).replace("\\", "/") + "?mode=ro", uri=True)
    row = con.execute(
        "select r.score_hash, r.sequence from branches b join revisions r on r.id = b.head_revision where b.name = ?",
        (a.branch,),
    ).fetchone()
    if not row:
        print("no head revision for branch", a.branch, file=sys.stderr)
        return 2
    score_hash, seq = row
    blob = con.execute("select data from blobs where hash = ? and kind = 'score'", (score_hash,)).fetchone()
    if not blob:
        print("score blob missing", score_hash, file=sys.stderr)
        return 2
    body = json.dumps(json.loads(blob[0]), indent=1, sort_keys=True).encode()
    header = json.dumps(
        {"contentSha256": hashlib.sha256(body).hexdigest(), "format": "midigenesis.project", "formatVersion": 1},
        separators=(",", ":"),
    ).encode()
    os.makedirs(a.outdir, exist_ok=True)
    proj = os.path.join(a.outdir, a.name + ".mgproj")
    with open(proj, "wb") as f:
        f.write(header + b"\n" + body + b"\n")
    revs = con.execute(
        "select count(*) from revisions r join branches b on b.id = r.branch_id where b.name = ?", (a.branch,)
    ).fetchone()[0]
    print(f"{a.name}: head revision {seq} of {revs}, score {score_hash[:12]} -> {proj}")
    r = subprocess.run(
        [os.path.abspath(a.exe), "midi-export", os.path.abspath(proj), "--dir", os.path.abspath(a.outdir),
         "--name", a.name],
        capture_output=True, text=True,
    )
    print(r.stdout.strip() or r.stderr.strip())
    if r.returncode == 0:
        Songs("p1-extract").keep(os.path.join(a.outdir, a.name, a.name + ".mid"), a.branch, a.name, "na",
                                 command=command_of(r.args), sources=[proj])
    return r.returncode


if __name__ == "__main__":
    sys.exit(main())
