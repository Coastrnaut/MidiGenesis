"""How much of a score is explained by genre (RP-785). Standard library only; reads recorded values, runs no program.

  python -I share.py plants            made-up data only
  python -I share.py real OUT REPO     OUT = the MidiGenesis-out checkout, REPO = this repository
"""
import csv, json, random, statistics as st, sys
from math import exp, lgamma, log
from pathlib import Path

GENRES = 8
SHUFFLES = 5000
DRAWS = 2000


def shares(groups):
    """Raw and adjusted share of the variance that lies between the groups. None when nothing varies."""
    values = [v for g in groups for v in g]
    n, k = len(values), len(groups)
    grand = sum(values) / n
    between = sum(len(g) * (sum(g) / len(g) - grand) ** 2 for g in groups)
    within = sum((v - sum(g) / len(g)) ** 2 for g in groups for v in g)
    if between + within <= 1e-18 * max(1.0, grand * grand):
        return None
    size = (n - sum(len(g) ** 2 for g in groups) / n) / (k - 1)  # 3 when all groups have 3 songs
    msb, msw = between / (k - 1), within / (n - k)
    return between / (between + within), (msb - msw) / (msb + (size - 1) * msw), msb, msw, size


def beta_cdf(x, a, b):
    """Incomplete beta function by its continued fraction."""
    if x <= 0 or x >= 1:
        return float(x >= 1)
    if x > (a + 1) / (a + b + 2):
        return 1 - beta_cdf(1 - x, b, a)
    front = exp(lgamma(a + b) - lgamma(a) - lgamma(b) + a * log(x) + b * log(1 - x)) / a
    c, d, h = 1.0, 0.0, 1.0
    for i in range(400):
        m = i // 2
        num = 1.0 if i == 0 else (m * (b - m) * x / ((a + 2 * m - 1) * (a + 2 * m)) if i % 2 == 0
                                  else -(a + m) * (a + b + m) * x / ((a + 2 * m) * (a + 2 * m + 1)))
        d = 1 / (1 + num * d)
        c = 1 + num / c
        h *= c * d
        if abs(c * d - 1) < 1e-12:
            break
    return front * (h - 1)


def f_quantile(p, d1, d2):
    low, high = 0.0, 1.0
    for _ in range(100):
        mid = (low + high) / 2
        low, high = (mid, high) if beta_cdf(mid, d1 / 2, d2 / 2) < p else (low, mid)
    return d2 * low / (d1 * (1 - low))


def f_interval(groups):
    """Exact 95% interval of the adjusted share for normal data and equal groups."""
    s = shares(groups)
    n, k = sum(map(len, groups)), len(groups)
    if s[3] == 0:
        return 1.0, 1.0
    f, size = s[2] / s[3], s[4]
    low, high = f / f_quantile(.975, k - 1, n - k), f / f_quantile(.025, k - 1, n - k)
    return (low - 1) / (low + size - 1), (high - 1) / (high + size - 1)


def percentiles(values):
    values = sorted(values)
    return values[int(.025 * len(values))], values[int(.975 * len(values)) - 1]


def draw_interval(groups, rng, draws=DRAWS):
    """Songs drawn again inside each genre; the spread inside genres is scaled by n / (n - 1)."""
    out = []
    for _ in range(draws):
        picked = [rng.choices(g, k=len(g)) for g in groups]
        s = shares(picked)
        if s is None:
            continue
        size, msw = s[4], s[3] * len(groups[0]) / (len(groups[0]) - 1)
        if s[2] + (size - 1) * msw > 0:
            out.append((s[2] - msw) / (s[2] + (size - 1) * msw))
    return percentiles(out)


def ranks(values):
    return [sum(w < v for w in values) + (sum(w == v for w in values) + 1) / 2 for v in values]


def regroup(values, labels):
    return [[v for v, g in zip(values, labels) if g == name] for name in dict.fromkeys(labels)]


def shuffled(table, labels, rng, times=SHUFFLES):
    """p per metric, and how many metrics pass p < 0.05 in shuffled data (all metrics shuffled together)."""
    real = {m: shares(regroup(v, labels))[0] for m, v in table.items()}
    draws = {m: [] for m in table}
    order = list(range(len(labels)))
    for _ in range(times):
        rng.shuffle(order)
        for m, v in table.items():
            draws[m].append(shares(regroup([v[i] for i in order], labels))[0])
    p, passes = {}, [0] * times
    for m in table:
        p[m] = (1 + sum(d >= real[m] - 1e-12 for d in draws[m])) / (times + 1)
        line = sorted(draws[m])[int(.95 * times)]
        for i, d in enumerate(draws[m]):
            passes[i] += d > line + 1e-12
    return p, sorted(passes)


def auc(songs, controls, same):
    """How often a song scores above a control (a tie counts half); same = only pairs of one genre."""
    pairs = [(a > b) + (a == b) / 2 for g, a in songs for h, b in controls if g == h or not same]
    return sum(pairs) / len(pairs)


def plants():
    rng = random.Random(785)
    label = [g for g in range(GENRES) for _ in range(3)]
    near = [shares(regroup([g + rng.gauss(0, .1) for g in label], label)) for _ in range(1000)]
    print("1 genre number + little noise: raw %.3f, adjusted %.3f (means of 1,000)" % tuple(st.mean(s[i] for s in near) for i in (0, 1)))
    line = f_quantile(.95, 7, 16)
    noise = [shares(regroup([rng.gauss(0, 1) for _ in label], label)) for _ in range(5000)]
    print("2 random: raw %.3f (expected 0.304), adjusted %.3f; F above its 5%% line in %.3f of 5,000"
          % (st.mean(s[0] for s in noise), st.mean(s[1] for s in noise), st.mean(s[2] / s[3] > line for s in noise)))
    p, passes = shuffled({i: [rng.gauss(0, 1) for _ in label] for i in range(100)}, label, rng, 1000)
    print("  shuffle test on 100 random metrics: %d with p < 0.05; in shuffled data median %d, 95%% line %d"
          % (sum(v < .05 for v in p.values()), passes[500], passes[950]))
    print("3 song number inside the genre: raw %.3f, adjusted %.3f" % shares([[1, 2, 3]] * GENRES)[:2])
    half = [shares([[m + rng.gauss(0, 1) for _ in range(3)] for m in [rng.gauss(0, 1) for _ in range(GENRES)]]) for _ in range(5000)]
    print("4 half and half: raw %.3f, adjusted %.3f (means of 5,000)" % tuple(st.mean(s[i] for s in half) for i in (0, 1)))
    print("F quantiles 7/16: 0.95 %.3f, 0.975 %.3f (tables 2.657, 3.219)" % (line, f_quantile(.975, 7, 16)))
    for true in (0, .3, .6, .9):
        hit = [0, 0]
        for _ in range(1000):
            data = [[m + rng.gauss(0, (1 - true) ** .5) for _ in range(3)] for m in [rng.gauss(0, true ** .5) for _ in range(GENRES)]]
            for i, (low, high) in enumerate((draw_interval(data, rng, 400), f_interval(data))):
                hit[i] += low <= true <= high
        print("coverage at true share %.1f: songs drawn again %.3f, F interval %.3f (1,000 sets)" % (true, hit[0] / 1000, hit[1] / 1000))
    song, control = [(1, 5)] * 9 + [(0, 0)] * 3, [(1, 5)] * 3 + [(0, 0)] * 9
    print("5a more songs of the high genre: all pairs %.3f, genre fixed %.3f" % (auc(song, control, False), auc(song, control, True)))
    song = [(g, 10 * g + rng.gauss(1, 1)) for g in label]
    control = [(g, 10 * g + rng.gauss(0, 1)) for g in label for _ in range(3)]
    print("5b true difference under large genre steps: all pairs %.3f, genre fixed %.3f" % (auc(song, control, False), auc(song, control, True)))


def load(path):
    return json.loads(Path(path).read_text(encoding="utf-8"))


def metric_sets(rc1, songs):
    """Sets A, B, C as {metric: [one value per song]}; None stays None."""
    e09, e59, e10 = rc1 / "E09-r2/E-09", rc1 / "E59-r2/E-59", rc1 / "E10-r2/E-10"
    call = lambda base, n: load(base / f"recorded/call-{n:04d}.json")["result"]
    seeds, fitness, metrics = load(e09 / "steps.json")["seeds"], {s: [] for s in songs}, {s: [] for s in songs}
    for cell in seeds:
        for row in call(e09, cell["rank_call"])["ranking"]["order"]:
            fitness[row["id"].removesuffix(".mgl")].append(row["score"])
        for s in songs:
            metrics[s].append(call(e09, cell["metrics"][s])["values"])
    a_seeds = {m: [[row[m] for row in metrics[s]] for s in songs] for m in metrics[songs[0]][0]}
    a_seeds["COMPOSITE fitness"] = [fitness[s] for s in songs]
    mean = lambda v: None if any(x is None for x in v) else st.mean(v)
    a = {m: [mean(v) for v in rows] for m, rows in a_seeds.items()}
    b, controls, profiles = {}, [], set()
    steps = load(e59 / "steps.json")
    for item in sorted(steps["items"], key=lambda i: i["unit"]):
        result = call(e59, item["calls"]["analyze"])
        profiles.add(result["composite"]["profile"])
        b.setdefault("COMPOSITE weights, default profile", []).append(result["composite"]["score"])
        for m in result["report"]["metrics"]:
            b.setdefault(m["id"], []).append(None if m.get("unknown") else m["value"])
    for c in steps["controls"]:
        result = call(e59, c["calls"]["analyze"])
        profiles.add(result["composite"]["profile"])
        controls.append((c["set"], c["song"], result["composite"]["score"]))
    start = {s: [] for s in songs}
    for c in load(e10 / "cells.json"):
        if c["arm"] == "start":
            start[c["song"]].append(c["composite"])
    return a, a_seeds, b, {"COMPOSITE weights, genre's own profile": [mean(start[s]) for s in songs]}, controls, profiles


def report(name, table, labels, marked, rng, rows):
    used = {m: v for m, v in table.items() if None not in v and shares(regroup(v, labels)) is not None}
    missing = sorted(m for m, v in table.items() if None in v)
    same = sorted(m for m in table if m not in used and m not in missing)
    print(f"\n## Set {name}: {len(table)} values, {len(used)} counted; without a value in some song: {len(missing)}; the same in all songs: {len(same)}")
    print("  no value in some song:", ", ".join(missing) or "-", "\n  same in all songs:", ", ".join(same) or "-")
    p, passes = shuffled(used, labels, rng)
    thin = [i for i in range(24) if i not in (2, 14)]
    for m, v in used.items():
        s = shares(regroup(v, labels))
        low, high = f_interval(regroup(v, labels))  # the main interval: `plants` shows the other one is too narrow
        drawn = draw_interval(regroup(v, labels), rng)
        r = shares(regroup(ranks(v), labels))
        t = shares(regroup([v[i] for i in thin], [labels[i] for i in thin]))
        rows.append([name, m, *("%.3f" % x for x in (s[0], s[1], low, high, *drawn)), "%.4f" % p[m], "%.3f" % r[1],
                     "" if t is None else "%.3f" % t[1], int(max(v.count(x) for x in v) > 12), int(m in marked)])
        if m.startswith("COMPOSITE"):
            print("  %s: raw %.3f, adjusted %.3f [%.3f, %.3f] (songs drawn again: [%.3f, %.3f]), p %.4f, ranks %.3f, without two related songs %.3f"
                  % (m, *s[:2], low, high, *drawn, p[m], r[1], t[1]))
    for title, keep in (("all metrics", lambda m: True), ("marked by E64", lambda m: m in marked), ("not marked", lambda m: m not in marked)):
        adj = sorted(shares(regroup(v, labels))[1] for m, v in used.items() if keep(m) and not m.startswith("COMPOSITE"))
        if adj:
            raw = [shares(regroup(v, labels))[0] for m, v in used.items() if keep(m) and not m.startswith("COMPOSITE")]
            hits = sum(p[m] < .05 for m in used if keep(m) and not m.startswith("COMPOSITE"))
            print("  %s: %d; adjusted share median %.3f, 0.75 or more in %d, 0.5 or more in %d, 0 or less in %d; raw median %.3f; p < 0.05 in %d"
                  % (title, len(adj), st.median(adj), sum(x >= .75 for x in adj), sum(x >= .5 for x in adj), sum(x <= 0 for x in adj), st.median(raw), hits))
    print("  metrics passing p < 0.05 in shuffled data: median %d, 95%% line %d, most %d" % (passes[len(passes) // 2], passes[int(.95 * len(passes))], passes[-1]))


def real(out, repo):
    rng = random.Random(20261223)
    songs = [f"main-{i:02d}" for i in range(1, 25)]
    labels = [load(repo / f"tests/fixtures/r6/main/sidecars/{s}.targets.json")["hints"]["genre"] for s in songs]
    text = (repo / "docs/lab/paper/technical-report.md").read_text(encoding="utf-8")
    block = text[text.index("*E64, metrics marked invalid until fixed (39).*"):].split("\n\n")[0]
    a, a_seeds, b, c, controls, profiles = metric_sets(out / "rc1/offline", songs)
    marked = {m for m in a if f"`{m}`" in block}
    print("genres:", dict.fromkeys(labels), "\nmarked metrics found in the report:", len(marked), "\nprofiles in E59:", profiles)
    rows = []
    for name, table in (("A", a), ("B", b), ("C", c)):
        report(name, table, labels, marked, rng, rows)
    with open(Path(__file__).with_name("shares.csv"), "w", newline="\n", encoding="utf-8") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow("set,metric,raw_share,adjusted_share,low,high,drawn_low,drawn_high,p_shuffle,adjusted_on_ranks,adjusted_without_two,over_half_same,marked_by_E64".split(","))
        w.writerows(sorted(rows))
    print("\n## Fitness composite: genre, song inside genre, seed")
    cells = a_seeds["COMPOSITE fitness"]
    n = len(cells[0])
    seed = st.mean(st.variance(v) for v in cells)
    means = regroup([st.mean(v) for v in cells], labels)
    s = shares(means)
    song = max(0, s[3] - seed / n)
    genre = max(0, (s[2] - s[3]) / 3)
    total = seed + song + genre
    print("  genre %.4f, song inside genre %.4f, seed %.4f of the variance" % (genre / total, song / total, seed / total))
    print("  share between songs, all songs %.4f; inside one genre %.4f" % ((genre + song) / total, song / (song + seed)))
    print("\n## E59: how often a song scores above a control")
    genre_of = dict(zip(songs, labels))
    score = dict(zip(songs, b["COMPOSITE weights, default profile"]))
    for kind in ("random", "chord", "arpeggio"):
        mine = [(s, x) for k, s, x in controls if k == kind]
        songs_of, controls_of = [(genre_of[s], score[s]) for s in songs], [(genre_of[s], x) for s, x in mine]
        both = [auc(songs_of, controls_of, same) for same in (False, True)]
        draws = [[], []]
        names = list(dict.fromkeys(labels))
        for _ in range(DRAWS):
            left, right = [], []
            for i, g in enumerate(rng.choices(names, k=len(names))):
                for s in rng.choices([s for s in songs if genre_of[s] == g], k=3):
                    left.append((i, score[s]))
                    right += [(i, x) for t, x in mine if t == s]
            for i, same in enumerate((False, True)):
                draws[i].append(auc(left, right, same))
        print("  %s (%d controls): all pairs %.3f [%.3f, %.3f]; genre fixed %.3f [%.3f, %.3f]" % (kind, len(mine), both[0], *percentiles(draws[0]), both[1], *percentiles(draws[1])))
        if kind == "random":
            print("   per genre:", ", ".join("%s %.2f" % (g, auc([x for x in songs_of if x[0] == g], [x for x in controls_of if x[0] == g], True)) for g in names))
    files = {}
    with open(out / "rc1/exec2-folders/E-65/20261210T183610Z/songs/index.csv", newline="", encoding="utf-8") as f:
        for row in csv.DictReader(f):
            if row["kind"] == "midi":
                files.setdefault(row["unit"][:7], []).append(row["sha256"])
    print("\n## E65: MIDI files per song and how many differ:", sorted({(len(v), len(set(v))) for v in files.values()}))


if __name__ == "__main__":
    if sys.argv[1:] == ["plants"]:
        plants()
    else:
        real(Path(sys.argv[2]), Path(sys.argv[3]))
