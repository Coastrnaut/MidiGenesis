"""MG-638: measure the whole-mix register planner on the research lab songs (read-only).

For every docs/lab/songs*/ *.mgl plan it runs `midigenesis mgl registers --json` twice:
  as_written - the plan as the lab wrote it (with its hand-made whole-mix REGISTER layout);
  no_layout  - the same plan with every REGISTER clause removed (the lab's starting point: parts without a layout).
The planner compiles each plan and its candidate layouts over the seeds and reports the mean register-collision rate
(arrangement.register_collisions: share of pitched notes overlapping in time a note of another pitched track within
2 semitones) before and after its suggestion. The lab files are only read; stripped plans, proposals and JSON reports
are written under --out. At most 4 CLI processes run at once.

Usage: python -I scripts/register_layout_measure.py --cli PATH\\TO\\midigenesis.exe --out OUT_DIR [--seeds 1,2,3]
Prints a Markdown table and writes OUT_DIR/register_layout_measure.json and .md.
"""
import argparse
import concurrent.futures
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
REGISTER = re.compile(r"\s*;\s*REGISTER\s+[A-Ga-g][#b]?-?\d+\.\.[A-Ga-g][#b]?-?\d+|REGISTER\s+[A-Ga-g][#b]?-?\d+\.\.[A-Ga-g][#b]?-?\d+\s*;\s*")


def strip_registers(text):
    return REGISTER.sub("", text)


def lab_plans(root):
    out = []
    for sub in ("songs", "songs2"):
        d = os.path.join(root, "docs", "lab", sub)
        if os.path.isdir(d):
            out += [os.path.join(d, f) for f in sorted(os.listdir(d)) if f.endswith(".mgl")]
    return out


def run(cli, plan, seeds, proposal):
    p = subprocess.run([cli, "mgl", "registers", plan, "--seeds", seeds, "--json", "--out", proposal],
                       capture_output=True, text=True, timeout=1800)
    try:
        j = json.loads(p.stdout)
    except ValueError:
        return {"ok": False, "errorCode": "no_json", "exit": p.returncode, "stderr": p.stderr[-2000:]}
    j["exit"] = p.returncode
    return j


def summary(j):
    if not j.get("ok"):
        return {"ok": False, "error": j.get("errorCode"), "exit": j.get("exit")}
    return {"ok": True, "before": j["before"]["mean"], "after": j["after"]["mean"], "beforeRates": j["before"]["rates"],
            "afterRates": j["after"]["rates"], "chosen": j["chosen"], "changed": j["changed"],
            "candidates": [(c["name"], c["compiled"], round(c["mean"], 4), c["identicalToCurrent"]) for c in j["candidates"]],
            "changedTracks": [t["name"] + " " + (t["current"] or "none") + "->" + t["suggested"] for t in j["tracks"] if t["changed"]]}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--cli", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--seeds", default="1,2,3")
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    plans = lab_plans(ROOT)
    jobs = []
    for plan in plans:
        name = os.path.splitext(os.path.basename(plan))[0]
        with open(plan, encoding="utf-8") as f:
            text = f.read()
        stripped = os.path.join(a.out, name + ".no_layout.mgl")
        with open(stripped, "w", encoding="utf-8", newline="\n") as f:
            f.write(strip_registers(text))
        jobs.append((name, "as_written", plan, os.path.join(a.out, name + ".as_written.proposed.mgl")))
        jobs.append((name, "no_layout", stripped, os.path.join(a.out, name + ".no_layout.proposed.mgl")))
    results = {}
    with concurrent.futures.ThreadPoolExecutor(max_workers=4) as ex:
        futs = {ex.submit(run, a.cli, plan, a.seeds, prop): (name, variant) for name, variant, plan, prop in jobs}
        for fut in concurrent.futures.as_completed(futs):
            name, variant = futs[fut]
            j = fut.result()
            with open(os.path.join(a.out, name + "." + variant + ".json"), "w", encoding="utf-8") as f:
                json.dump(j, f, indent=1)
            results.setdefault(name, {})[variant] = summary(j)
    lines = ["| song | as written: before | after | chosen | no layout: before | after | chosen |", "|---|---|---|---|---|---|---|"]
    for name in sorted(results):
        r = results[name]
        cells = [name]
        for v in ("as_written", "no_layout"):
            s = r.get(v, {})
            if s.get("ok"):
                cells += ["%.3f" % s["before"], "%.3f" % s["after"], s["chosen"]]
            else:
                cells += ["error " + str(s.get("error")), "", ""]
        lines.append("| " + " | ".join(cells) + " |")
    table = "\n".join(lines)
    ok = [r for r in results.values() if r.get("as_written", {}).get("ok") and r.get("no_layout", {}).get("ok")]
    never_worse = all(r["as_written"]["after"] <= r["as_written"]["before"] + 1e-12 for r in ok)
    lowered_written = sum(1 for r in ok if r["as_written"]["after"] < r["as_written"]["before"] - 1e-12)
    lowered_nolayout = [r for r in ok if r["no_layout"]["before"] > 0.05]
    nolayout_all = all(r["no_layout"]["after"] < r["no_layout"]["before"] - 1e-12 for r in lowered_nolayout)
    verdict = ("songs measured: %d of %d; as written never worse: %s; as written strictly lower: %d; "
               "no layout above 0.05: %d, all lowered: %s" % (len(ok), len(results), never_worse, lowered_written, len(lowered_nolayout), nolayout_all))
    with open(os.path.join(a.out, "register_layout_measure.json"), "w", encoding="utf-8") as f:
        json.dump({"seeds": a.seeds, "results": results, "verdict": verdict}, f, indent=1, sort_keys=True)
    with open(os.path.join(a.out, "register_layout_measure.md"), "w", encoding="utf-8") as f:
        f.write(table + "\n\n" + verdict + "\n")
    print(table)
    print(verdict)
    return 0 if len(ok) == len(results) else 1


if __name__ == "__main__":
    sys.exit(main())
