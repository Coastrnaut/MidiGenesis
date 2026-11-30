"""MG-297 evidence map negative/positive suite on synthetic repositories (standard library only).

Usage: python -I tests/scripts/test_evidence_map.py
Each case builds a temporary repository (ledger + evidence files) and runs scripts/evidence_map.py on it.
Prints "test_evidence_map: OK (<n> checks)" and exits 0 when every check passes.
"""
import hashlib
import json
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOOL = ROOT / "scripts" / "evidence_map.py"
IDS = [f"MG-{n:03d}" for n in range(137, 302)]
FAILS = []
COUNT = 0


def check(cond, what):
    global COUNT
    COUNT += 1
    if not cond:
        FAILS.append(what)
        print("FAIL:", what)


def make_repo(tmp: Path, mutate=None):
    """Complete repository: every ID passed; one batch gate log shared by all IDs plus a per-ID evidence directory."""
    log_rel = ".autonomy/evidence/MG-137/20260101T000000Z/test-release.log"
    man_rel = ".autonomy/evidence/MG-137/20260101T000000Z/manifest.json"
    (tmp / log_rel).parent.mkdir(parents=True, exist_ok=True)
    (tmp / log_rel).write_bytes(b"100% tests passed\n")
    (tmp / man_rel).write_text("{}", encoding="utf-8")
    digest = hashlib.sha256(b"100% tests passed\n").hexdigest()
    features = []
    for fid in IDS:
        features.append({"id": fid, "state": "pass", "spec_path": f"specs/{fid[3:]}-x",
                         "checks": [{"name": "test-release", "exit_code": 0, "log": log_rel, "log_sha256": digest}],
                         "evidence": [man_rel]})
    ledger = {"features": features}
    if mutate:
        mutate(tmp, ledger)
    (tmp / ".autonomy" / "ledger.json").write_text(json.dumps(ledger), encoding="utf-8")


def run(tmp: Path, *extra):
    out = tmp / "map.json"
    r = subprocess.run([sys.executable, "-I", str(TOOL), "check", "--root", str(tmp), "--out", str(out), *extra],
                       capture_output=True, text=True, timeout=60)
    data = json.loads(out.read_text(encoding="utf-8")) if out.exists() else None
    return r, data


def feature(ledger, fid):
    return next(f for f in ledger["features"] if f["id"] == fid)


def entry(data, fid):
    return next(e for e in data["features"] if e["id"] == fid)


def case(name, mutate, want_exit, extra=(), probe=None):
    with tempfile.TemporaryDirectory(prefix="mg297_map_") as d:
        tmp = Path(d)
        make_repo(tmp, mutate)
        r, data = run(tmp, *extra)
        check(r.returncode == want_exit, f"{name}: exit {r.returncode}, want {want_exit}\n{r.stdout[-400:]}{r.stderr[-400:]}")
        check(data is not None and len(data["features"]) == 165 and
              [e["id"] for e in data["features"]] == IDS, f"{name}: 165 IDs in order")
        if probe and data is not None:
            probe(data, r)


def main() -> int:
    if not TOOL.exists():
        print("test_evidence_map: FAILED (scripts/evidence_map.py missing)")
        return 1

    case("complete", None, 0, probe=lambda d, r: (
        check(d["summary"]["mapped"] == 165 and d["summary"]["unmapped"] == [], "complete: 165 mapped"),
        check("evidence map: OK (165/165 mapped, 0 unmapped)" in r.stdout, "complete: OK line")))
    case("complete/release", None, 0, ["--release"])

    def passed_no_evidence(tmp, led):
        f = feature(led, "MG-200")
        f["checks"], f["evidence"] = [], []
    case("passed-without-evidence", passed_no_evidence, 1, probe=lambda d, r: (
        check("passed-without-evidence" in entry(d, "MG-200")["problems"], "pwe: problem recorded"),
        check("ERROR MG-200: passed-without-evidence" in r.stdout, "pwe: error line")))

    def missing_log(tmp, led):
        feature(led, "MG-150")["checks"][0]["log"] = ".autonomy/evidence/MG-150/nope/test-release.log"
    case("missing-path", missing_log, 1, probe=lambda d, r: check(
        any(p.startswith("missing-path") for p in entry(d, "MG-150")["problems"]), "missing: problem recorded"))

    def bad_hash(tmp, led):
        feature(led, "MG-160")["checks"][0]["log_sha256"] = "0" * 64
    case("hash-mismatch", bad_hash, 1, probe=lambda d, r: check(
        any(p.startswith("hash-mismatch") for p in entry(d, "MG-160")["problems"]), "hash: problem recorded"))

    def pending(tmp, led):
        f = feature(led, "MG-299")
        f["state"], f["checks"], f["evidence"] = "pending", [], []
    case("pending/default", pending, 0, probe=lambda d, r: (
        check(d["summary"]["unmapped"] == ["MG-299"], "pending: listed unmapped"),
        check(not entry(d, "MG-299")["mapped"], "pending: mapped false")))
    case("pending/release", pending, 1, ["--release"], probe=lambda d, r: check(
        "ERROR MG-299: unmapped" in r.stdout, "pending/release: error line"))

    def evidence_dir_only(tmp, led):
        f = feature(led, "MG-280")
        f["state"], f["checks"], f["evidence"] = "pending", [], []
        p = tmp / ".autonomy" / "evidence" / "MG-280" / "red-phase.log"
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text("red\n", encoding="utf-8")
    case("evidence-dir", evidence_dir_only, 0, probe=lambda d, r: check(
        entry(d, "MG-280")["mapped"] and entry(d, "MG-280")["evidence_dir"] == ".autonomy/evidence/MG-280",
        "evidence-dir: mapped via directory"))

    def absent(tmp, led):
        led["features"] = [f for f in led["features"] if f["id"] != "MG-301"]
    case("not-in-ledger", absent, 1, probe=lambda d, r: check(
        "not-in-ledger" in entry(d, "MG-301")["problems"], "absent: problem recorded"))

    case("shared-batch", None, 0, probe=lambda d, r: check(
        all(".autonomy/evidence/MG-137/20260101T000000Z/test-release.log" in entry(d, i)["evidence"] for i in ("MG-137", "MG-250")),
        "shared batch log maps to several IDs"))

    with tempfile.TemporaryDirectory(prefix="mg297_map_") as d:
        r = subprocess.run([sys.executable, "-I", str(TOOL), "check", "--root", d], capture_output=True, text=True, timeout=60)
        check(r.returncode == 2, f"unreadable ledger exit {r.returncode}, want 2")

    if FAILS:
        print(f"test_evidence_map: FAILED ({len(FAILS)} of {COUNT})")
        return 1
    print(f"test_evidence_map: OK ({COUNT} checks)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
