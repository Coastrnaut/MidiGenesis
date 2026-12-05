"""MG-867 (R6-291) recorder: runs each retired CTest command once (from `ctest --show-only=json-v1`), stores the
combined output (home paths redacted) under retired/, and prints one JSON record per test. Evidence only."""
import hashlib, json, os, re, subprocess, sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
NAMES = {
    "benchmark.round1_audit": "scripts/benchmark_audit.py",
    "benchmark.round1_audit_unit": "scripts/benchmark_audit.py",
    "governance.evidence_map": "scripts/evidence_map.py",
    "governance.evidence_map_negative": "scripts/evidence_map.py",
    "governance.final_reconcile": "scripts/final_reconcile.py",
    "governance.final_reconcile_negative": "scripts/final_reconcile.py",
    "governance.final_reconcile_round3_negative": "scripts/final_reconcile.py",
    "governance.final_reconcile_round4_negative": "scripts/final_reconcile.py",
    "governance.final_reconcile_round5_negative": "scripts/final_reconcile.py",
    "governance.research_backlog": "scripts/research_backlog.py",
    "governance.research_backlog_negative": "scripts/research_backlog.py",
    "governance.round3_migration": "scripts/round3_migration_check.py",
    "governance.round3_migration_negative": "scripts/round3_migration_check.py",
    "governance.round4_migration": "scripts/round4_migration_check.py",
    "governance.round4_migration_negative": "scripts/round4_migration_check.py",
    "governance.round5_migration": "scripts/round5_migration_check.py",
    "governance.round5_migration_negative": "scripts/round5_migration_check.py",
}
HOME = re.compile(r"[A-Za-z]:[\/]+Users[\/]+[^\/\s\"']+", re.I)


def main():
    commit, ctest_json = sys.argv[1], sys.argv[2]
    tests = {t["name"]: t for t in json.load(open(ctest_json, encoding="utf-8"))["tests"]}
    out = []
    for name, script in sorted(NAMES.items()):
        t = tests[name]
        props = {p["name"]: p["value"] for p in t.get("properties", [])}
        env = dict(os.environ)
        for kv in props.get("ENVIRONMENT", []):
            k, _, v = kv.partition("=")
            env[k] = v
        cwd = props.get("WORKING_DIRECTORY", str(ROOT))
        p = subprocess.run(t["command"], cwd=cwd, env=env, capture_output=True,
                           timeout=int(float(props.get("TIMEOUT", 1500))))
        text = (p.stdout + p.stderr).decode("utf-8", "replace")
        while "\r\n" in text:  # a child's text-mode CRLF piped through another CRLF layer arrives as CR CR LF
            text = text.replace("\r\n", "\n")
        text = HOME.sub("%USERPROFILE%", text)
        data = text.encode("utf-8")
        rel = f".autonomy/evidence/MG-867/retired/{name}.log"
        (ROOT / rel).write_bytes(data)
        rx = props.get("PASS_REGULAR_EXPRESSION")
        if rx:
            ok = any(re.search(r, text) for r in (rx if isinstance(rx, list) else [rx]))
        else:
            ok = p.returncode == 0
        if props.get("WILL_FAIL"):
            ok = not ok
        blob = subprocess.run(["git", "rev-parse", f"{commit}:{script}"], cwd=ROOT, capture_output=True,
                              text=True).stdout.strip()
        rec = {"name": name, "script": script, "verdict": "pass" if ok else "fail", "exit": p.returncode,
               "sha256": hashlib.sha256(data).hexdigest(), "output": rel, "commit": commit, "blob": blob}
        print(json.dumps(rec), flush=True)
        out.append(rec)
    json.dump(out, open(HERE / "retired-records.json", "w", encoding="utf-8"), indent=2)


if __name__ == "__main__":
    main()
