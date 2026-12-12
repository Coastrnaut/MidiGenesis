"""Record trace for RP-419: one row per RC1 entry that ran or was not estimable (35 rows).

Reads committed bytes only: the results repository at 2dcf0545b, this repository at the freeze-record commits, and
(with --bin-root) the 46 frozen release files, which are hashed and never run. Writes record-trace.tsv.
Any path that contains the sealed set's name is refused before it is read.

    python -I record_trace.py [--out C:/GIT/MidiGenesis-out] [--bin-root <release folder>]
"""
import argparse, hashlib, json, re, subprocess
from pathlib import Path

OUT_COMMIT, FREEZE, RECORD, MANIFEST = "2dcf0545b", "3190b5597", "3b30d4a9b", "cddd8b152"
ROUND6 = "docs/lab/engineering/rounds/round6/"
RAN = "E01 E02 E03 E04 E05 E06 E07 E08 E09 E10 E11 E17 E34 E36 E39 E41 E42 E47 E48 E49 E50 E59 E60 E64 E65".split()
NOT_ESTIMABLE = "E13 E14 E29 E31 E35 E46 E51 E56 E57 E58".split()
QUIET = "E06 E29 E41 E46 E49 E39".split()
HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]


def sha(data):
    return hashlib.sha256(data).hexdigest()


class Blobs:
    """Committed files of one repository, read through one `git cat-file --batch` process."""

    def __init__(self, repo):
        self.p = subprocess.Popen(["git", "-C", str(repo), "cat-file", "--batch"], stdin=subprocess.PIPE,
                                  stdout=subprocess.PIPE)

    def get(self, commit, path):
        if "holdout" in path.lower():
            raise SystemExit("refused path")
        self.p.stdin.write(f"{commit}:{path}\n".encode())
        self.p.stdin.flush()
        head = self.p.stdout.readline().split()
        if head[-1] == b"missing":
            return None
        data = self.p.stdout.read(int(head[2]))
        self.p.stdout.read(1)
        return data


def entry_texts(text):
    parts = re.split(r"(?m)^(?=## )", text)
    return {m[1]: p.rstrip("\n") for p in parts if (m := re.match(r"## (E\d+)\s*\n", p))}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default="C:/GIT/MidiGenesis-out")
    ap.add_argument("--bin-root", default="")
    a = ap.parse_args()
    out, repo = Blobs(a.out), Blobs(REPO)

    manifest = repo.get(MANIFEST, ROUND6 + "bin-root-release-manifest.txt")
    files = {p: h for h, _, p in re.findall(r"(?m)^([0-9a-f]{64})  (\d+)  (\S+)\s*$", manifest.decode())}
    build_raw = repo.get(RECORD, ROUND6 + "evidence-build.json")
    build, build_sha = json.loads(build_raw), sha(build_raw)
    print("bin-root manifest", sha(manifest), len(files), "files; build record", build_sha)
    if a.bin_root:
        ok = sum(sha((Path(a.bin_root) / p).read_bytes()) == h for p, h in files.items())
        print("frozen release files on disk equal to the manifest:", ok, "of", len(files))

    texts = entry_texts(repo.get(FREEZE, "docs/lab/round6/experiments-r6.md").decode())
    frozen = json.loads(repo.get(FREEZE, "scripts/experiments/frozen.json"))["entries"]
    oplog = out.get(OUT_COMMIT, "rc1/offline/operator.log").decode()
    binlog = out.get(OUT_COMMIT, "rc1/offline/operator-binary.log").decode()
    me2 = sha(out.get(OUT_COMMIT, "rc1-supp/runner/me2.sh"))
    me2_listed = me2 in out.get(OUT_COMMIT, "rc1-supp/runner/SHA256SUMS").decode()
    tables = (HERE.parent / "paper/experiments.md").read_text(encoding="utf-8")
    sheets = (HERE / "rev11-fill-sheets.md").read_text(encoding="utf-8")

    cols = ["entry", "status", "run_folder", "bin_root_manifest", "program_hash_at_run", "cli_hashes_in_run",
            "build_record", "driver_me2.sh", "outer_driver", "analysis_script", "registered_text", "command_line",
            "manifest.json_sha256", "manifest_match", "result.json_sha256", "result_match", "raw_tables", "recorded_calls",
            "songs_index", "analysis_calls_logged",
            "gap"]
    rows = []

    def yes(ok):
        return "match" if ok else "DIFFERS"

    for e in sorted(RAN + NOT_ESTIMABLE):
        n, single = e[1:], e == "E39"
        run = "E39-r3" if single else f"{e}-r2"
        base = f"rc1/offline/{run}/" + ("" if single else f"E-{n}/")
        man_raw, res_raw = out.get(OUT_COMMIT, base + "manifest.json"), out.get(OUT_COMMIT, base + "result.json")
        man, res = json.loads(man_raw), json.loads(res_raw)
        line = next(x for x in oplog.splitlines() if x.startswith(f"{e} | cmd:") and f"/{run} " in x)
        prog = [x for x in binlog.splitlines() if f"/{run} " in x]
        prog_ok = len(prog) == 1 and f"binary_sha256={files['mg_evidence.exe']} " in prog[0]
        clis = bad = 0
        for conf, c in man["configurations"].items():
            for cli, v in c["clis"].items():
                clis += 1
                want = build["configurations"][conf]["binary_sha256"][cli]
                bad += v["binary_sha256_informational"] != want
                bad += conf == "release" and files[cli + ".exe"] != want
        pre = [x for x in oplog.splitlines() if f" {e} pre: " in x]
        build_ok = bool(pre) and f"folded {build_sha}" in pre[-1] and f"HEAD {man['driving_commit']}" in pre[-1]
        if single or e in QUIET:
            outer = "qw-offline5.sh (named in the log)"
        elif f"{e} end: paid-lane last line" in oplog:
            outer = "offline-run3.sh (inferred from the log form)"
        else:
            outer = "offline-run2.sh (inferred from the log form)"
        script = f"scripts/experiments/e{n}/analysis.py"
        script_raw = repo.get(man["driving_commit"], script)
        same = script_raw is not None and script_raw == repo.get(FREEZE, script)
        reg_ok = sha(texts[e].encode()) == frozen[e] == man["entry_sha256"] == res["entry_sha256"]
        m, r = sha(man_raw), sha(res_raw)
        row5 = next(x for x in tables.splitlines() if x.startswith(f"| {e} |") and "rc1/offline/" in x)
        sheet = next(x for x in sheets.splitlines() if x.startswith(f"| {e} | {run}"))
        m_ok, r_ok = f"manifest.json sha256 {m}" in line and m in row5, r in row5 and r in sheet
        raw = {p: h for p, h in (man.get("raw_tables") or {}).items() if len(h) == 64}
        raw_ok = sum(sha(out.get(OUT_COMMIT, base + p) or b"") == h for p, h in raw.items())
        rec, calls = man.get("recorded_inputs") or {}, "none"
        if rec.get("index"):
            idx = out.get(OUT_COMMIT, base + rec["index"])
            if idx is None:
                calls = "index file not stored"
            else:
                items = [json.loads(x) for x in idx.decode().splitlines() if x.strip()]
                items = [i for i in items if "holdout" not in i["path"].lower()]
                good = sum(sha(out.get(OUT_COMMIT, base + i["path"]) or b"") == i["sha256"] for i in items)
                idx_ok = sha(idx) == rec["index_sha256"]
                calls = f"index {'match' if idx_ok else 'DIFFERS'}; {good} of {len(items)} match"
        songs, song_text = man.get("songs") or {}, "no songs"
        if songs.get("count"):
            where = songs["folder"].replace("out/experiments/", "rc1/offline/exec2-experiments/") + "/index.csv"
            idx = out.get(OUT_COMMIT, where)
            song_text = f"{songs['count']} songs; index " + ("not stored" if idx is None else
                                                          yes(sha(idx) == songs["index_sha256"]))
        tries = [json.loads(x) for x in out.get(OUT_COMMIT, base + "attempts.jsonl").decode().splitlines() if x.strip()]
        steps = [x for x in tries if x.get("program") == "mg_evidence" and "analyze" in x.get("args", [])]
        analysis = f"{len(steps)} analyze call(s), exit {sorted({x.get('exit') for x in steps})}"
        gap = ["outer driver script not in the results repository and no hash in its log"]
        if song_text.endswith("not stored"):
            gap.append("songs index and files not in the results repository")
        if song_text.endswith("DIFFERS"):
            gap.append("stored songs are a partial copy taken while the run was going")
        if any(c != "release" for c in man["configurations"]):
            gap.append("second build folder is pinned by the build record, not by the 46-file manifest")
        rows.append([e, "ran: " + res["outcome"] if e in RAN else res["outcome"], run, "match" if len(files) == 46 else "DIFFERS",
                     yes(prog_ok), f"{clis - bad} of {clis} match", yes(build_ok), yes(me2_listed), outer,
                     f"e{n}/analysis.py pinned by commit; {'same as freeze' if same else 'CHECK'}", yes(reg_ok),
                     "in operator.log" if "cmd: me2.sh" in line else "MISSING", m, yes(m_ok), r, yes(r_ok),
                     f"{raw_ok} of {len(raw)} match", calls, song_text, analysis, "; ".join(gap)])
    (HERE / "record-trace.tsv").write_text("\n".join("\t".join(x) for x in [cols] + rows) + "\n", encoding="utf-8",
                                           newline="\n")
    for x in rows:
        print(x[0], x[1], *x[4:8], x[8][:15], x[9][-14:], x[10], x[11], x[13], x[15], x[16], x[17], x[18], x[19], sep=" | ")


main()
