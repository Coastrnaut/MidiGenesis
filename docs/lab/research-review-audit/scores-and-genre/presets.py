"""Set D of RP-785: one request written under eight genre presets (files of E65). Standard library only.

  python -I presets.py measure EXE OUT FOLDER   one `studio analyze` per file, one at a time, stops at 08:48
  python -I presets.py plants
  python -I presets.py count FOLDER REPO
"""
import csv, json, random, statistics as st, subprocess, sys, time
from pathlib import Path

PRESETS = ["pop", "rock", "jazz", "singer_songwriter", "ambient", "house", "boom_bap", "classical"]
REQUESTS = [f"main-{i:02d}" for i in range(1, 25)]


def parts(table):
    """Variance parts of preset, request and rest; table[request][preset]. None when nothing varies."""
    r, p = len(table), len(table[0])
    grand = sum(map(sum, table)) / (r * p)
    row = [sum(x) / p - grand for x in table]
    col = [sum(x[j] for x in table) / r - grand for j in range(p)]
    rest = sum((x[j] - grand - row[i] - col[j]) ** 2 for i, x in enumerate(table) for j in range(p)) / ((r - 1) * (p - 1))
    preset = r * sum(c * c for c in col) / (p - 1)
    request = p * sum(c * c for c in row) / (r - 1)
    out = [max(0, (preset - rest) / r), max(0, (request - rest) / p), rest]
    total = sum(out)
    return [x / total for x in out] if total > 1e-18 * max(1, grand * grand) else None


def measure(exe, out, folder):
    folder.mkdir(parents=True, exist_ok=True)
    for s in REQUESTS:
        for g in PRESETS:
            target = folder / f"{s}-{g}.json"
            if target.exists():
                continue
            if time.strftime("%H:%M") >= "08:48":
                sys.exit("stopped at 08:48")
            midi = out / f"rc1/offline/E65-r2/E-65/cells/{s}-{g}.mid"
            run = subprocess.run([str(exe), "studio", "analyze", "--input", str(midi), "--all", "--composite", "--json"], capture_output=True, timeout=60)
            if run.returncode:
                print(s, g, "exit", run.returncode, run.stderr[-200:])
                continue
            result = json.loads(run.stdout)["result"]
            values = {m["id"]: None if m.get("unknown") else m["value"] for m in result["report"]["metrics"]}
            values["COMPOSITE weights, default profile"] = result["composite"]["score"]
            target.write_text(json.dumps({"profile": result["composite"]["profile"], "values": values}), encoding="utf-8")
    print("files measured:", len(list(folder.glob("*.json"))))


def plants():
    rng = random.Random(785)
    for name, make in (("preset number + little noise", lambda i, j: j + rng.gauss(0, .1)),
                       ("request number + little noise", lambda i, j: i + rng.gauss(0, .1)), ("noise", lambda i, j: rng.gauss(0, 1))):
        got = [parts([[make(i, j) for j in range(8)] for i in range(24)]) for _ in range(500)]
        print("%s: preset %.3f, request %.3f, rest %.3f" % (name, *(st.mean(g[k] for g in got) for k in range(3))))


def count(folder, repo):
    rng = random.Random(20261223)
    text = (repo / "docs/lab/paper/technical-report.md").read_text(encoding="utf-8")
    block = text[text.index("*E64, metrics marked invalid until fixed (39).*"):].split("\n\n")[0]
    data = {(s, g): json.loads((folder / f"{s}-{g}.json").read_text(encoding="utf-8")) for s in REQUESTS for g in PRESETS}
    print("files:", len(data), "profiles:", {d["profile"] for d in data.values()})
    rows, missing, same = [], [], []
    for m in data[REQUESTS[0], PRESETS[0]]["values"]:
        table = [[data[s, g]["values"][m] for g in PRESETS] for s in REQUESTS]
        if any(x is None for t in table for x in t):
            missing.append(m)
            continue
        real = parts(table)
        if real is None:
            same.append(m)
            continue
        drawn = sorted(p[0] for p in (parts(rng.choices(table, k=24)) for _ in range(2000)) if p)
        chance = [parts([rng.sample(t, 8) for t in table])[0] for _ in range(1000)]
        p = (1 + sum(c >= real[0] - 1e-12 for c in chance)) / 1001 if real[0] > 0 else 1.0
        rows.append((m, *real, drawn[int(.025 * len(drawn))], drawn[int(.975 * len(drawn)) - 1], p, int(f"`{m}`" in block)))
        if m.startswith("COMPOSITE"):
            print("%s: preset %.3f, request %.3f, rest %.3f; preset interval [%.3f, %.3f], p %.4f" % rows[-1][:7])
            print("  mean by preset:", ", ".join("%s %.3f" % (g, st.mean(t[j] for t in table)) for j, g in enumerate(PRESETS)))
    print("counted %d; no value in some file %d; the same in all files %d: %s" % (len(rows), len(missing), len(same), ", ".join(same)))
    for title, keep in (("all metrics", (0, 1)), ("marked by E64", (1,)), ("not marked", (0,))):
        some = [r for r in rows if r[7] in keep and not r[0].startswith("COMPOSITE")]
        print("%s: %d; share of the preset median %.3f, of the request %.3f; preset 0.75 or more in %d, 0.5 or more in %d, below 0.05 in %d; p < 0.05 in %d"
              % (title, len(some), st.median(r[1] for r in some), st.median(r[2] for r in some), sum(r[1] >= .75 for r in some),
                 sum(r[1] >= .5 for r in some), sum(r[1] < .05 for r in some), sum(r[6] < .05 for r in some)))
    with open(Path(__file__).with_name("presets.csv"), "w", newline="\n", encoding="utf-8") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow("metric,preset,request,rest,low,high,p_shuffle,marked_by_E64".split(","))
        w.writerows([r[0], *("%.3f" % x for x in r[1:6]), "%.4f" % r[6], r[7]] for r in sorted(rows))


if __name__ == "__main__":
    args = [Path(a) for a in sys.argv[2:]]
    {"measure": measure, "plants": plants, "count": count}[sys.argv[1]](*args)
