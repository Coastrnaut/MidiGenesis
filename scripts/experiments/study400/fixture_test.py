"""Planted-fixture test of roots_record.py, manifest.py and extract_profile.py (design v7.1 section 21 item 1,
research ruling 137). It builds a small git repository shaped like MidiGenesis-out under --root, runs the three
scripts on it and compares the results with the planted answer. Nothing is sent and the real output repository is
never read.

Usage: python -I fixture_test.py --root C:/GIT/MidiGenesis-tmp/study400/fixture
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
failures = []


def check(name, ok):
    print(("PASS " if ok else "FAIL ") + name)
    if not ok:
        failures.append(name)


def write(root, path, text):
    full = os.path.join(root, path)
    os.makedirs(os.path.dirname(full), exist_ok=True)
    with open(full, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)


def wire(i, out_tokens, wall_ms, effort=None, model=MODEL, result=True):
    dispatch = {"event": "dispatch", "id": i, "model": model, "provider": "claude", "max_tokens": 3000}
    if effort:
        dispatch["effort"] = effort
    lines = [json.dumps(dispatch)]
    if result:
        lines.append(json.dumps({"event": "result", "id": i, "output_tokens": out_tokens, "wall_ms": wall_ms, "ok": True}))
    return "\n".join(lines) + "\n"


def build(root, negative):
    if os.path.isdir(root):
        shutil.rmtree(root, onexc=lambda func, path, _: (os.chmod(path, 0o666), func(path)))
    os.makedirs(root)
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
        "midi/O/p02_pop-1_s1_O/wire.jsonl": wire(1, 1, 1),  # made after T_cut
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
        "rc1/offline/E44-r2-analysis/x/wire.jsonl": wire(1, 1700, 27000),
        # ruling 141: a named (d) lane whose run records the frozen binary is (a), flagged
        "reserve-build/v2-evidence/ref-8555/s2/out/wire.jsonl": wire(1, 600, 12000),
        "reserve-build/v2-evidence/operator-binary.log":
            "2026-12-10 11:00:00 EST binary_sha256=%s expected=%s args=--out %sreserve-build/v2-evidence/ref-8555/s2/out\n"
            % (FROZEN, FROZEN, OUT),
        # outside, skipped or not a request record
        "x38/MG-286/run/wire.jsonl": wire(1, 9999, 99999),
        "evidence/MG-286/regen-20261208T183354Z/seed-7/wire.jsonl": wire(1, 9999, 99999),
        "holdout/sealed/wire.jsonl": wire(1, 9999, 99999),
        "midi/O/p01_lofi-1_s1_O/checkpoint.jsonl": "not a request record\n",
    }
    if negative:
        files["midi/M0/s4/wire.jsonl"] = wire(1, 1, 1)  # frozen binary, no key snapshot
        files["evidence/MG-1000/20261211T003829Z/wire.jsonl"] = wire(1, 1, 1)  # after the freeze, in no lane
        files["midi/M1/y/wire.jsonl"] = wire(1, 1, 1)  # ring lane, no binary in any record
    for path, text in files.items():
        write(root, path, text)
    git = ["git", "-C", root, "-c", "user.name=fixture", "-c", "user.email=fixture@example.invalid", "-c", "core.autocrlf=false"]
    subprocess.run(git[:3] + ["init", "-q"], check=True)
    write(root, ".gitattributes", "* -text\n")
    subprocess.run(git + ["add", "-A"], check=True)
    subprocess.run(git + ["commit", "-q", "-m", "planted"], check=True)
    for path in files:
        os.utime(os.path.join(root, path), (OLD, LATE if path.startswith("midi/O/p02") else OLD))
    write(root, "midi/O/p03_uncommitted/wire.jsonl", wire(1, 1, 1))


def run(script, *args):
    p = subprocess.run([sys.executable, "-I", os.path.join(HERE, script)] + list(args), capture_output=True, text=True)
    return p.returncode, p.stdout


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", required=True)
    root = os.path.abspath(ap.parse_args().root).replace("\\", "/")
    if "/MidiGenesis-tmp/study400/" not in root + "/":
        sys.exit("--root must be under C:/GIT/MidiGenesis-tmp/study400/")
    repo, results = root + "/repo", root + "/results"
    os.makedirs(results, exist_ok=True)
    lanes = os.path.join(HERE, "rc1_lanes.json")

    build(repo, negative=False)
    rc, _ = run("roots_record.py", "--repo", repo, "--lanes", lanes, "--t-cut", T_CUT, "--out", results + "/roots.txt")
    record = open(results + "/roots.txt", encoding="utf-8").read()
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
        "(d) lane reserve-build 8555d5e46 (defaults-identity, local dispatch included): reserve-build/8555d5e46/defaults-identity/absent/out",
        "(d) lane reserve-build v2-evidence: reserve-build/v2-evidence/ref-8555/s1/out",
    ]
    check("roots record exit 0", rc == 0)
    check("roots record pairs = planted answer", pairs == want)
    if pairs != want:
        print("\n".join(pairs))
    check("class (a) cites binary and key fields", "(a) midi/M0/s1 [1 records; binary %s from midi/operator-binary.log (binary_sha256, --out midi/M0/s1); key key-3 from midi/M0/before-s1.json (key ring active)]" % FROZEN in record)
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
    check("x38 outside with the ruling's reason", "outside every class: x38 (ran 2026-12-08, before the freeze)" in record)
    check("counted 17 records, 1 late", "counted 17 in 17 run folders, at or after T_cut 1" in record)

    rc, _ = run("manifest.py", "--repo", repo, "--roots", results + "/roots.txt", "--t-cut", T_CUT, "--out", results + "/manifest.txt")
    manifest = [l for l in open(results + "/manifest.txt", encoding="utf-8").read().splitlines() if not l.startswith("#")]
    check("manifest exit 0, 15 files listed", rc == 0 and len(manifest) == 15)
    check("manifest leaves out x38, evidence, holdout, late, uncommitted",
          not any(line.split("  ")[2].startswith(s) for line in manifest
                  for s in ("x38/", "evidence/", "holdout/", "midi/O/p02_", "midi/O/p03_")))

    rc, out = run("extract_profile.py", "--repo", repo, "--manifest", results + "/manifest.txt", "--model", MODEL, "--out", results + "/profile.json")
    profile = json.load(open(results + "/profile.json", encoding="utf-8"))
    check("extraction exit 0", rc == 0)
    check("extraction n = 15 requests of the model (14 answered, 1 without result; local model left out)",
          profile["n"] == 15 and profile["requests_without_a_result_line"] == 1 and profile["output_tokens"]["count"] == 14)
    check("extraction nearest-rank percentiles", profile["output_tokens"] == {"count": 14, "p50": 1100, "p90": 2000, "p99": 3000}
          and profile["latency_ms"]["p99"] == 40000)
    check("extraction effort counts", profile["effort_counts"] == {"absent": 10, "high": 1, "medium": 4})
    check("no fallback when n > 0", profile["fallback_used"] is False and "fallback" not in profile)
    rc, _ = run("extract_profile.py", "--repo", repo, "--manifest", results + "/manifest.txt", "--model", "no-such-model", "--out", results + "/zero.json")
    zero = json.load(open(results + "/zero.json", encoding="utf-8"))
    check("fallback only at n = 0", rc == 0 and zero["n"] == 0 and zero["fallback"] == {"output_tokens": 3000, "latency_ms_p99": 120000})

    # negative cases: a frozen-binary run without a key, a post-freeze file in no lane, a file changed after the manifest
    repo = root + "/repo-negative"
    build(repo, negative=True)
    rc, _ = run("roots_record.py", "--repo", repo, "--lanes", lanes, "--t-cut", T_CUT, "--out", results + "/neg-roots.txt")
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
    with open(os.path.join(repo, "midi/O/p01_lofi-1_s1_O/wire.jsonl"), "a", encoding="utf-8") as f:
        f.write("tampered\n")
    rc, _ = run("manifest.py", "--repo", repo, "--roots", results + "/roots.txt", "--t-cut", T_CUT, "--out", results + "/neg-manifest.txt")
    check("manifest INVALID on a file changed after commit", rc == 1)
    rc, _ = run("extract_profile.py", "--repo", repo, "--manifest", results + "/manifest.txt", "--model", MODEL, "--out", results + "/neg-profile.json")
    check("extraction refuses a file that no longer matches the manifest", rc == 1 and not os.path.exists(results + "/neg-profile.json"))
    print("%d checks failed" % len(failures))
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
