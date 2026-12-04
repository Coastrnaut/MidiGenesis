#!/usr/bin/env python3
"""MG-551 performance gate: compare a benchmark run with the recorded baselines and the section 7 targets.

Usage:
  python -I scripts/performance_gate.py run RUN_DIR [--manifest docs/lab/engineering/rounds/round3/performance/gate-manifest.json]
      extract every manifest metric from the reports in RUN_DIR, write RUN_DIR/gate.json and RUN_DIR/gate.md
  python -I scripts/performance_gate.py check GATE_JSON [--manifest ...]
      validate a gate summary (host metadata, every manifest metric present, target claims carry values)
  python -I scripts/performance_gate.py --selftest FIXTURE_DIR [--manifest ...]
Exit codes: 0 ok, 1 violations/regressions (check: violations only), 2 unreadable input.
Regression rule: time p95 regresses when value > baseline x 1.5 + 5 ms; memory when value > baseline x 1.25 + 16 MiB.
A comparison on a different CPU or memory size is labelled "different host" and never counted as a regression; a run
whose load was above 0.5 is labelled "loaded host". Targets are "met on this host" / "missed on this host" only.
Rows whose status is not ok are "not measured" with the recorded error, never a pass.
"""
import argparse
import json
import math
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT_MANIFEST = HERE.parent / "docs" / "lab" / "engineering" / "rounds" / "round3" / "performance" / "gate-manifest.json"
SCHEMA = "mg.performance.gate.v1"
MIB = 1024 * 1024
PERSONAL = re.compile(r"(?i)([a-z]:\\users\\|/home/|/users/[^/]+/|[\w.+-]+@[\w-]+\.[\w.]+)")


def load(p):
    return json.loads(Path(p).read_text(encoding="utf-8"))


OK_STATUS = (None, "ok", "measured")


def select(report, sel):
    """sel: {"rows": key path to the row list, "match": {field: value}, "field": value field}.
    Returns (value, failure reason or None)."""
    rows = report
    for k in sel.get("rows", "rows").split("."):
        rows = rows.get(k, []) if isinstance(rows, dict) else []
    for r in rows if isinstance(rows, list) else []:
        if all(r.get(k) == v for k, v in sel.get("match", {}).items()):
            if r.get("status") not in OK_STATUS:
                return None, f"operation {r.get('status')}: {r.get('error', 'no detail')}"
            v = r
            for k in sel["field"].split("."):
                v = v.get(k) if isinstance(v, dict) else None
            return v, None
    return None, None


def targets_of(m):
    t = m.get("target_ms")
    if t is None:
        return []
    return list(t) if isinstance(t, list) else [t]


def target_results(value, targets):
    return {f"{t:g}": ("met on this host" if value <= t else "missed on this host") for t in targets}


def host_of(meta):
    return {k: meta.get(k) for k in ("cpu", "logical_processors", "physical_memory_bytes", "os", "qt", "build_config")}


def regression(kind, value, baseline):
    if kind == "memory":
        return value > baseline * 1.25 + 16 * MIB
    return value > baseline * 1.5 + 5.0


def run_gate(run_dir, manifest, contaminated=None):
    contaminated = contaminated or {}
    run_dir = Path(run_dir)
    reports, metas = {}, {}
    for name, rep in manifest["reports"].items():
        p = run_dir / rep["file"]
        if p.exists():
            reports[name] = load(p)
            metas[name] = reports[name].get("metadata", {})
    base_host = manifest["baseline_host"]
    metrics, regressions, missing = [], [], []
    for m in manifest["metrics"]:
        rep = reports.get(m["report"])
        value, failure = select(rep, m["selector"]) if rep else (None, None)
        meta = metas.get(m["report"], {})
        entry = {"id": m["id"], "unit": m["unit"], "kind": m["kind"], "baseline": m["baseline"], "report": m["report"]}
        if not isinstance(value, (int, float)) or isinstance(value, bool):
            reason = failure or ("report missing" if rep is None else "metric missing in report")
            entry.update({"status": "not measured", "reason": reason})
            missing.append(m["id"])
            metrics.append(entry)
            continue
        entry["value"] = value
        h = host_of(meta)
        same_host = h.get("cpu") == base_host.get("cpu") and all(
            h.get(k) is None or h.get(k) == base_host.get(k) for k in ("logical_processors", "physical_memory_bytes"))
        loaded = bool(meta.get("loaded_host"))
        entry["host"] = host_of(meta)
        entry["loaded_host"] = loaded
        base_settings = manifest["reports"][m["report"]].get("baseline_settings", {})
        changed = [f"{k} {meta.get(k)} vs {v}" for k, v in base_settings.items() if meta.get(k) != v]
        if not same_host:
            entry["comparison"] = "different host"
            entry["regressed"] = False
        elif m["report"] in contaminated:
            # Measured while another benchmark loaded the host: reported, never compared.
            entry["comparison"] = "contaminated (" + contaminated[m["report"]] + ")"
            entry["regressed"] = False
        elif changed:
            # Same machine, other settings (platform, renderer, session): not comparable, never counted.
            entry["comparison"] = "different settings (" + "; ".join(changed) + ")"
            entry["regressed"] = False
        else:
            entry["regressed"] = regression(m["kind"], value, m["baseline"])
            entry["comparison"] = "same host" + (", loaded host" if loaded else "")
            if entry["regressed"]:
                regressions.append(m["id"])
        if targets_of(m):
            entry["targets"] = target_results(value, targets_of(m))
        if m.get("render_path") == "accelerated":
            gl = meta.get("gl_renderer") or "OpenGL not reported"
            kind = "software OpenGL" if meta.get("software_gl") else "hardware OpenGL"
            entry["render_path"] = f"accelerated ({kind}: {gl})"
        elif m.get("render_path"):
            entry["render_path"] = m["render_path"]
        metrics.append(entry)
    gate = {
        "schema": SCHEMA,
        "run": run_dir.name,
        "hosts": {k: host_of(v) for k, v in metas.items()},
        "loads": {k: [v.get("load_before"), v.get("load_after")] for k, v in metas.items()},
        "reference_host": manifest.get("reference_host", "none designated"),
        "metrics": metrics,
        "regressions": regressions,
        "missing": missing,
        "contaminated": contaminated,
        "not_gated": manifest.get("not_gated", []),
        "blockers": manifest["blockers"],
        "complete": not missing,
    }
    (run_dir / "gate.json").write_text(json.dumps(gate, indent=2) + "\n", encoding="utf-8")
    (run_dir / "gate.md").write_text(render_md(gate), encoding="utf-8")
    return gate


def render_md(g):
    lines = [f"# Performance gate run {g['run']}", "",
             f"Reference host: {g['reference_host']}. Values hold for the host and settings named here only.", ""]
    for name, h in g["hosts"].items():
        lp = f"{h['logical_processors']} logical processors" if h.get("logical_processors") else "logical processors not recorded"
        mem = f"{round(h['physical_memory_bytes'] / 2**30)} GiB" if h.get("physical_memory_bytes") else "memory not recorded"
        lines.append(f"- {name}: {h.get('cpu')}, {lp}, {mem},{h.get('os')}, Qt {h.get('qt')}, "
                     f"{h.get('build_config')}; load {g['loads'][name][0]} before / {g['loads'][name][1]} after")
    lines += ["", "| Metric | Value | Baseline | Regressed | Target | Comparison |", "|---|---:|---:|---|---|---|"]
    for m in g["metrics"]:
        if m.get("status") == "not measured":
            lines.append(f"| {m['id']} | not measured ({m['reason']}) | {m['baseline']} | - | - | - |")
            continue
        tgt = "; ".join(f"{r} (<= {t} ms)" for t, r in m["targets"].items()) if "targets" in m else "-"
        if m.get("render_path"):
            tgt += f" [{m['render_path']}]"
        lines.append(f"| {m['id']} | {m['value']} {m['unit']} | {m['baseline']} | {'YES' if m['regressed'] else 'no'} | {tgt} | {m['comparison']} |")
    lines += ["", f"Regressions: {', '.join(g['regressions']) or 'none'}. Missing: {', '.join(g['missing']) or 'none'}.",
              f"Gate complete: {'yes' if g['complete'] else 'no'}.", "", "Blockers and owner-pending checks:", ""]
    lines += [f"- {b}" for b in g["blockers"]]
    if g.get("contaminated"):
        lines += ["", "Measured under concurrent load (reported, not compared):", ""]
        lines += [f"- {k}: {v}" for k, v in g["contaminated"].items()]
    if g.get("not_gated"):
        lines += ["", "Not gated here:", ""] + [f"- {b}" for b in g["not_gated"]]
    return "\n".join(lines) + "\n"


def check(gate, manifest):
    errs = []
    if not isinstance(gate, dict) or gate.get("schema") != SCHEMA:
        return [f"schema must be {SCHEMA}"]
    hosts = gate.get("hosts")
    if not isinstance(hosts, dict) or not hosts:
        errs.append("host metadata missing")
    else:
        for name, h in hosts.items():
            if not isinstance(h, dict) or not all(h.get(k) for k in ("cpu", "os", "build_config")):
                errs.append(f"host metadata incomplete for {name}")
    ids = [m.get("id") for m in gate.get("metrics", []) if isinstance(m, dict)]
    for m in manifest["metrics"]:
        if ids.count(m["id"]) != 1:
            errs.append(f"metric {m['id']} must appear exactly once")
    for m in gate.get("metrics", []):
        if not isinstance(m, dict):
            continue
        if m.get("status") == "not measured":
            if "value" in m or "targets" in m or not m.get("reason"):
                errs.append(f"{m.get('id')}: a metric that was not measured needs a reason and no value or target result")
            continue
        v = m.get("value")
        if not isinstance(v, (int, float)) or isinstance(v, bool) or math.isnan(v):
            errs.append(f"{m.get('id')}: value missing")
            continue
        man = next((x for x in manifest["metrics"] if x["id"] == m.get("id")), None)
        if man is not None and targets_of(man):
            if m.get("targets") != target_results(v, targets_of(man)):
                errs.append(f"{m.get('id')}: target results disagree with the value or the manifest")
        elif "targets" in m:
            errs.append(f"{m.get('id')}: target result without a manifest target")
        if not isinstance(m.get("host"), dict):
            errs.append(f"{m.get('id')}: no host for the value")
        if man is not None and m.get("comparison", "").startswith("same host"):
            if bool(m.get("regressed")) != regression(man["kind"], v, man["baseline"]):
                errs.append(f"{m.get('id')}: regression flag disagrees with the rule")
        if m.get("regressed") and m.get("id") not in gate.get("regressions", []):
            errs.append(f"{m.get('id')}: regression not listed")
    if not gate.get("blockers"):
        errs.append("blockers must be listed")
    if gate.get("complete") != (not gate.get("missing")):
        errs.append("complete must be true only when nothing is missing")
    if PERSONAL.search(json.dumps(gate)):
        errs.append("summary contains a personal path or e-mail address")
    return errs


SELFTEST = {
    "performance_gate_valid.json": True,
    "performance_gate_no_host.json": False,
    "performance_gate_missing_metric.json": False,
    "performance_gate_false_target.json": False,
    "performance_gate_hidden_regression.json": False,
}


def selftest(directory, manifest):
    bad = 0
    for name, expect in SELFTEST.items():
        got = not check(load(Path(directory) / name), manifest)
        if got != expect:
            bad += 1
            print(f"ERROR selftest {name}: accepted={got}, expected {expect}")
    # The regression rule itself: a doubled interaction p95 is a regression, the baseline is not.
    m = next(x for x in manifest["metrics"] if x["kind"] == "time")
    if not regression("time", m["baseline"] * 2 + 10, m["baseline"]) or regression("time", m["baseline"], m["baseline"]):
        bad += 1
        print("ERROR selftest: regression rule")
    if bad:
        return 1
    print(f"performance_gate: selftest OK cases={len(SELFTEST) + 1}")
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("mode", nargs="?", choices=["run", "check"])
    ap.add_argument("path", nargs="?")
    ap.add_argument("--manifest", default=str(DEFAULT_MANIFEST))
    ap.add_argument("--selftest", metavar="FIXTURE_DIR")
    ap.add_argument("--contaminated", action="append", default=[], metavar="REPORT=REASON",
                    help="run mode: label a report measured under concurrent load (never compared)")
    args = ap.parse_args(argv)
    try:
        manifest = load(args.manifest)
    except (OSError, ValueError) as e:
        print(f"ERROR manifest unreadable ({e.__class__.__name__})")
        return 2
    if args.selftest:
        return selftest(args.selftest, manifest)
    if args.mode == "run":
        g = run_gate(args.path, manifest, dict(c.split('=', 1) for c in args.contaminated))
        print(f"performance_gate: run {g['run']}: {len(g['metrics'])} metrics, regressions {len(g['regressions'])}, "
              f"missing {len(g['missing'])}, complete {g['complete']}")
        return 1 if g["regressions"] or g["missing"] else 0
    if args.mode == "check":
        try:
            gate = load(args.path)
        except (OSError, ValueError) as e:
            print(f"ERROR unreadable ({e.__class__.__name__})")
            return 2
        errs = check(gate, manifest)
        for e in errs:
            print(f"ERROR {e}")
        if errs:
            return 1
        print(f"performance_gate: OK metrics={len(gate['metrics'])} regressions={len(gate['regressions'])}")
        return 0
    ap.error("choose run, check or --selftest")


if __name__ == "__main__":
    sys.exit(main())
