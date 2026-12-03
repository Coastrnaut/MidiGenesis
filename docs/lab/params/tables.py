"""Lab: Markdown tables from a sweep.py run (marginal effect of each knob, best configurations, per-song fit).
Usage: python -I tables.py [OUT_DIR] > tables.md   (default C:/GIT/MidiGenesis/out/params-2026-12-02)
Metric results only: nobody listened to these outputs."""
import json
import os
import sys

K = [("strong_ct", "strong CT"), ("ct_time", "CT time"), ("melody.stepwise_ratio", "stepwise"),
     ("melody.interval_entropy", "int. entropy"), ("melody.motif_recurrence", "motif rec."),
     ("melody.range_usage", "range"), ("arrangement.register_collisions", "collisions")]


def mean(xs):
    xs = [x for x in xs if x is not None]
    return sum(xs) / len(xs) if xs else None


def f(x):
    return "-" if x is None else f"{x:.2f}"


def main(out):
    runs = [json.loads(l) for l in open(os.path.join(out, "runs.jsonl"))]
    rows = json.load(open(os.path.join(out, "summary.json")))
    engines = list(dict.fromkeys(r["engine"] for r in runs))
    for e in engines:
        rs = [r for r in runs if r["engine"] == e]
        ok = [r for r in rs if not r["error"]]
        print(f"\n### {e}\n\n{len(rs)} runs, {len(rs) - len(ok)} errors.\n")
        knobs = [("density", lambda r: r["density"]), ("register", lambda r: r["register"])]
        for p in rs[0]["params"]:
            knobs.insert(0, (p, lambda r, p=p: r["params"][p]))
        for name, get in knobs:
            vals = sorted({get(r) for r in rs}, key=str)
            if len(vals) < 2:
                continue
            print(f"| {name} | runs (err) | " + " | ".join(h for _, h in K) + " |")
            print("|---|---|" + "---|" * len(K))
            for v in vals:
                g = [r for r in rs if get(r) == v]
                go = [r for r in g if not r["error"]]
                print(f"| {v} | {len(g)} ({len(g) - len(go)}) | " + " | ".join(f(mean([r.get(k) for r in go])) for k, _ in K) + " |")
            print()
        per_song = {}
        for r in ok:
            per_song.setdefault(r["song"], []).append(r)
        print("| song (all configs) | " + " | ".join(h for _, h in K) + " |")
        print("|---|" + "---|" * len(K))
        for s, g in sorted(per_song.items()):
            print(f"| {s} | " + " | ".join(f(mean([r.get(k) for r in g])) for k, _ in K) + " |")
        er = sorted([r for r in rows if r["engine"] == e and r["errors"] == 0 and r["strong_ct"] is not None],
                    key=lambda r: -(r["strong_ct"] - 2 * max(0, 0.6 - r["melody.stepwise_ratio"], r["melody.stepwise_ratio"] - 0.75)
                                    - 2 * max(0, 0.5 - r["melody.interval_entropy"])))
        print("\nBest error-free configurations (strong CT, penalised outside stepwise 0.6-0.75 / entropy < 0.5):\n")
        print("| config | min song strong CT | " + " | ".join(h for _, h in K) + " | target |")
        print("|---|---|" + "---|" * len(K) + "---|")
        for r in er[:4]:
            print(f"| `{r['config']}` | {f(r['strong_ct_min_song'])} | " + " | ".join(f(r[k]) for k, _ in K) + f" | {'yes' if r['meets_target'] else 'no'} |")


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "C:/GIT/MidiGenesis/out/params-2026-12-02")
