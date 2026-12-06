"""MG-790 governance.r6_selfcheck_preflight: on a clean planted root with an evidence-build record every preflight
check passes with its observed values (entry problems 0, fixture manifest sha256, version fields per CLI, 0 probe
violations) and selfcheck-probe.json holds the probe samples; a development preflight records the version fields; a
probe command that cannot start fails outbound_probe (never a silent pass); a run-all whose preflight fails runs no entry
and reports outcome selfcheck_failed with exit 0."""
import hashlib
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import selfcheck_common as SC  # noqa: E402

PP = SC.PP
NAME = "r6_selfcheck_preflight"


def main():
    bins = PP.bins_from_args()
    f = []
    with SC.planted(bins) as p:
        run = p.tmp / "pre" / "run"
        run.mkdir(parents=True)
        r = SC.selfcheck(p, run, "pre")
        doc = r.doc or {}
        checks = {c["check"]: c for c in doc.get("checks", [])}
        if r.returncode or doc.get("outcome") != "pass" or tuple(checks) != SC.PRE:
            f.append(f"clean preflight: exit {r.returncode} {doc.get('outcome')} {SC.failed(doc)} {r.stderr[-300:]}")
        else:
            fm = (p.root / "tests/fixtures/r6/manifest.json").read_bytes().replace(b"\r\n", b"\n")
            if checks["entry_hashes"]["observed"] != {"problems": 0, "stale": []}:
                f.append(f"entry_hashes observed {checks['entry_hashes']['observed']}")
            if checks["fixture_manifest"]["observed"]["sha256"] != hashlib.sha256(fm).hexdigest():
                f.append("fixture_manifest observed sha256 is not the manifest's")
            fields = checks["evidence_build"]["observed"]
            if sorted(fields) != ["midigenesis", "midigenesis_studio_core"] or \
                    any(not isinstance(v, dict) or "sourceCommit" not in v for v in fields.values()):
                f.append(f"evidence_build observed {fields}")
            if checks["outbound_probe"]["observed"] != {"violations": 0}:
                f.append(f"outbound_probe observed {checks['outbound_probe']['observed']}")
        probe = run / "selfcheck-probe.json"
        if not probe.is_file() or json.loads(probe.read_text(encoding="utf-8")).get("interval_ms") != 100:
            f.append("selfcheck-probe.json missing or without the 100 ms interval")
        if not (run / "selfcheck.json").is_file():
            f.append("selfcheck.json not written")
        text = (run / "selfcheck.json").read_text(encoding="utf-8") if (run / "selfcheck.json").is_file() else ""
        if "Users" in text or "duration" in text:
            f.append("selfcheck.json holds a home path or timing")
        dev = p.run("selfcheck", str(run), "--phase", "pre", "--dev-bin", PP.dev_bin(bins)).doc or {}
        if dev.get("mode") != "dev" or "evidence_build" in SC.failed(dev):
            f.append(f"development preflight: {dev.get('mode')} {SC.failed(dev)}")
        bad = SC.selfcheck(p, run, "pre", "--test-probe-cmd", json.dumps([str(p.tmp / "no-such-program.exe")]))
        if SC.failed(bad.doc) != ["outbound_probe"]:
            f.append(f"unstartable probe: failed {SC.failed(bad.doc)}")
        out = p.tmp / "blocked" / "run"
        r = p.run("run-all", "--bin-root", SC.bin_root(p), "--out", str(out), "--test-probe-cmd", SC.outbound_cmd(p))
        doc = r.doc or {}
        if r.returncode or doc.get("outcome") != "selfcheck_failed" or doc.get("counts", {}).get("ran") != 0 or \
                any(s["status"] != "not_run" for s in doc.get("entries", [])) or list(out.glob("E-*")):
            f.append(f"failed preflight in run-all: exit {r.returncode} {doc.get('outcome')} {doc.get('counts')}")
    return PP.report(NAME, f, "clean preflight passes with observed values; failed preflight runs no entry")


if __name__ == "__main__":
    sys.exit(main())
