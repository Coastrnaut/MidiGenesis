"""Paper experiments X5 (roundtrip), X6 (metric perturbation validity) and X7 (Pareto vs scalar), as preregistered.

Inputs come from the X1/X2 run directory (x12_run.py). Every command is logged.
Songs made here (X5 recompiles, X6 perturbed projects, new X7 seeds) are also kept in
out/experiments/paper-x567/<run-utc>/songs/ (RP-185, docs/lab/keep_songs.py).
usage: python -I x567_run.py EXE BRIEFS.json OUTDIR
"""
import copy
import hashlib
import json
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))  # docs/lab: keep_songs
from common import canonical_events, load_project, run  # noqa: E402
from keep_songs import Songs, command_of  # noqa: E402
from stats import bootstrap_ci, holm, kendall_tau_b, median, spearman, wilcoxon_signed_rank, wilson  # noqa: E402

X6_METRICS = ["melody.phrase_development", "interval.gap_fill", "melody.leap_recovery", "harmony.chord_tone_ratio",
              "rhythm.accent_alignment", "melody.interval_entropy", "melody.stepwise_ratio", "melody.motif_recurrence"]
X7_OBJ = [("harmony.chord_tone_ratio", 1), ("melody.motif_recurrence", 1), ("rhythm.groove_consistency", 1),
          ("arrangement.role_separation", 1), ("arrangement.register_collisions", -1)]


def write_project(p, path):
    body = json.dumps(p, indent=1, sort_keys=True).encode()
    head = json.dumps({"contentSha256": hashlib.sha256(body).hexdigest(), "format": "midigenesis.project",
                       "formatVersion": 1}, separators=(",", ":")).encode()
    with open(path, "wb") as f:
        f.write(head + b"\n" + body + b"\n")


def analyze(exe, proj, log):
    out = proj + ".analyze.json"
    rec = run([exe, "analyze", proj], log)
    if rec["rc"] != 0:
        return None
    # analyze prints JSON to stdout; re-run capturing full output (run() keeps only a tail)
    import subprocess
    r = subprocess.run([exe, "analyze", proj], capture_output=True, text=True)
    try:
        d = json.loads(r.stdout)
    except json.JSONDecodeError:
        return None
    json.dump(d, open(out, "w"), indent=0)
    return {k: (v.get("value") if not v.get("unknown") else None) for k, v in d["metrics"].items()}, d


def perturb(p, kind, rng):
    q = copy.deepcopy(p)
    if kind == "tempo":
        for t in q["time"]["tempos"]:
            t["microsPerQuarter"] = int(round(t["microsPerQuarter"] / 1.3))
    elif kind == "velocity":
        for t in q["tracks"]:
            for n in t["notes"]:
                n[4] = max(1, min(127, int(round(n[4] * 0.82))))
    elif kind == "transpose":
        for t in q["tracks"]:
            if t.get("role") == "drums" or t.get("channel") == 9:
                continue
            for n in t["notes"]:
                n[3] = max(0, min(127, n[3] + 5))
        q["key"]["tonic"] = (q["key"]["tonic"] + 5) % 12
        for c in q.get("chords", []):
            c["root"] = (c["root"] + 5) % 12
            c["pitchClasses"] = [(x + 5) % 12 for x in c["pitchClasses"]]
            if c.get("bass", -1) >= 0:
                c["bass"] = (c["bass"] + 5) % 12
    elif kind == "shuffle":
        for t in q["tracks"]:
            if t.get("role") == "drums" or t.get("channel") == 9:
                continue
            pitches = [n[3] for n in t["notes"]]
            rng.shuffle(pitches)
            for n, pc in zip(t["notes"], pitches):
                n[3] = pc
    return q


def main() -> int:
    exe, briefs_path, out = os.path.abspath(sys.argv[1]), sys.argv[2], os.path.abspath(sys.argv[3])
    log = os.path.join(out, "attempts_x567.jsonl")
    briefs = [b["brief_id"] for b in json.load(open(briefs_path, encoding="utf-8"))["briefs"]]
    gen = os.path.join(out, "gen")
    songs = Songs("paper-x567")
    res = {}

    # ---- X5 roundtrip: compiled MGL fixtures (seed 1) and prose projects (seed 1)
    x5 = []
    srcs = [(f"mgl/{n}", os.path.join(out, "mgl", n)) for n in sorted(os.listdir(os.path.join(out, "mgl")))
            if n.endswith("_s1_a.mgproj")]
    srcs += [(f"gen/{b}", os.path.join(gen, f"{b}_prose_s1.mgproj")) for b in briefs]
    os.makedirs(os.path.join(out, "x5"), exist_ok=True)
    for name, proj in srcs:
        if not os.path.exists(proj):
            x5.append({"piece": name, "ok": False, "stage": "missing input"})
            continue
        base = os.path.join(out, "x5", os.path.basename(proj).replace(".mgproj", ""))
        r1 = run([exe, "mgl", "decompile", proj, "--out", base + ".mgl"], log)
        if r1["rc"] != 0:
            x5.append({"piece": name, "ok": False, "stage": "decompile", "err": r1["stderr_tail"][-200:]})
            continue
        seed = load_project(proj).get("seed", 1)
        r2 = run([exe, "mgl", "compile", base + ".mgl", "--out", base + ".rt.mid", "--seed", str(seed),
                  "--project", base + ".rt.mgproj"], log)
        if r2["rc"] != 0:
            x5.append({"piece": name, "ok": False, "stage": "recompile", "err": r2["stderr_tail"][-200:]})
            continue
        songs.keep(base + ".rt.mid", "x5-roundtrip", os.path.basename(base).replace(f"_s{seed}", "", 1), seed,
                   command=command_of(r2["argv"]), sources=[base + ".mgl", base + ".rt.mgproj"])
        a, b = canonical_events(load_project(proj)), canonical_events(load_project(base + ".rt.mgproj"))
        from collections import Counter
        ca, cb = Counter(a), Counter(b)
        common = sum((ca & cb).values())
        x5.append({"piece": name, "ok": True, "identical": a == b, "events": len(a), "events_rt": len(b),
                   "preserved_fraction": common / len(a) if a else 1.0,
                   "decompile_notes": r1["stdout_tail"][-300:] + r1["stderr_tail"][-300:]})
    ok = [r for r in x5 if r["ok"]]
    k = sum(1 for r in ok if r["identical"])
    res["X5"] = {"pieces": len(x5), "roundtrip_ok": len(ok), "identical": k, "identical_wilson_over_all": wilson(k, len(x5)),
                 "median_preserved_fraction": median([r["preserved_fraction"] for r in ok]), "rows": x5}

    # ---- X6 perturbations on prose seed-1 projects
    rng = random.Random(20261203)
    os.makedirs(os.path.join(out, "x6"), exist_ok=True)
    vals = {m: {"base": [], "tempo": [], "velocity": [], "transpose": [], "shuffle": []} for m in X6_METRICS}
    unknown = {m: 0 for m in X6_METRICS}
    for b in briefs:
        proj = os.path.join(gen, f"{b}_prose_s1.mgproj")
        if not os.path.exists(proj):
            continue
        p = load_project(proj)
        got = {}
        a = analyze(exe, proj, log)
        if a is None:
            continue
        got["base"] = a[0]
        for kind in ("tempo", "velocity", "transpose", "shuffle"):
            path = os.path.join(out, "x6", f"{b}_{kind}.mgproj")
            write_project(perturb(p, kind, rng), path)
            songs.keep(path, f"x6-{kind}", b, 1)  # a project-only song (no MIDI is made for it)
            r = analyze(exe, path, log)
            got[kind] = r[0] if r else {}
        for m in X6_METRICS:
            for kind in vals[m]:
                v = got.get(kind, {}).get(m)
                vals[m][kind].append(v)
                if v is None:
                    unknown[m] += 1
    x6 = {}
    pvals = []
    for m in X6_METRICS:
        base = vals[m]["base"]
        row = {"unknown_values": unknown[m]}
        for kind in ("tempo", "velocity", "transpose"):
            d = [abs(x - y) for x, y in zip(vals[m][kind], base) if x is not None and y is not None]
            row[f"invariance_{kind}"] = {"n": len(d), "within_0.05": sum(1 for x in d if x <= 0.05),
                                         "pass": bool(d) and sum(1 for x in d if x <= 0.05) >= 0.9 * len(d)}
        diffs = [x - y for x, y in zip(vals[m]["shuffle"], base) if x is not None and y is not None]
        w = wilcoxon_signed_rank(diffs)
        row["shuffle"] = {"n": len(diffs), "lower": sum(1 for x in diffs if x < 0),
                          "mean_diff": sum(diffs) / len(diffs) if diffs else None, "wilcoxon": w}
        pvals.append(w["p"])
        x6[m] = row
    for m, padj in zip(X6_METRICS, holm(pvals)):
        s = x6[m]["shuffle"]
        s["holm_p"] = padj
        s["known_groups_pass"] = bool(s["n"]) and s["lower"] >= 0.7 * s["n"] and padj <= 0.05 and s["wilcoxon"]["r"] < 0
    res["X6"] = x6

    # ---- X7 Pareto vs scalar on prose seeds 1..10 (seeds 4..10 generated here)
    x7 = []
    corr_pairs = {}
    taus = []
    wrng = random.Random(20261203)
    for b in briefs:
        prose = json.load(open(briefs_path, encoding="utf-8"))
        prose = next(x["prose"] for x in prose["briefs"] if x["brief_id"] == b)
        cands = []
        for s in range(1, 11):
            proj = os.path.join(gen, f"{b}_prose_s{s}.mgproj")
            if not os.path.exists(proj):
                rec = run([exe, "generate", "--prompt", prose, "--seed", str(s), "--out", proj[:-7] + ".mid",
                           "--project", proj], log)
                if rec["rc"] != 0:
                    continue
                songs.keep(proj[:-7] + ".mid", "x7-prose", b, s, command=command_of(rec["argv"]), sources=[proj])
            a = analyze(exe, proj, log)
            if a is None:
                continue
            m, d = a
            obj = [m.get(k) for k, _ in X7_OBJ]
            if any(v is None for v in obj):
                continue
            cands.append({"seed": s, "obj": [v * sgn for v, (_, sgn) in zip(obj, X7_OBJ)],
                          "composite": d["composite"]["score"]})
        if len(cands) < 2:
            x7.append({"brief_id": b, "candidates": len(cands)})
            continue
        def dominated(c):
            return any(all(o >= v for o, v in zip(x["obj"], c["obj"])) and any(o > v for o, v in zip(x["obj"], c["obj"]))
                       for x in cands if x is not c)
        nd = [c for c in cands if not dominated(c)]
        top3 = sorted(cands, key=lambda c: -c["composite"])[:3]
        outside = [c for c in nd if c not in top3]
        comp = [c["composite"] for c in cands]
        for _ in range(200):
            g = [wrng.gammavariate(1, 1) for _ in X7_OBJ]
            tot = sum(g)
            wts = [x / tot for x in g]
            taus.append(kendall_tau_b(comp, [sum(w * o for w, o in zip(wts, c["obj"])) for c in cands]))
        for i in range(len(X7_OBJ)):
            for j in range(i + 1, len(X7_OBJ)):
                corr_pairs.setdefault(f"{X7_OBJ[i][0]}~{X7_OBJ[j][0]}", []).append(
                    spearman([c["obj"][i] for c in cands], [c["obj"][j] for c in cands]))
        x7.append({"brief_id": b, "candidates": len(cands), "nondominated": len(nd),
                   "nondominated_outside_top3": len(outside),
                   "fraction_outside_top3": len(outside) / len(nd)})
    fr = [r["fraction_outside_top3"] for r in x7 if "fraction_outside_top3" in r]
    taus_ok = [t for t in taus if t == t]
    res["X7"] = {"briefs": len(x7), "rows": x7,
                 "mean_fraction_nondominated_outside_top3": sum(fr) / len(fr) if fr else None,
                 "ci": bootstrap_ci(fr) if fr else None,
                 "median_nondominated": median([r["nondominated"] for r in x7 if "nondominated" in r]),
                 "kendall_tau_composite_vs_random_weights": {"n": len(taus_ok), "median": median(taus_ok),
                                                             "share_below_0.5": sum(1 for t in taus_ok if t < 0.5) / len(taus_ok) if taus_ok else None},
                 "objective_correlations_median": {k: median([x for x in v if x == x]) for k, v in corr_pairs.items()}}
    json.dump(res, open(os.path.join(out, "x567_results.json"), "w"), indent=1)
    print(json.dumps({k: (v if k != "X5" else {kk: vv for kk, vv in v.items() if kk != "rows"}) for k, v in res.items()
                      if k != "X7"}, indent=1)[:3000])
    print(json.dumps({k: v for k, v in res["X7"].items() if k != "rows"}, indent=1))
    return 0


if __name__ == "__main__":
    sys.exit(main())
