"""Planted-fixture test of roots_record.py, manifest.py and extract_profile.py (design v7.1 section 21 item 1,
research rulings 137-145 and the runbook-v2 check items, red team of the H1 step B1, B2, B3, B5). It builds a small git repository shaped like MidiGenesis-out under --root, runs the three
scripts on it and compares the results with the planted answer. Nothing is sent and the real output repository is
never read. Every expected hash comes from `mg_evidence sha256 --stdin`, the program the scripts use (MG_EVIDENCE names
it or its folder; the scripts inherit it).

Usage: MG_EVIDENCE=<mg_evidence> python -I fixture_test.py --root C:/GIT/MidiGenesis-tmp/study400/fixture
Exit: 0 every check passed; 1 a check failed (printed).
"""
import argparse
import json
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
FROZEN = "379ee27670b00a1c5a4f3a5a7b975aa7100b87c2ead18271a77935de61eeb741"
OTHER = "44d35cd11ead4e056012c36d917cb5b61024876f9459899afb34dc9b90653ffb"
OUT = "C:/GIT/MidiGenesis-out/"
MODEL = "claude-opus-5-5"
OLD, LATE = 1796922000, 1797008400  # 2026-12-10 12:00 EST and 2026-12-11 12:00 EST
T_CUT = "2026-12-11T00:00:00-05:00"
UTC = "2026-12-10T17:00:00Z"  # wire rows' own time, before T_cut and after the freeze
failures = []
# ruling 143 exclusions: these requests count in n, effort and output_tokens, never in latency_ms
LATENCY_EXCLUSIONS = "".join(json.dumps(dict(x, utc=UTC)) + "\n" for x in (
    {"event": "dispatch", "id": 2, "model": MODEL},
    {"event": "result", "id": 2, "ok": False, "output_tokens": 0, "wall_ms": 1, "failure_kind": "consent_required", "failed_before_sending": True},
    {"event": "dispatch", "id": 3, "model": MODEL},
    {"event": "result", "id": 3, "ok": False, "output_tokens": 0, "wall_ms": 999999, "failure_kind": "timeout", "failed_before_sending": False},
    {"event": "dispatch", "id": 4, "model": MODEL},
    {"event": "result", "id": 4, "ok": False, "output_tokens": 0, "wall_ms": 888888, "failure_kind": "cancelled", "failed_before_sending": False},
    {"event": "song_total", "wall_ms": 777777},
    {"event": "window", "id": 1, "wall_ms": 666666},
))


def digest(data):
    """sha256 hex of the bytes, from `mg_evidence sha256 --stdin` (MG_EVIDENCE)."""
    tool = os.environ.get("MG_EVIDENCE", "")
    if os.path.isdir(tool):
        tool = os.path.join(tool, "mg_evidence.exe" if os.name == "nt" else "mg_evidence")
    return subprocess.run([tool, "sha256", "--stdin"], input=data, capture_output=True, check=True).stdout.decode("utf-8").strip()


def check(name, ok):
    print(("PASS " if ok else "FAIL ") + name)
    if not ok:
        failures.append(name)


def write(root, path, text):
    full = os.path.join(root, path)
    os.makedirs(os.path.dirname(full), exist_ok=True)
    with open(full, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)


def wire(i, out_tokens, wall_ms, effort=None, model=MODEL, result=True, utc=UTC, kind=None):
    dispatch = {"utc": utc, "event": "dispatch", "id": i, "model": model, "provider": "claude", "max_tokens": 3000}
    if effort:
        dispatch["effort"] = effort
    lines = [json.dumps(dispatch)]
    if result:
        row = {"utc": utc, "event": "result", "id": i, "output_tokens": out_tokens, "wall_ms": wall_ms, "ok": kind is None}
        if kind:
            row.update(failure_kind=kind, failed_before_sending=False)
        lines.append(json.dumps(row))
    return "\n".join(lines) + "\n"


def build(root, negative):
    """Writes the planted output repository: one commit dated before T_cut, one after it (the late file), then the
    pinned revision, then one more commit after the pin. Returns the pinned commit."""
    files = {
        # class (a): frozen binary on a ring key, read from each run's own run manifest
        "midi/M0/s1/wire.jsonl": wire(1, 1000, 20000, "medium"),
        "midi/M0/before-s1.json": '{"key_ring": {"active": "key-3"}}\n',
        "rc1-supp/RR/RR-2/wire.jsonl": wire(1, 2000, 30000),
        "rc1-supp/RR/RR-2-spend-before.json": '{"key_ring":{"active":"key-5"}}\n',
        "rc1-supp/RR/RR-2-a2/wire.jsonl": wire(1, 3000, 40000, "medium") + wire(2, 0, 0, result=False),
        "rc1-supp/RR/RR-2-a2-spend-before.json": '{"key_ring":{"active":"key-5"}}\n',
        "rp031/stage2/c-P001/wire.jsonl": wire(1, 500, 10000, "high"),
        "rp031/stage2/c-P001-spend-before.txt": "key ring: 5 live key(s), active 'key-1', spent 1 USD\n",
        "rp031/binroot-rehash-20261209T2218.txt": FROZEN + "  mg_qt_tests.exe\n",
        # same ring lane, decided away from (a) by binary or key: (d)
        "midi/M0/s2/wire.jsonl": wire(1, 700, 15000),
        "midi/M0/before-s2.json": '{"key_ring": {"active": "key-4"}}\n',
        "midi/M0/s3/wire.jsonl": wire(1, 800, 16000),
        "midi/M0/before-s3.json": '{"key_ring": {"active": "key-3"}}\n',
        "midi/T2/house-1_s1/wire.jsonl": wire(1, 900, 17000),
        "reserve-build/8555d5e46/bin-manifest.sha256": OTHER + "  release/mg_qt_tests.exe\n",
        "midi/operator-binary.log": "".join(
            "2026-12-09 23:00:00 EST binary_sha256=%s expected=%s cmd=aisong args=--out %smidi/M0/%s\n" % (sha, sha, OUT, run)
            for sha, run in ((FROZEN, "s1"), (FROZEN, "s2"), (OTHER, "s3")) + (((FROZEN, "s4"),) if negative else ())),
        "rc1-supp/operator-binary.log": "".join(
            "2026-12-10 10:00:00 EST binary_sha256=%s expected=%s manifest=cddd8b152 args=bench --out %src1-supp/RR/%s\n"
            % (FROZEN, FROZEN, OUT, run) for run in ("RR-2", "RR-2-a2")),
        # (b) and (c) stay theirs under the shared midi/ parent
        "midi/O/p01_lofi-1_s1_O/wire.jsonl": wire(1, 1100, 21000, "medium"),
        "midi/O/before-1.json": '{"key_ring": {"active": "key-5"}}\n',
                "reserve-build/v2-tools-off-65bcd68d7/bin-manifest.sha256": "128b46a9" + "0" * 56 + " *mg_qt_tests.exe\n",
        "midi-production/P1/r001_p1-0001_s1/wire-claude.jsonl": wire(1, 1200, 22000, "medium"),
        "midi-production/P1/state/before-1.json": '{"key_ring": {"active": "key-4"}}\n',
        "reserve-build/v2p-streams-0a05f7f21/bin-manifest.sha256": FROZEN + " *./mg_qt_tests.exe\n",  # P1 on the frozen binary
        # class (d) lanes, ruling 137 item 3 included
        "midi/O-ext/p01_p2-001_s1_O/wire.jsonl": wire(1, 1300, 23000),
        "midi/O-ext/before-1.json": '{"key_ring": {"active": "key-5"}}\n',
        "midi-production/P5/r01/wire.jsonl": wire(1, 1400, 24000),
        "reserve-build/v2-evidence/ref-8555/s1/out/wire.jsonl": wire(1, 1500, 25000),
        "reserve-build/8555d5e46/defaults-identity/absent/out/wire.jsonl": wire(1, 1600, 26000, model="local-qwen"),
        "rc1/offline/E44-r2-analysis/x/wire.jsonl": wire(1, 1700, 27000) + LATENCY_EXCLUSIONS,
        # ruling 141: a named (d) lane whose run records the frozen binary is (a), flagged
        "reserve-build/v2-evidence/ref-8555/s2/out/wire.jsonl": wire(1, 600, 12000),
        "reserve-build/v2-evidence/operator-binary.log":
            "2026-12-10 11:00:00 EST binary_sha256=%s expected=%s args=--out %sreserve-build/v2-evidence/ref-8555/s2/out\n"
            % (FROZEN, FROZEN, OUT),
        # outside, skipped or not a request record
        "x38/MG-286/run/wire.jsonl": wire(1, 9999, 99999),
        # ruling 144 item 3: records before the freeze -> outside
        "evidence/MG-286/regen-20261208T183354Z/seed-7/wire.jsonl": wire(1, 9999, 99999, utc="2026-12-08T18:33:54Z"),
        "holdout/sealed/wire.jsonl": wire(1, 9999, 99999),
        "midi/O/p01_lofi-1_s1_O/checkpoint.jsonl": "not a request record\n",
    }
    if negative:
        files["midi/M0/s4/wire.jsonl"] = wire(1, 1, 1)  # frozen binary, no key snapshot
        files["evidence/MG-1000/20261211T003829Z/wire.jsonl"] = wire(1, 1, 1)  # after the freeze, in no lane
        files["midi/M1/y/wire.jsonl"] = wire(1, 1, 1)  # ring lane, no binary in any record
        files["evidence/MG-375/regen-20261210T170000Z/wire.jsonl"] = wire(1, 1, 1)  # ruling 144 item 3: after the freeze -> (d)
        files["evidence/MG-642/regen-20261208T120000Z/wire.jsonl"] = wire(1, 1, 1, utc="2026-12-08T12:00:00")  # no offset
    for path, text in files.items():
        write(root, path, text)
    write(root, ".gitattributes", "* -text\n")
    commit(root, OLD, "planted")
    write(root, "midi/O/p02_pop-1_s1_O/wire.jsonl", wire(1, 1, 1))  # first added after T_cut
    write(root, "midi/O/p01_lofi-1_s1_O/wire-late.jsonl", wire(1, 1, 1))  # under a root, first added after T_cut
    commit(root, LATE, "late")
    pinned = git_out(root, "rev-parse", "HEAD").strip()
    write(root, "midi/O/p01_lofi-1_s1_O/wire-extra.jsonl", wire(1, 5, 5))  # committed after the pin (old date)
    commit(root, OLD, "after the pin")
    write(root, "midi/O/p03_uncommitted/wire.jsonl", wire(1, 1, 1))
    return pinned


def git_out(repo, *args):
    return subprocess.run(["git", "-C", repo] + list(args), capture_output=True, check=True, text=True).stdout


def commit(repo, when, message, autocrlf="false"):
    env = dict(os.environ, GIT_AUTHOR_DATE="@%d +0000" % when, GIT_COMMITTER_DATE="@%d +0000" % when)
    base = ["git", "-C", repo, "-c", "user.name=fixture", "-c", "user.email=fixture@example.invalid", "-c", "core.autocrlf=" + autocrlf]
    if not os.path.isdir(os.path.join(repo, ".git")):
        subprocess.run(["git", "-C", repo, "init", "-q"], check=True)
    subprocess.run(base + ["add", "-A"], check=True, env=env)
    subprocess.run(base + ["commit", "-q", "--allow-empty", "-m", message], check=True, env=env)


def fresh(path):
    if os.path.isdir(path):
        shutil.rmtree(path, onexc=lambda func, p, _: (os.chmod(p, 0o666), func(p)))
    os.makedirs(path)


def run(script, *args):
    p = subprocess.run([sys.executable, "-I", os.path.join(HERE, script)] + list(args), capture_output=True, text=True)
    return p.returncode, p.stdout + p.stderr


def commit_record(records, src, name):
    """Commits a roots record into the records repository (autocrlf=true, eol=lf rule) and returns REV:PATH."""
    if not os.path.isdir(os.path.join(records, ".git")):
        write(records, ".gitattributes", "* text eol=lf\n")
    shutil.copyfile(src, os.path.join(records, name))
    commit(records, OLD, "roots record " + name, autocrlf="true")
    return git_out(records, "rev-parse", "HEAD").strip() + ":" + name


def extract(records, repo, manifest_file, model, out, t_cut=T_CUT):
    """Commits the manifest into the records repository and runs the extraction on its git blob (check item 2)."""
    ref = commit_record(records, manifest_file, os.path.basename(manifest_file))
    return run("extract_profile.py", "--repo", repo, "--manifest-repo", records, "--manifest", ref, "--t-cut", t_cut,
               "--model", model, "--out", out)


def extraction_cases(root, results, records):
    """Ruling 144 item 2 (time cut) and ruling 145 (p99-only label) on a small repository with a hand-written manifest."""
    repo = root + "/repo-extract"
    fresh(repo)
    files = {
        # 20 answered + 1 timeout: 1/21 = 4.8% -> p99 labelled, p90 not
        "a/wire.jsonl": "".join(wire(i, 100 * i, 1000 * i) for i in range(1, 21)) + wire(21, 0, 999999, kind="timeout"),
        # a line after T_cut is left out; the rest of the file is used
        "b/wire.jsonl": wire(1, 55555, 555555, utc="2026-12-11T06:00:00Z") + wire(2, 2100, 21000),
        # a line with no timestamp cuts the file there: it and the 2 rows after it are left out
        "c/wire.jsonl": wire(1, 2200, 22000) + '{"event": "note"}\n' + wire(2, 44444, 444444),
        # runbook v3 item 4: a utc with no offset is unreadable: the file is cut there (2 rows), no crash
        "e/wire.jsonl": wire(1, 2300, 23000) + wire(2, 33333, 333333, utc="2026-12-10T17:00:00"),
        # runbook v3 item 6: a null effort counts as "absent"
        "f/wire.jsonl": wire(1, 2400, 24000).replace('"max_tokens": 3000', '"max_tokens": 3000, "effort": null', 1),
        # ruling 146: a build outside the allow-list: output_tokens used, latency absent and counted by build
        "g/wire.jsonl": wire(1, 2500, 77777),  # build 0a05f7f21 (listed)
        "h/wire.jsonl": wire(1, 2600, 66661),  # build 65bcd68d7 (listed)
        "i/wire.jsonl": wire(1, 2700, 66662),  # build 8555d5e46 (listed)
        "j/wire.jsonl": wire(1, 2800, 66663),  # build 1234567ab (not listed)
        # ruling 145 both labels: model label-model, 8 answered + 1 timeout + 1 cancel = 2/10 -> p90 and p99 labelled
        "d/wire.jsonl": "".join(wire(i, 10, 100 * i, model="label-model") for i in range(1, 9))
                        + wire(9, 0, 9, model="label-model", kind="timeout") + wire(10, 0, 9, model="label-model", kind="cancelled"),
    }
    for path, text in files.items():
        write(repo, path, text)
    write(repo, ".gitattributes", "* -text\n")
    commit(repo, OLD, "extraction cases")
    rev = git_out(repo, "rev-parse", "HEAD").strip()
    roots = "Writer: EL. fixture roots record\n(a) r: a; b; c; d; e; f; g; h; i; j\n\n" + "".join(
        "  (a) %s [1 records; binary x from y; key key-3 from z; build %s]\n" % (f, "0a05f7f21" if f == "g" else "3190b5597")
        for f in "abcdef") + "".join("  (a) %s [1 records; binary x from y; key key-3 from z; build %s]\n" % fb for fb in
                                     (("g", "0a05f7f21"), ("h", "65bcd68d7"), ("i", "8555d5e46"), ("j", "1234567ab")))
    with open(results + "/roots-extract.txt", "w", encoding="utf-8", newline="\n") as f:
        f.write(roots)
    roots_ref = commit_record(records, results + "/roots-extract.txt", "roots-extract.txt")
    roots_sha = digest(roots.encode("utf-8"))
    rows = ["%s  2026-12-10T17:00:00Z  %s" % (digest(text.encode("utf-8")), path) for path, text in sorted(files.items())]
    with open(results + "/manifest-extract.txt", "w", encoding="utf-8", newline="\n") as f:
        f.write("Manifest (fixture, hand-written for the extraction cases)\n# roots record: %s in %s, sha256 (git blob) %s\n"
                "# output repository: %s at pinned commit %s\n# T_cut: %s\n%s\n" % (roots_ref, records, roots_sha, repo, rev, T_CUT, "\n".join(rows)))
    rc, out = extract(records, repo, results + "/manifest-extract.txt", MODEL, results + "/profile-extract.json")
    prof = json.load(open(results + "/profile-extract.json", encoding="utf-8"))
    cut = prof["log"]["time_cut"]
    check("extraction cases exit 0, n = 29 (a 21, b 1, c 1, e 1, f 1, g 1, h 1, i 1, j 1; d is another model)", rc == 0 and prof["n"] == 29)
    check("runbook v3 item 4: utc with no offset is unreadable: file cut there, no crash",
          33333 not in prof["output_tokens"].values() and "e/wire.jsonl" in prof["log"]["time_cut"]["files_affected"])
    check("runbook v3 item 6: a null effort counts as absent", prof["effort_counts"] == {"absent": 29})
    lat = list(prof["latency_ms"].values())
    check("step 4f: a row from each listed build maps (3190b5597 a..f, 0a05f7f21, 65bcd68d7, 8555d5e46)",
          prof["log"]["latency_ms_mapping"]["builds_allowed"] == ["3190b5597", "65bcd68d7", "0a05f7f21", "8555d5e46"]
          and prof["latency_ms"]["p99"] == 77777 and prof["log"]["latency_ms_mapping"]["result_rows_absent_by_build"] == {"1234567ab": 1}
          and prof["log"]["latency_ms_mapping"]["source_by_build"]["65bcd68d7"] == "same mapping, traced for 65bcd68d7 by research step 4f"
          and prof["log"]["files_by_build"] == {"0a05f7f21": 1, "1234567ab": 1, "3190b5597": 6, "65bcd68d7": 1, "8555d5e46": 1})
    check("ruling 146 / step 4f: a row from an unlisted build: tokens used, latency absent, counted by build",
          prof["log"]["latency_ms_mapping"]["result_rows_absent_by_build"] == {"1234567ab": 1} and 66663 not in lat
          and 2800 in prof["output_tokens"].values()
          and prof["log"]["latency_ms_mapping"]["source_by_build"]["1234567ab"] == "not traced; latency_ms absent")
    check("runbook v3 item 8: the latency source is listed per build commit",
          prof["log"]["latency_ms_mapping"]["source_by_build"]["3190b5597"].startswith("tests/tools/real_validation.cpp")
          and prof["log"]["latency_ms_mapping"]["builds_allowed"] == ["3190b5597", "65bcd68d7", "0a05f7f21", "8555d5e46"])
    rc, _ = extract(records, repo, results + "/manifest-extract.txt", "label-model", results + "/profile-labels.json")
    labels = json.load(open(results + "/profile-labels.json", encoding="utf-8"))
    check("ruling 145: 2 of 10 latency rows timeouts/cancels (20%): p90 and p99 labelled lower bound",
          rc == 0 and labels["latency_timeouts_and_cancels_excluded"] == 2
          and labels["latency_ms"]["labels"] == {"p99": "lower bound (timeouts excluded)", "p90": "lower bound (timeouts excluded)"})
    check("ruling 144 item 2: a line after T_cut is left out (its values unused)",
          55555 not in prof["output_tokens"].values() and 555555 not in prof["latency_ms"].values())
    check("ruling 144 item 2: no timestamp cuts the file at that line (later rows unused)",
          44444 not in prof["output_tokens"].values() and 444444 not in prof["latency_ms"].values())
    check("ruling 144 item 2: the log and the printout give lines left out (2 + 3) and files affected",
          cut["lines_left_out"] == 7 and cut["files_affected"] == ["b/wire.jsonl", "c/wire.jsonl", "e/wire.jsonl"]
          and "time cut: 7 lines left out; files affected: b/wire.jsonl, c/wire.jsonl, e/wire.jsonl" in out)
    check("ruling 145: 1 timeout of 22 latency rows (4.5%): p99 labelled lower bound, p90 not",
          prof["latency_timeouts_and_cancels_excluded"] == 1
          and prof["latency_ms"]["labels"] == {"p99": "lower bound (timeouts excluded)"})


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", required=True)
    root = os.path.abspath(ap.parse_args().root).replace("\\", "/")
    if "/MidiGenesis-tmp/study400/" not in root + "/":
        sys.exit("--root must be under C:/GIT/MidiGenesis-tmp/study400/")
    if not os.environ.get("MG_EVIDENCE"):
        sys.exit("set MG_EVIDENCE to the mg_evidence program or its folder")
    repo, results, records = root + "/repo", root + "/results", root + "/records"
    for folder in (repo, results, records):
        fresh(folder)
    lanes = os.path.join(HERE, "rc1_lanes.json")

    pinned = build(repo, negative=False)
    rc, out = run("roots_record.py", "--repo", repo, "--rev", pinned, "--lanes", lanes, "--t-cut", T_CUT, "--out", results + "/roots.txt")
    record_bytes = open(results + "/roots.txt", "rb").read()
    record = record_bytes.decode("utf-8")
    pairs = record.split("\n\n")[0].splitlines()[1:]
    want = [
        "(a) key ring lane (frozen binary): midi/M0/s1; midi/M0/s2; rc1-supp/RR/RR-2; rc1-supp/RR/RR-2-a2; reserve-build/v2-evidence/ref-8555/s2/out; rp031/stage2/c-P001",
        "(b) lane O: midi/O/p01_lofi-1_s1_O",
        "(c) lane P1: midi-production/P1/r001_p1-0001_s1",
        "(d) lane E44-r2-analysis (rc1/offline): rc1/offline/E44-r2-analysis/x",
        "(d) lane MIDI M0..M6 (not the frozen ring): midi/M0/s3",
        "(d) lane P2 (O-ext): midi/O-ext/p01_p2-001_s1_O",
        "(d) lane P5: midi-production/P5/r01",
        "(d) lane T2 (reserve build 8555d5e46; research ruling 139): midi/T2/house-1_s1",
        "(d) lane evidence MG-286/MG-375/MG-642 (records not before the freeze): none",
        "(d) lane reserve-build 8555d5e46 (defaults-identity, local dispatch included): reserve-build/8555d5e46/defaults-identity/absent/out",
        "(d) lane reserve-build v2-evidence: reserve-build/v2-evidence/ref-8555/s1/out",
    ]
    check("roots record exit 0", rc == 0)
    check("roots record pairs = planted answer", pairs == want)
    if pairs != want:
        print("\n".join(pairs))
    check("class (a) cites binary and key fields", "(a) midi/M0/s1 [1 records; binary %s from midi/operator-binary.log (binary_sha256, --out midi/M0/s1); key key-3 from midi/M0/before-s1.json (key ring active); build 3190b5597]" % FROZEN in record)
    check("(a) needs only the frozen binary: key-4 run is (a) with its key cited",
          "(a) midi/M0/s2 [1 records; binary %s" % FROZEN in record and "key key-4 from midi/M0/before-s2.json" in record)
    check("ruling 140: P1, key 4, frozen binary -> (c)",
          "(c) midi-production/P1/r001_p1-0001_s1 [1 records; binary %s" % FROZEN in record
          and "key key-4 from midi-production/P1/state/before-1.json" in record and "midi-production/P1" not in pairs[0])
    check("ruling 140: frozen binary, key 4, not P1 -> (a)", "midi/M0/s2" in pairs[0])
    check("ruling 141: reserve-build lane with frozen binary -> (a), flagged",
          "reserve-build/v2-evidence/ref-8555/s2/out" in pairs[0]
          and "flag: lane name lane reserve-build v2-evidence, frozen binary: reserve-build/v2-evidence/ref-8555/s2/out" in record)
    check("(d) key not recorded is flagged with the files searched",
          "flag: KEY NOT RECORDED: midi-production/P5/r01 (searched midi-production/P5/r01-spend-before.json," in record)
    check("check item 3: the roots record's first line starts 'Writer: EL'", record.startswith("Writer: EL"))
    check("check item 4: a lane record committed after T_cut is listed and flagged in the roots record",
          "flag: COMMITTED AFTER T_cut, listed and not counted: midi/O/p02_pop-1_s1_O/wire.jsonl (first added 2026-12-11T17:00:00Z)" in record)
    check("x38 outside with the ruling's reason", "outside every class: x38 (ran 2026-12-08, before the freeze)" in record)
    check("ruling 144 item 3: MG-286 records before the freeze stay outside, cited",
          "  outside: evidence/MG-286/regen-20261208T183354Z/seed-7 (every record line before 2026-12-09T16:05:58-05:00; newest 2026-12-08T18:33:54+00:00)" in record
          and "evidence/MG-286" not in record.split("\n\n")[0])
    check("B5: pinned commit, first-add times: counted 17, 1 late, the post-pin file unseen",
          "at pinned commit %s" % pinned in record and "counted 17 in 17 run folders, at or after T_cut 2" in record
          and "wire-extra" not in record)

    # B1: the manifest reads the committed roots record file; its lock value is that blob's sha256
    roots_ref = commit_record(records, results + "/roots.txt", "roots-record.txt")
    blob = subprocess.run(["git", "-C", records, "cat-file", "blob", roots_ref], capture_output=True, check=True).stdout
    check("B1/B2: committed roots record blob = the bytes roots_record.py wrote, under autocrlf=true",
          blob == record_bytes and digest(blob) in out)
    margs = ["--repo", repo, "--rev", pinned, "--roots-repo", records, "--roots", roots_ref, "--t-cut", T_CUT]
    rc, _ = run("manifest.py", *margs, "--out", results + "/manifest.txt")
    text = open(results + "/manifest.txt", encoding="utf-8").read()
    manifest = [l for l in text.splitlines()[1:] if not l.startswith("#")]
    paths = [line.split("  ")[2] for line in manifest]
    check("manifest exit 0, 15 files listed", rc == 0 and len(manifest) == 15)
    check("check item 4: the manifest lists the late lane record as committed after T_cut",
          "# committed after T_cut, not listed: midi/O/p01_lofi-1_s1_O/wire-late.jsonl (first added 2026-12-11T17:00:00Z)" in text
          and "under the roots with file time at or after T_cut: 1;" in text)
    check("B1: the header names the roots record blob sha256 (the lock value)",
          "sha256 (git blob) %s" % digest(blob) in text)
    check("B1: all four classes survive (a folder of each in the listing)",
          all(any(p.startswith(f + "/") for p in paths) for f in
              ("rc1-supp/RR/RR-2", "midi/O/p01_lofi-1_s1_O", "midi-production/P1/r001_p1-0001_s1", "midi-production/P5/r01", "midi/T2/house-1_s1")))
    check("manifest leaves out x38, evidence, holdout, late, uncommitted, post-pin",
          not any(p.startswith(s) for p in paths for s in ("x38/", "evidence/", "holdout/", "midi/O/p02_", "midi/O/p03_"))
          and not any("wire-extra" in p for p in paths))
    check("B5: file time = first-add commit time", all(line.split("  ")[1] == "2026-12-10T17:00:00Z" for line in manifest))
    rc, _ = run("manifest.py", *margs, "--out", results + "/manifest-again.txt")
    check("B5: the same --rev gives a byte-equal manifest", rc == 0 and open(results + "/manifest-again.txt", "rb").read() == text.encode("utf-8"))

    rc, out = extract(records, repo, results + "/manifest.txt", MODEL, results + "/profile.json")
    profile = json.load(open(results + "/profile.json", encoding="utf-8"))
    check("extraction exit 0", rc == 0)
    check("check item 3: the run record prints PIN and T_cut",
          profile["log"]["pin"] == pinned and profile["log"]["t_cut"] == T_CUT)
    check("check item 2: the extraction hashes the manifest's git blob",
          profile["log"]["manifest_sha256_git_blob"] == digest(text.encode("utf-8")))
    for bad, why in (("2026-12-11T00:00:00Z", "not the -05:00 form"), ("2026-12-11T01:00:00-05:00", "differs from the manifest")):
        rc, _ = extract(records, repo, results + "/manifest.txt", MODEL, results + "/bad-tcut.json", t_cut=bad)
        check("check item 1: --t-cut %s -> exit 2, nothing written" % why, rc == 2 and not os.path.exists(results + "/bad-tcut.json"))
    crlf = root + "/records-crlf"
    fresh(crlf)
    write(crlf, ".gitattributes", "* text" + chr(10))
    with open(crlf + "/manifest.txt", "wb") as f:
        f.write(text.encode("utf-8").replace(bytes([10]), bytes([13, 10])))
    commit(crlf, OLD, "crlf manifest", autocrlf="true")
    rc, _ = run("extract_profile.py", "--repo", repo, "--manifest-repo", crlf, "--manifest", "HEAD:manifest.txt", "--t-cut", T_CUT,
                "--model", MODEL, "--out", results + "/profile-crlf.json")
    crlf_profile = json.load(open(results + "/profile-crlf.json", encoding="utf-8")) if rc == 0 else {}
    check("check item 2: a CRLF working copy of the manifest -> the LF blob is read and hashed, same profile",
          rc == 0 and crlf_profile["log"]["manifest_sha256_git_blob"] == profile["log"]["manifest_sha256_git_blob"]
          and crlf_profile["n"] == profile["n"])
    check("B3: published values are section 21's only, with the ruling 145 count",
          sorted(profile) == ["effort_counts", "fallback_used", "latency_ms", "latency_timeouts_and_cancels_excluded", "log", "n", "output_tokens", "schema"]
          and profile["log"]["fields_read"] == ["output_tokens", "latency_ms", "effort"])
    published = json.dumps({k: v for k, v in profile.items() if k != "log"})
    check("ruling 144 item 2: event, id and model only select; never published",
          not any('"%s"' % f in published for f in ("event", "id", "model")) and MODEL not in published)
    check("ruling 146: rows of builds outside the allow-list counted by build, not in latency",
          profile["log"]["latency_ms_mapping"]["result_rows_absent_by_build"] == {"not recorded": 6}
          and profile["latency_timeouts_and_cancels_excluded"] == 0 and "labels" not in profile["latency_ms"])
    check("ruling 146: each row's build recorded from the roots record",
          profile["log"]["files_by_build"] == {"3190b5597": 7, "65bcd68d7": 3, "8555d5e46": 2, "not recorded": 3})
    check("extraction n = 18 requests of the model (local model left out; excluded-latency requests still counted)", profile["n"] == 18)
    check("extraction nearest-rank percentiles (output_tokens, failed requests included)",
          profile["output_tokens"] == {"p50": 1000, "p90": 2000, "p99": 3000})
    check("ruling 143: latency_ms := wall_ms of answered result rows",
          {k: profile["latency_ms"][k] for k in ("p50", "p90", "p99")} == {"p50": 21000, "p90": 30000, "p99": 40000})
    check("ruling 143 exclusion: failed_before_sending row (wall_ms 1) left out of latency", profile["latency_ms"]["p50"] != 1 and 1 not in profile["latency_ms"].values())
    check("ruling 143 exclusion: timeout row (wall_ms 999999) left out of latency", 999999 not in profile["latency_ms"].values())
    check("ruling 143 exclusion: cancelled row (wall_ms 888888) left out of latency", 888888 not in profile["latency_ms"].values())
    check("ruling 143 exclusion: song and window wall_ms totals left out", not {777777, 666666} & {v for k, v in profile["latency_ms"].items() if k != "labels"})
    check("ruling 143: the log prints the mapping's source and definition",
          profile["log"]["latency_ms_mapping"]["source_and_definition"] == "tests/tools/real_validation.cpp:472-474,517 at 3190b5597: one"
          " non-streamed HTTP POST, client-side end-to-end (DNS/TLS/JSON included), retries and rollover outside the timer")
    check("extraction effort counts, missing effort = absent", profile["effort_counts"] == {"absent": 13, "high": 1, "medium": 4})
    check("no fallback when n > 0", profile["fallback_used"] is False and "fallback" not in profile)
    rc, _ = extract(records, repo, results + "/manifest.txt", "no-such-model", results + "/zero.json")
    zero = json.load(open(results + "/zero.json", encoding="utf-8"))
    check("fallback only at n = 0", rc == 0 and zero["n"] == 0 and zero["fallback"] == {"output_tokens": 3000, "latency_ms_p99": 120000})
    with open(results + "/manifest-tampered.txt", "w", encoding="utf-8", newline="\n") as f:
        f.write(text.replace(manifest[0][:64], "0" * 64, 1))
    rc, _ = extract(records, repo, results + "/manifest-tampered.txt", MODEL, results + "/neg-profile.json")
    check("extraction refuses a file that does not match the manifest", rc == 1 and not os.path.exists(results + "/neg-profile.json"))

    # B2: blob hashes stable under core.autocrlf=true with the eol=lf rule
    eol, clone = root + "/eol", root + "/eol-clone"
    fresh(eol)
    shutil.rmtree(clone, ignore_errors=True)
    write(eol, ".gitattributes", "scripts/experiments/study400/** text eol=lf\n")
    os.makedirs(os.path.join(eol, "scripts/experiments/study400"))
    shutil.copyfile(os.path.join(HERE, "manifest.py"), os.path.join(eol, "scripts/experiments/study400/manifest.py"))
    write(eol, "control/ctl.py", "x = 1\ny = 2\n")
    commit(eol, OLD, "eol", autocrlf="true")
    subprocess.run(["git", "-c", "core.autocrlf=true", "clone", "-q", eol, clone], check=True)
    checked_out = open(os.path.join(clone, "scripts/experiments/study400/manifest.py"), "rb").read()
    eol_blob = subprocess.run(["git", "-C", clone, "cat-file", "blob", "HEAD:scripts/experiments/study400/manifest.py"],
                              capture_output=True, check=True).stdout
    control = open(os.path.join(clone, "control/ctl.py"), "rb").read()
    check("B2: under autocrlf=true the eol=lf script checks out byte-equal to its blob (control file gets CRLF)",
          checked_out == eol_blob and b"\r" not in checked_out and b"\r\n" in control)
    attr = subprocess.run(["git", "-C", HERE, "check-attr", "eol", "--", "manifest.py", "extract_profile.py"],
                          capture_output=True, text=True, check=True).stdout
    check("B2: this repository gives the study400 scripts eol=lf", attr.count("eol: lf") == 2)
    top = git_out(HERE, "rev-parse", "--show-toplevel").strip()
    attr = git_out(top, "check-attr", "eol", "--", "docs/lab/research-review-audit/agents-1210b/h1-record/manifest.txt")
    check("check item 2: h1-record files (manifest, records) get eol=lf", attr.strip().endswith("eol: lf"))

    # negative cases: a frozen-binary run without a key, a post-freeze file in no lane, a ring run without a binary
    repo = root + "/repo-negative"
    fresh(repo)
    pinned = build(repo, negative=True)
    rc, _ = run("roots_record.py", "--repo", repo, "--rev", pinned, "--lanes", lanes, "--t-cut", T_CUT, "--out", results + "/neg-roots.txt")
    neg = open(results + "/neg-roots.txt", encoding="utf-8").read()
    negative_pairs = neg.split("\n\n")[0].splitlines()
    check("missing run records classify, never invalidate: exit 0", rc == 0 and " INVALID" not in negative_pairs[0])
    check("frozen binary without a key snapshot is (a), key flagged with files searched",
          "midi/M0/s4" in negative_pairs[1] and "flag: KEY NOT RECORDED: midi/M0/s4 (searched midi/M0/s4-spend-before.json," in neg)
    check("ring run without a binary is (d) binary not recorded, files searched listed",
          "(d) lane MIDI M0..M6 (binary not recorded): midi/M1/y" in negative_pairs
          and "flag: BINARY NOT RECORDED: midi/M1/y (searched midi/operator-binary.log, rc1-supp/operator-binary.log, reserve-build/v2-evidence/operator-binary.log)" in neg)
    check("post-freeze file in no lane is classed (d), not outside",
          "(d) lane unlisted evidence/MG-1000 (binary not recorded): evidence/MG-1000/20261211T003829Z" in negative_pairs
          and "flag: UNLISTED LANE: evidence/MG-1000/20261211T003829Z" in neg)
    check("ruling 144 item 3: MG-375 records after the freeze -> (d), flagged",
          "(d) lane evidence MG-286/MG-375/MG-642 (records not before the freeze): evidence/MG-375/regen-20261210T170000Z" in neg
          and "flag: OUTSIDE ENTRY NOT SHOWN BEFORE THE FREEZE: evidence/MG-375/regen-20261210T170000Z" in neg)
    check("runbook v3 item 4: utc with no offset in an outside entry -> (d), flagged, no crash",
          "(d) lane evidence MG-286/MG-375/MG-642 (records not before the freeze): evidence/MG-375/regen-20261210T170000Z; evidence/MG-642/regen-20261208T120000Z" in negative_pairs
          and "has no readable utc time" in neg)
    extraction_cases(root, results, records)
    print("%d checks failed" % len(failures))
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
