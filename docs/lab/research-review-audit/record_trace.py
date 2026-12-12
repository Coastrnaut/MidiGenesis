"""Record trace for RP-419: one row per RC1 entry that ran or was not estimable (35 rows), and one per RP-031 step.

Reads committed bytes only: the results repository at 7f0a854c2b and this repository at the freeze-record commits.
No MidiGenesis program is run. Writes record-trace.tsv and record-trace-rp031.tsv.
Any path that contains the sealed set's name is refused before it is read.

    python -I record_trace.py [--out C:/GIT/MidiGenesis-out]
"""
import argparse, csv, hashlib, io, json, re, subprocess
from pathlib import Path

OUT_COMMIT, FREEZE, RECORD, MANIFEST = "7f0a854c2b", "3190b5597", "3b30d4a9b", "cddd8b152"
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


def song_files(out, where, idx):
    """How many indexed songs are stored with the indexed hash."""
    rows = [r for r in csv.DictReader(io.StringIO(idx.decode())) if "holdout" not in r["file"].lower()]
    good = sum(sha(out.get(OUT_COMMIT, f"{where}/{r['file']}") or b"") == r["sha256"] for r in rows)
    return good, len(rows)


def listed(out, folder, name):
    """(files that match, files listed, sha256 of the list) for one stored hash list."""
    raw = out.get(OUT_COMMIT, f"{folder}/{name}")
    rows = [re.fullmatch(r"([0-9a-f]{64}) [ *](?:\./)?(.+)", x).groups() for x in raw.decode().splitlines()]
    rows = [x for x in rows if "holdout" not in x[1].lower()]
    return sum(sha(out.get(OUT_COMMIT, f"{folder}/{p}") or b"") == h for h, p in rows), len(rows), sha(raw)


def rp031(out, repo, files, here):
    """One row per step that leads to an RP-031 number, from the paid calls to the recount. Writes record-trace-rp031.tsv."""
    top = "rc1/round-level/"
    ws, mg, qt = files["midigenesis_ws.exe"], files["midigenesis.exe"], files["mg_qt_tests.exe"]
    rows = []
    tsv = (here / "xc07-provenance.tsv").read_text(encoding="utf-8").splitlines()
    paid = [x.split("\t") for x in tsv if x.startswith(("paid\ts1/", "paid\ts2/"))]
    for stage, driver in (("s1", "rp031-stage1-commands.md; P002 to P006 of arm C through rp031-c-loop.sh and rp031-c-loop2.sh, not stored"),
                          ("s2", "rp031-s2.sh cd2c32c4, rp031-s2b.sh 591180f5 (stored, match their list)")):
        mine, good, want, models, effort = [x for x in paid if x[1].startswith(stage)], 0, 0, set(), set()
        for x in mine:
            if not x[2].startswith("rp031/"):
                continue
            result, wire = x[16].split("|")[0].strip(), x[17].split("|")[0].strip()
            for name, digest in (("result.json", result), ("wire.jsonl", wire)):
                if re.fullmatch("[0-9a-f]{64}", digest):
                    want += 1
                    good += sha(out.get(OUT_COMMIT, f"{x[2]}/{name}") or b"") == digest
            log = out.get(OUT_COMMIT, x[2] + "/wire.jsonl")
            for e in map(json.loads, (log or b"").decode().splitlines()):
                models |= {e[k] for k in ("model", "response_model") if e.get(k)}
            effort.add(x[8])
        rows.append([f"paid calls, {'stage 1' if stage == 's1' else 'stage 2'}", str(len(mine)), f"mg_qt_tests.exe {qt[:8]}",
                     "fixed path in rv.sh; folder re-hashed before and after the window; no hash per call", driver,
                     f"models {sorted(models)}; effort {sorted(effort - {'-'})}; --timeout 600 in the script or command file, not in a call log",
                     f"{good} of {want} result and request-log files match xc07-provenance.tsv"])
    ok, n, _ = listed(out, "rp031/stage2/drivers", "SHA256SUMS")
    print("stage 2 drivers:", ok, "of", n)
    script = sha(out.get(OUT_COMMIT, top + "xc13/xc13.py"))
    steps = [("arm D ranking", "rank-d-20261212T143451", [""]), ("arm R songs", "arm-r-20261212T143525", [""])]
    groups = ["A", "C", "C2", "D", "varA"]
    steps += [("plans validated and compiled at seeds 1-5", "realise-20261212T143557", groups),
              ("scores, E63 rule (primary)", "score-e63-20261212T144025", groups + ["R"]),
              ("scores, E57 rule", "score-e57-20261212T145853", groups + ["R"]),
              ("scores of arm C's final songs", "score-route-e63-20261212T150259", ["C-route"]),
              ("key confidence", "key-confidence-20261212T145855", groups + ["R"]),
              ("key confidence, arm C's final songs", "key-confidence-20261212T150307", ["C-route"])]
    for name, folder, parts in steps:
        calls, good, n, programs, exits, flags = 0, 0, 0, set(), {}, set()
        for part in parts:
            where = f"{top}xc13/{folder}" + (f"/{part}" if part else "")
            g, t, _ = listed(out, where, "MANIFEST.sha256")
            good, n = good + g, n + t
            for c in map(json.loads, out.get(OUT_COMMIT, where + "/calls.jsonl").decode().splitlines()):
                calls += 1
                exe = c["argv"][0].replace("\\", "/").rsplit("/", 1)[1]
                programs.add((exe, c["binary_sha256"], c["binary_sha256"] == files.get(exe)))
                exits[c["exit"]] = exits.get(c["exit"], 0) + 1
                args = " ".join(c["argv"][1:])
                flags |= set(re.findall(r"--(?:mode \w+|ranker \w+|arm \w+|seed \d+)", args))
        program = "; ".join(f"{e} {h[:8]}" for e, h, _ in sorted(programs))
        hashed = "hash in every call line; " + ("all equal the bin-root manifest" if all(p[2] for p in programs) else "DIFFERS")
        key = "key_confidence.py" if name.startswith("key") else "xc13.py"
        digest = sha(out.get(OUT_COMMIT, top + "xc13/" + key))
        rows.append([name, str(calls), program, hashed, f"{key} {digest[:8]}, stored; argument list of every call in calls.jsonl",
                     f"{', '.join(sorted(flags))}; exits {exits}", f"{good} of {n} files match their step lists"])
    ok, n, digest = listed(out, top + "xc13-tables-20261212T151907", "TABLES-FILES.sha256")
    log = [json.loads(x) for x in out.get(OUT_COMMIT, top + "xc13-tables-20261212T151907/stats/run-log.jsonl").decode().splitlines()]
    stats_ok = all(x["program_sha256"] == ws and x["rc"] == 0 for x in log)
    inputs = 0
    stats_dir = top + "xc13-tables-20261212T151907/"
    for x in log:
        for p, h in x["input_sha256"].items():
            inputs += h in (sha(out.get(OUT_COMMIT, stats_dir + p) or b""), sha(out.get(OUT_COMMIT, stats_dir + "stats/" + p) or b""))
    known = {sha(out.get(OUT_COMMIT, stats_dir + "stats/" + p)) for p in
             ["describe.json", "holm.json"] + [f"paired-C-{a}.json" for a in ("A-itt", "A-pp", "B-itt", "D-itt", "D-pp")]}
    outputs = sum(x["output_sha256"] in known for x in log)
    n_in = sum(len(x["input_sha256"]) for x in log)
    blob = sha(repo.get("f3971dde4", "docs/lab/research-review-audit/xc13_adherence.py"))
    rows.append(["tables and difference files", "1", "none (Python standard library)", "n/a",
                 f"xc13_adherence.py {blob[:8]} at f3971dde4, committed before the scores were opened", "rulings 182, 186, 188, 195, 198",
                 f"{ok} of {n} files match TABLES-FILES.sha256 ({digest[:8]})"])
    rows.append(["registered tests, shifts, intervals, Holm", str(len(log)), f"midigenesis_ws.exe {ws[:8]}",
                 "hash in every log line; " + ("all equal the bin-root manifest, all exit 0" if stats_ok else "DIFFERS"),
                 "full argument list in stats/run-log.jsonl", "wilcoxon, alternative greater, alpha 0.05, power 0.8; Holm m = 3",
                 f"inputs {inputs} of {n_in}, outputs {outputs} of {len(log)} match the log"])
    ok, n, _ = listed(out, top + "xc13-recount", "SHA256SUMS")
    rows.append(["second count", "1", "none (Python standard library)", "n/a", "recount.py, stored", "same 180 cells",
                 f"{ok} of {n} files match; output says: " + out.get(OUT_COMMIT, top + "xc13-recount/output.txt").decode().splitlines()[0]])
    ok, n, digest = listed(out, top + "xc13", "XC13-FILES.sha256")
    print("XC-13 list:", ok, "of", n, digest)
    cols = ["step", "calls", "program", "program_hash_at_run", "command_source", "settings", "files"]
    (here / "record-trace-rp031.tsv").write_text("\n".join("\t".join(x) for x in [cols] + rows) + "\n", encoding="utf-8",
                                                 newline="\n")
    for x in rows:
        print(" | ".join(x))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default="C:/GIT/MidiGenesis-out")
    a = ap.parse_args()
    out, repo = Blobs(a.out), Blobs(REPO)

    manifest = repo.get(MANIFEST, ROUND6 + "bin-root-release-manifest.txt")
    files = {p: h for h, _, p in re.findall(r"(?m)^([0-9a-f]{64})  (\d+)  (\S+)\s*$", manifest.decode())}
    build_raw = repo.get(RECORD, ROUND6 + "evidence-build.json")
    build, build_sha = json.loads(build_raw), sha(build_raw)
    print("bin-root manifest", sha(manifest), len(files), "files; build record", build_sha)
    build_dir = "rc1/frozen-build-3190b5597/"
    ok = sum(sha(out.get(OUT_COMMIT, build_dir + "release/" + p) or b"") == h for p, h in files.items())
    same = out.get(OUT_COMMIT, build_dir + "evidence-build.json") == build_raw
    print("release files in the results repository equal to the manifest:", ok, "of", len(files), "; build record stored:", same)
    rp031(out, repo, files, HERE)
    drivers = dict(reversed(x.split(" *")) for x in out.get(OUT_COMMIT, "rc1/offline/drivers/SHA256SUMS").decode().splitlines())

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
            outer = "qw-offline5.sh"
        elif f"{e} end: paid-lane last line" in oplog:
            outer = "offline-run3.sh"
        else:
            outer = "offline-run2.sh"
        driver_ok = sha(out.get(OUT_COMMIT, "rc1/offline/drivers/" + outer)) == drivers[outer]
        outer += f" {drivers[outer][:8]} stored, {yes(driver_ok)}; " + (
            "named in the log" if outer.startswith("qw") else "inferred from the log form")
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
            song_text = f"{songs['count']} songs; index not stored"
            for top in ("rc1/exec2-folders/", "rc1/offline/exec2-experiments/"):
                where = songs["folder"].replace("out/experiments/", top)
                idx = out.get(OUT_COMMIT, where + "/index.csv")
                if idx is not None:
                    good, n_files = song_files(out, where, idx)
                    song_text = (f"{songs['count']} songs; index {yes(sha(idx) == songs['index_sha256'])}; "
                                 f"{good} of {n_files} files match")
                    break
            else:
                where = f"rc1/offline/{run}/songs"  # index written on 2026-12-12 from the run's own song files
                idx = out.get(OUT_COMMIT, where + "/index.csv")
                if idx is not None:
                    song_text = f"{songs['count']} songs; later index, {yes(sha(idx) == songs['index_sha256'])}"
        tries = [json.loads(x) for x in out.get(OUT_COMMIT, base + "attempts.jsonl").decode().splitlines() if x.strip()]
        steps = [x for x in tries if x.get("program") == "mg_evidence" and "analyze" in x.get("args", [])]
        analysis = f"{len(steps)} analyze call(s), exit {sorted({x.get('exit') for x in steps})}"
        gap = [] if outer.endswith("named in the log") else ["the log does not name its outer driver script"]
        if "not stored" in song_text or "DIFFERS" in song_text:
            gap.append("song index: " + song_text)
        if any(c != "release" for c in man["configurations"]):
            gap.append("second build folder is pinned by the build record, not by the 46-file manifest")
        rows.append([e, "ran: " + res["outcome"] if e in RAN else res["outcome"], run, "match" if len(files) == 46 else "DIFFERS",
                     yes(prog_ok), f"{clis - bad} of {clis} match", yes(build_ok), yes(me2_listed), outer,
                     f"e{n}/analysis.py pinned by commit; {'same as freeze' if same else 'CHECK'}", yes(reg_ok),
                     "in operator.log" if "cmd: me2.sh" in line else "MISSING", m, yes(m_ok), r, yes(r_ok),
                     f"{raw_ok} of {len(raw)} match", calls, song_text, analysis, "; ".join(gap) or "none"])
    (HERE / "record-trace.tsv").write_text("\n".join("\t".join(x) for x in [cols] + rows) + "\n", encoding="utf-8",
                                           newline="\n")
    for x in rows:
        print(x[0], x[1], *x[4:8], x[8][:15], x[9][-14:], x[10], x[11], x[13], x[15], x[16], x[17], x[18], x[19], sep=" | ")


main()
