"""R87: in how many units of each recorded entry could the result have come out otherwise?

Reads the recorded offline runs (read only) and prints exploratory counts. It computes no registered outcome again.
The six "would it fail" tests change a copy of the recorded data in memory and apply the registered rule to it.
Usage: python -I -X utf8 could-it-have-come-out-otherwise.py [folder with the runs]
"""
import collections
import hashlib
import importlib.util
import json
import pathlib
import sys

ROOT = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else "C:/GIT/MidiGenesis-out/rc1/offline")
REPO = pathlib.Path(__file__).resolve().parents[3]
spec = importlib.util.spec_from_file_location("stats", REPO / "scripts/experiments/stats.py")
stats = importlib.util.module_from_spec(spec)
sys.modules["stats"] = stats
spec.loader.exec_module(stats)


def folder(entry):
    return ROOT / f"{entry}-r2" / f"E-{entry[1:]}"


def load(entry, name):
    return json.loads((folder(entry) / name).read_text(encoding="utf-8"))


def call(entry, number):
    for width in (4, 5):
        path = folder(entry) / "recorded" / f"call-{number:0{width}d}.json"
        if path.exists():
            return json.loads(path.read_text(encoding="utf-8"))
    raise FileNotFoundError(f"{entry} call {number}")


def rows(data):  # the one list inside a result file
    return data if isinstance(data, list) else next(v for v in data.values() if isinstance(v, list))


def group(items, *names):
    out = collections.defaultdict(list)
    for item in items:
        out[tuple(item[n] for n in names)].append(item)
    return out


def e02():
    print("== E02")
    by = group(load("E02", "realisations.json"), "arm", "unit")
    songs = sorted({unit for _, unit in by})
    score = {arm: {u: by[arm, u][0]["score"] for u in songs} for arm in ("full", "flat", "theme", "register")}
    same = sum(len({(str(r["boundaries"]), str(r["labels"]), r["score"]) for r in runs}) == 1 for runs in by.values())
    print("arm x song cells where all five seeds give the same segments and score:", same, "of", len(by))
    print("flat songs with one segment only:", sum(len(by["flat", u][0]["boundaries"]) == 1 for u in songs))
    print("full songs above 0:", sum(score["full"][u] > 0 for u in songs))
    print("full songs with one segment only:", sum(len(by["full", u][0]["boundaries"]) == 1 for u in songs))
    print("register arm: songs with the same score as full:", sum(score["register"][u] == score["full"][u] for u in songs),
          "| same segments too:", sum(by["register", u][0]["boundaries"] == by["full", u][0]["boundaries"]
                                     and by["register", u][0]["labels"] == by["full", u][0]["labels"] for u in songs))
    print("theme arm: songs with the same score as full:", sum(score["theme"][u] == score["full"][u] for u in songs))
    diffs = [score["full"][u] - score["flat"][u] for u in songs]
    above = [i for i, d in enumerate(diffs) if d > 0]
    # the other 16 p values of the 17 tests that enter the correction (technical-report.md, section 7.2a)
    rest = [0.0, 1.9e-14, 4.3e-14, 4.3e-5, 0.00014, 0.00057, 0.0416, 0.125] + [1.0] * 8
    for keep in (14, 8, 7, 5, 4):
        changed = [d if i in above[:keep] else 0.0 for i, d in enumerate(diffs)]
        p = stats.wilcoxon_signed_rank(changed)["p_greater"]
        ranked = sorted([*rest, p])
        holm = max(min(1.0, (17 - i) * q) for i, q in enumerate(ranked[:ranked.index(p) + 1]))
        print(f"  changed copy: only {keep} songs above 0 -> p {p:.5f} (its own family), {holm:.5f} (across 17 tests)")


def e04():
    print("== E04")
    cases = [c for c in load("E04", "cases.json")["cases"] if c.get("motif")]
    full = collections.Counter(c["transform"] for c in cases if c["motif"]["score"] == 1.0)
    print("cases:", len(cases), "| with a score of exactly 1.0, by change:", dict(full))
    print("cases of the six changes other than fragment below 1.0:",
          sum(c["motif"]["score"] < 1 and c["transform"] != "fragment" for c in cases))
    songs = sorted({c["song"] for c in cases})
    for missed in ([], ["inner_voice"], ["inner_voice", "augment"]):
        clusters = [[0.0 if c["transform"] in missed else 1.0 for c in cases if c["song"] == s] for s in songs]
        mean = sum(sum(v) / len(v) for v in clusters) / len(clusters)
        t = stats.cluster_mean_t(clusters, mu=0.8)
        print(f"  changed copy: missed changes {missed} -> mean recall {mean:.3f}, p {t['p_greater']}")
    other = [[float(c["development"]["flag"]) for c in cases if c["song"] == s and c.get("development")] for s in songs]
    print("  the second detector, which finds no inner-voice copy: found", int(sum(map(sum, other))), "of", sum(map(len, other)),
          "| mean recall", round(sum(sum(v) / len(v) for v in other) / len(other), 3),
          "| p by the same rule", stats.cluster_mean_t(other, mu=0.8)["p_greater"])


def e05():
    print("== E05")
    items = [i for i in rows(load("E05", "items.json")) if i["label"] == "invalid"]
    print("invalid items:", len(items), "| different texts:", len({i["sha256"] for i in items}),
          "| classes:", len({i["class"] for i in items}))
    print("different texts by class:", {c: len({i["sha256"] for i in items if i["class"] == c})
                                       for c in sorted({i["class"] for i in items})})
    limit = max(k for k in range(600) if stats.binomial_exact(k, 600, 0.05)["p_less"] < 0.05)
    print("most false passes that still meet p < 0.05:", limit)
    for k in (33, 50):
        print(f"  changed copy: {k} false passes -> p {stats.binomial_exact(k, 600, 0.05)['p_less']:.3f}")


def e06():
    print("== E06")
    near = [r for r in rows(load("E06", "cases-result.json")) if r["condition"] == "adjacent" and r["locks"] == "on"]
    print("edits beside a lock:", len(near), dict(collections.Counter(r["kind"] for r in near)))
    print("different (song, lock, note, kind):", len({(r["song"], str(r["lock"]), r["note"], r["kind"]) for r in near}))
    limit = max(k for k in range(300) if stats.binomial_exact(k, 300, 0.10)["p_less"] < 0.05)
    print("most refusals that still meet p < 0.05:", limit)
    k = sum(r["kind"] == "before_touch" for r in near)
    print(f"  changed copy: all {k} edits that end where the lock starts are refused -> "
          f"p {stats.binomial_exact(k, 300, 0.10)['p_less']:.3f}")


def e08():
    print("== E08")
    calls = {h["id"]: h["calls"] for h in load("E08", "steps.json")["histories"]}
    fresh, old = collections.defaultdict(list), collections.defaultdict(list)
    for h in load("E08", "histories.json")["histories"]:
        if not h["stop"]["killed"]:
            continue
        number = [c for c in calls[h["id"]] if c["role"] == "head"][-1]["call"]
        revision = call("E08", number)["result"]["revision"]
        revision = revision if isinstance(revision, str) else revision.get("id") or revision.get("revision")
        known = {a["revision"] for a in h["accepted"]}
        (old if revision in known else fresh)[h["stop"]["op"]].append(h["stop"]["moment_s"])
    print("killed:", sum(map(len, fresh.values())) + sum(map(len, old.values())),
          "| new version already there:", sum(map(len, fresh.values())), "| old version:", sum(map(len, old.values())))
    first = {op: min(times) for op, times in fresh.items()}
    print("earliest kill with the new version there, ms:", {op: round(1000 * t, 1) for op, t in first.items()})
    early = sum(t < first[op] for op, times in old.items() for t in times)
    print("old version, killed before that moment:", early, "| later:", sum(map(len, old.values())) - early)
    everything = sorted(t for times in [*fresh.values(), *old.values()] for t in times)
    print("kills before the earliest new version of any kind:", sum(t < min(first.values()) for t in everything))
    print("  changed copy: one lost version -> loss_count 1, the rule asks for 0: fails")


def e47():
    print("== E47")
    pairs, songs = [], collections.defaultdict(list)
    for song in load("E47", "steps.json")["songs"]:
        for p in call("E47", song["call"])["result"]["pairs"]:
            if p["status"] == "scored":
                p["song"] = song["song"]
                pairs.append(p)
                songs[song["song"]].append(p["arms"]["critic@0.15"])
    print("class: pairs, named, named before the fault too, newly named, no finding (0 against 0), "
          "random locator sure to hit (1 against 1), mean named minus random")
    for name in [*sorted({p["class"] for p in pairs}), "all"]:
        arm = [p["arms"]["critic@0.15"] for p in pairs if name in ("all", p["class"])]
        print(f"  {name}:", len(arm), sum(a["mentioned"] for a in arm), sum(a["mentioned"] and a["persisted"] for a in arm),
              sum(a["mentioned"] and not a["persisted"] for a in arm), sum(a["findings_counted"] == 0 for a in arm),
              sum(a["baseline"] == 1 and a["mentioned"] for a in arm),
              round(sum(a["mentioned"] - a["baseline"] for a in arm) / len(arm), 3))
    moves = [e["to"] - e["from"] for p in pairs if p["class"] == "register_collision" for e in p["label"]["edits"]]
    print("register collision: moved notes", len(moves), "| moved by whole octaves only:", sum(m % 12 == 0 for m in moves))
    sizes = group([p for p in pairs if p["class"] == "register_collision"], "song")
    print("register collision: songs with the same number of findings at both sizes:",
          sum(len({p["arms"]["critic@0.15"]["findings_counted"] for p in v}) == 1 for v in sizes.values()), "of", len(sizes))
    for name, key in (("as recorded", "mentioned"), ("changed copy: the critic names only what it named before the fault",
                                                     "persisted")):
        diffs = [sum(a[key] - a["baseline"] for a in v) / len(v) for v in songs.values()]
        t = stats.wilcoxon_signed_rank(diffs)
        print(f"  {name} -> mean {sum(diffs) / len(diffs):.3f}, p {t['p_greater']:.6f}")
    more = [sum(a["mentioned"] for a in v) - sum(a["persisted"] for a in v) for v in songs.values()]
    print("  songs where more, equal, fewer places are named after the fault than before:",
          sum(m > 0 for m in more), sum(m == 0 for m in more), sum(m < 0 for m in more))


def e10():
    print("== E10")
    cells = {(c["arm"], c["song"], c["seed"]): c for c in rows(load("E10", "cells.json"))}
    units = sorted({k[1:] for k in cells})
    print("guard on and off give the same composite and the same checks:",
          sum(all(cells["guarded", *u][f] == cells["unguarded", *u][f] for f in ("composite", "passes")) for u in units),
          "of", len(units))
    midi = {}
    for path in (folder("E10") / "runs").rglob("*.mid"):
        if "holdout" not in str(path).lower():
            part = path.relative_to(folder("E10") / "runs").parts
            midi[part[0], part[1:]] = hashlib.sha256(path.read_bytes()).hexdigest()
    both = [k for k in midi if k[0] == "guarded" and ("unguarded", k[1]) in midi]
    print("song files of the two arms that are the same bytes:", sum(midi[k] == midi["unguarded", k[1]] for k in both),
          "of", len(both))
    seen = collections.defaultdict(set)
    for arm, a in load("E10", "steps.json")["arms"].items():
        for cell, number in a["cells"].items():
            result = call("E10", number)["result"]
            for side in ("plan_vs_brief", "score_vs_plan"):
                for field, v in result[side].items():
                    if isinstance(v, dict) and "pass" in v:
                        seen[f"{side}.{field}", cell].add(v["pass"])
    fields = sorted({f for f, _ in seen})
    print("cells where a check differs between the arms:", {f: sum(len(v) > 1 for (g, _), v in seen.items() if g == f)
                                                          for f in fields})


def e03():
    print("== E03")
    units = load("E03", "per-song.json")["units"]
    metre, curves = {}, collections.defaultdict(list)
    for song in load("E03", "steps.json")["songs"]:
        for g in song["grid"]:
            if g["param"] != "swing":
                continue
            for c in g["cells"]:
                r = call("E03", c["dump"])["result"]
                index = next(i for i, t in enumerate(r["tracks"]) if t["name"] == "E03_SWING")
                late = [n[1] % r["ppq"] / r["ppq"] for n in r["notes"] if n[0] == index and n[1] % r["ppq"]]
                curves[song["song"]].append(round(sum(late) / len(late), 9) if late else None)
                metre[song["song"]] = next(e[2:4] for t in r["tracks"] for e in t["events"] if e[1] == "metre")
    print("songs:", len(curves), "| different swing curves (measured value at each setting and seed):",
          len({str(v) for v in curves.values()}))
    level = {s: tuple(v[i] for i in range(0, len(v), 3)) for s, v in curves.items()}
    print("different curves at the first seed:", collections.Counter(str(v) for v in level.values()).most_common(4))
    print("swing rho values:", collections.Counter(u["rho"] for u in units if u["param"] == "swing"))


def e59():
    print("== E59")
    for kind, v in group(load("E59", "controls.json")["controls"], "kind").items():
        print(f"  {kind[0]}: {len(v)} controls, {len({c['sha256'] for c in v})} different files")


def e50():
    print("== E50 (control)")
    codes = {r["code"]: r for r in rows(load("E50", "per-code.json"))}
    usable = set()
    for path in (folder("E50") / "recorded").glob("call-*.json"):
        c = json.loads(path.read_text(encoding="utf-8"))
        sent = (c.get("result") or {}).get("sent") or {}
        if c.get("command") == "mgl repair" and "hint" in sent and "fixes" not in sent \
                and sent["hint"].startswith("did you mean "):
            usable.add(sent["code"])
    print("codes:", len(codes), "| could change:", len(usable), "| changed:", sum(r["B"] != r["C"] for r in codes.values()))


def e11():
    print("== E11 (control)")
    pools = load("E11", "result.json")["secondary"]["by_pool"]
    print("pools:", len(pools), "| all four rankers have the same pass value:",
          sum(len(set(p["top_pass"].values())) == 1 for p in pools))
    listed = load("E11", "steps.json")["pools"]
    print("adherence calls per pool:", {len([k for k in p if k == "adherence_call"]) for p in listed},
          "(one pass value, given to all four rankers: e11.cpp, censusPool)")


def e44():
    print("== E44")
    runs = group(load("E44", "realisations.json"), "unit", "seed")
    print("song x seed cells:", len(runs), "| cells where two engine families gave the same notes:",
          sum(len({r["notes_sha256"] for r in v}) < len(v) for v in runs.values()))
    songs = group(load("E44", "realisations.json"), "unit")
    print("songs with fewer than 20 different versions:",
          {k[0]: len({r["notes_sha256"] for r in v}) for k, v in songs.items() if len({r["notes_sha256"] for r in v}) < 20})


for step in (e50, e11, e44, e02, e04, e05, e06, e08, e47, e10, e03, e59):
    try:
        step()
    except Exception as error:  # one entry's layout must not hide the others
        print("  FAILED:", type(error).__name__, error)
