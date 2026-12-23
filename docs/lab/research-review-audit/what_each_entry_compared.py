"""What did each recorded offline experiment really compare? (reads only)

    python -X utf8 -I what_each_entry_compared.py [--root FOLDER] [--entry E42] [--calls]

FOLDER holds the runs of record (default: the private run repository). Prints one table row per entry: units planned,
units with a value, and the reasons of the rest. "Planned" is the registered number (experiments.md section 5.2).
Then every recorded call is opened: a call that ended with exit 0 but holds a refusal in a part of its answer is
listed ("hidden"). Request logs, prompts and replies are never opened. E43 and E63 are left out. --calls lists each hidden refusal.
"""
import argparse, collections, json, os, re
from concurrent.futures import ProcessPoolExecutor

ap = argparse.ArgumentParser()
ap.add_argument("--root", default="C:/GIT/MidiGenesis-out/rc1/offline")
ap.add_argument("--entry")
ap.add_argument("--calls", action="store_true")
ARGS = ap.parse_args()
ENTRIES = "E01 E02 E03 E04 E05 E06 E07 E08 E09 E10 E11 E13 E14 E15 E17 E29 E31 E32 E34 E35 E36 E39 E41 E42 E44 E46 " \
          "E47 E48 E49 E50 E52 E56 E57 E58 E59 E60 E64 E65".split()
RUN = {"E15": "E15-r4", "E39": "E39-r3"}  # every other run of record is Exx-r2
BAD_WORDS = {"refused", "failed", "error", "not_run", "skipped", "undetermined", "stage_failed", "incomplete",
             "not_applicable", "not_measured", "not_estimable", "unavailable", "timeout", "no_eligible_window"}
Count = collections.Counter


def folder(e):
    return f"{ARGS.root}/{RUN.get(e, e + '-r2')}" + ("" if e == "E39" else f"/E-{e[1:]}")


def load(e, name):
    with open(f"{folder(e)}/{name}", encoding="utf8") as f:
        return json.load(f)


def rows(x):
    """The list of units in a unit file (some files hold the list under a key)."""
    return x if isinstance(x, list) else max((v for v in x.values() if isinstance(v, list)), key=len)


def states(e):
    """Units and their status as the result file lists them."""
    c = Count(str(x.get("status")) for x in load(e, "result.json")["coverage"])
    return sum(c.values()), c


def simple(e, good, note=""):
    n, c = states(e)
    ok = sum(c[g] for g in good)
    return n, ok, {k: v for k, v in c.items() if k not in good}, note


def absent(e):
    return 14, 0, {"recorded source not in the checkout": sum(x.get("present") is False for x in load(e, "result.json")["coverage"])}, "whole entry"


def e02():
    s = load("E02", "result.json")["coverage"]
    return 24, s[0]["paired"], {}, f"{sum(x.get('status') == 'not_estimable' for x in s)} further strata not estimable (sources absent)"


def e03():
    u = load("E03", "per-song.json")["units"]
    bad = [x for x in u if x["undefined"]]
    added = Count(x["param"] for x in u if x["probe"])
    return 24 * 5, len(u) - len(bad), {"no change measured: " + ", ".join(f"{x['param']} {x['song']}" for x in bad): len(bad)}, \
        "measured on an added test track: " + ", ".join(f"{k} {v} songs" for k, v in added.items())


def e04():
    r = load("E04", "result.json")
    return 672, r["primary"]["cases"], {"planting refused (ornament level 4)": len(r["secondary"]["refused_plantings"])}, ""


def e05():
    i, r = load("E05", "items.json"), load("E05", "result.json")["secondary"]
    return 900, sum(bool(x["lint"]) for x in rows(i)), {}, f"{len(r['internal_rejects'])} refusals were internal errors, all of one class"


def e08():
    m = load("E08", "result.json")["secondary"]["missed_kills"]
    return m["n"], m["n"] - m["k"], {"the operation finished before the kill": m["k"]}, ""


def e09():
    m = {x["id"]: x for x in load("E09", "per-metric.json")["metrics"]}["interval.gap_fill"]
    return 480, m["known"], {"interval.gap_fill unknown, score from three metrics": 480 - m["known"]}, f"{24 - m['briefs_used']} of 24 briefs"


def e11():
    c, short, notbest = Count(), 0, 0
    for p in load("E11", "steps.json")["pools"]:
        order = {k: load("E11", f"recorded/call-{n:04d}.json")["result"]["ranking"]["order"] for k, n in p["rank_calls"].items()}
        v = [x["values"] for x in order["pareto"]]
        vary = [i for i in range(4) if len({x[i] for x in v}) > 1]
        short += any(x[i] is None for x in v for i in range(4))
        c[min(len(vary), 2)] += 1
        if len(vary) == 1:
            notbest += order["chebyshev"][0]["values"][vary[0]] != max(x[vary[0]] for x in v)
    return 48, c[2], {"all 32 candidates score the same": c[0], "only one of the four metrics varies": c[1]}, \
        f"{short} pools lack interval.gap_fill; in {notbest} pools with one varying metric chebyshev did not pick its best value"


def e17():
    d = load("E17", "result.json")["defined_only"]
    return 24, d["n_units"], {"no section end with a cadence that can be judged (counts as 0)": len(d["dropped"])}, ""


def e32():
    return 240, 0, {"analysis stopped (no result)": 240}, "whole entry"


def e34():
    p = load("E34", "result.json")["primary"]
    return 240, p["n"] - len(p["missing"]) - len(p["undelivered"]), {}, ""


def e35():
    c = Count(x["status"] for x in load("E35", "result.json")["coverage"])
    return sum(c.values()), c["fuzzed"], {k: v for k, v in c.items() if k != "fuzzed"}, ""


def e36():
    r = load("E36", "result.json")
    s = Count(x["status"] for x in r["secondary"]["roles"])
    n = r["primary"]["n_cases"]
    return 200, n, {"script not run for that role": 200 - n}, f"{s['not_applicable']} of 20 roles have no tools; roles that only analyse get one script"


def e39():
    r = load("E39", "result.json")
    with_share = sum(x["share"] is not None for x in r["primary"]["per"])
    return 17, with_share, {"not representable or no result": 17 - len(r["primary"]["per"]), "estimate is zero, no sign": len(r["primary"]["per"]) - with_share}, ""


def e41():
    p = load("E41", "result.json")["primary"]
    u = Count(x["relation"] for x in rows(load("E41", "pairs.json")) if x["state"] == "unchecked")
    with open(folder("E41") + "/deviations.md", encoding="utf8") as f:
        note = f.read()
    m = Count(x["metric"] for x in rows(load("E41", "pairs.json")) if x["state"] == "unchecked" and x["relation"] != "section_reorder")
    return p["declared"], p["held"] + p["violated"], {"section_reorder, no case could be made": u["section_reorder"],
        "metric without a value on any case": sum(m.values())}, f"{len(m)} such metrics" + ("; the planned part on 24 songs x 3 seeds was not run" if "song arm (24 R6-004 songs x 3 seeds) is not run" in note else "")


def e44():
    r = rows(load("E44", "realisations.json"))
    return 480, len(r), {}, f"no result; in {sum(x['counts']['fallback'] > 0 for x in r)} of 480 an engine refused and another one played"


def e46():
    s = [x for n in (1, 2) for c in load("E46", f"bench-census-{n}.json")["cells"] for x in c["stages"].values()]
    bad = Count(x["error"] for x in s if x.get("error"))
    return len(s), len(s) - sum(bad.values()), dict(bad), "two censuses; all at 16 tracks"


def e47():
    c = load("E47", "result.json")["coverage"]
    r = Count()
    for x in c:
        r.update(x["skip_reasons"])
    return sum(x["pairs"] for x in c), sum(x["pairs"] - x["skipped"] for x in c), dict(r), ", ".join(x["unit"] for x in c if x["skipped"])


def e48():
    n = sum(load("E48", x)["result"]["report"]["truncated"] for x in CALLS["E48"].get("critique run", []))
    return 600, len(rows(load("E48", "statement-verdicts.json"))), {}, f"second part: {n} of 24 critic reports were cut off"


def e49():
    a = load("E49", "result.json")["secondary"]["arms"]
    g, b, u = a["grammar"], a["bytes"], a["uniform"]
    return 80000, g["cases"] + b["cases"] + u["cases"], {"wrong documents never made": 20000 - g["invalid"], "right documents short": 20000 - g["valid"]}, \
        f"valid {g['valid']}, invalid {g['invalid']}, bytes {b['cases']}, uniform {u['cases']} ({u['invalid']} invalid)"


def e50():
    r = load("E50", "result.json")["secondary"]
    d, n = r["dropped"], Count(x["items"] for x in rows(load("E50", "per-code.json")))
    return 25 * sum(n.values()), r["items"], {"the song version did not raise the error code": sum(d.values())}, f"{len(d)} codes hit; {n[1]} of {sum(n.values())} codes rest on one item"


def e52():
    with open(f"{folder('E52')}/per-passage.jsonl", encoding="utf8") as f:
        n = sum(1 for _ in f)
    return 4320 + 720, n, {"tritone case not run": 5040 - n}, "no result (method refused)"


def e59():
    n, c = states("E59")
    x = Count(len(load("E59", k)["result"]["composite"]["excluded"]) for k in CALLS["E59"].get("analyze", []))
    return n, c["observed"], {}, "metrics left out of the composite: " + ", ".join(f"{k} on {v} items" for k, v in sorted(x.items()))


def e64():
    blank, never, songs = Count(), 0, load("E64", "steps.json")["songs"]
    for s in songs:
        for m in load("E64", f"recorded/call-{s['calls']['analyze_plan']:04d}.json")["result"]["report"]["metrics"]:
            blank[m["id"]] += m["value"] is None
    return 24 * len(blank), 24 * len(blank) - sum(blank.values()), {"metric without a value on that song": sum(blank.values())}, \
        f"{sum(v == 24 for v in blank.values())} of {len(blank)} metrics has no value on any song; {sum(v > 0 for v in blank.values())} lack one on some song"


UNITS = {"E01": lambda: simple("E01", ["observed"]), "E02": e02, "E03": e03, "E04": e04, "E05": e05,
         "E06": lambda: simple("E06", ["observed"]), "E07": lambda: simple("E07", ["observed"], "recorded plans not estimable"),
         "E08": e08, "E09": e09, "E10": lambda: (288, sum(x["status"] == "observed" for x in rows(load("E10", "cells.json"))), {}, ""),
         "E11": e11, "E13": lambda: absent("E13"), "E14": lambda: simple("E14", ["observed"], "whole entry"), "E17": e17,
         "E15": lambda: (24, 0, {"result never written (archive too large)": 24}, "whole entry"),
         "E29": lambda: simple("E29", ["ok"], f"{load('E29', 'result.json')['primary']['census_k']} of 24 briefs differ between arms"),
         "E31": lambda: (216, 0, {"no command measures album links": 216}, "whole entry; 216 cells made"), "E32": e32, "E34": e34, "E35": e35,
         "E36": e36, "E39": e39, "E41": e41, "E42": lambda: simple("E42", ["observed"]), "E44": e44, "E46": e46, "E47": e47, "E48": e48,
         "E49": e49, "E50": e50, "E52": e52, "E56": lambda: absent("E56"), "E57": lambda: absent("E57"), "E58": lambda: absent("E58"),
         "E59": e59, "E60": lambda: simple("E60", ["observed"]), "E64": e64,
         "E65": lambda: simple("E65", ["observed"], "in 1,268 cells the plan's own sections stayed (stated)")}


def refusals(x, path=""):
    """Every part of an answer that is an error or carries a word for 'no value'."""
    if isinstance(x, dict):
        if x.get("reason") and "pass" in x and x["pass"] is None:
            yield path + ".pass", "no verdict: " + str(x["reason"])
        for k, v in x.items():
            here = f"{path}.{k}"
            if k == "error" and v:
                yield here, v.get("code", "?") if isinstance(v, dict) else str(v)
            elif k in ("status", "outcome", "state") and isinstance(v, str) and v in BAD_WORDS:
                yield here, v
            else:
                yield from refusals(v, here)
    elif isinstance(x, list):
        for v in x:
            yield from refusals(v, path + "[]")


def calls(e):
    """(number of calls, file names per command, hidden refusals, outright failures, not readable)."""
    base, names, hidden, failed, bad, ends = f"{folder(e)}/recorded", collections.defaultdict(list), [], Count(), Count(), {}
    if not os.path.isdir(base):
        return e, 0, {}, [], {}, {"no recorded calls": 1}
    with open(base + "/index.jsonl", encoding="utf8") as f:
        for line in f:
            r = json.loads(line)
            ends[os.path.basename(r["path"])] = r["exit"]
    for name in sorted(os.listdir(base)):
        if not re.fullmatch(r"call-\d+\.json", name):
            continue
        if ends.get(name) != 0:
            failed[f"exit {ends.get(name)}"] += 1
            continue
        try:
            with open(f"{base}/{name}", encoding="utf8") as f:
                o = json.load(f)
        except ValueError:
            bad["not readable"] += 1
            continue
        names[o["command"]].append("recorded/" + name)
        found = Count() if o["command"] in ("help", "metrics card") else Count(refusals(o.get("result")))
        hidden += [(name, o["command"], where, what, n) for (where, what), n in found.items()]
    return e, len(ends), dict(names), hidden, dict(failed), dict(bad)


CALLS = {}
if __name__ == "__main__":
    want = [ARGS.entry] if ARGS.entry else ENTRIES
    with ProcessPoolExecutor(4) as pool:
        scans = list(pool.map(calls, want))
    print("| Entry | Planned | With a value | Missing | Reasons (count) | Also |\n|---|---|---|---|---|---|")
    for e, *_ , in scans:
        CALLS[e] = next(s[2] for s in scans if s[0] == e)
        if e not in UNITS:
            continue
        try:
            n, ok, why, also = UNITS[e]()
        except (OSError, KeyError) as x:
            print(f"| {e} | - | - | - | not checked: {type(x).__name__} {x} | |")
            continue
        why = "; ".join(f"{k} ({v:,})" for k, v in why.items() if v) or "-"
        print(f"| {e} | {n:,} | {ok:,} | {100 * (n - ok) / n:.1f}% | {why} | {also or '-'} |")
    print("\nRefusals inside calls with exit 0:")
    for e, n, _, hidden, failed, bad in scans:
        by = collections.defaultdict(set)
        for name, cmd, where, what, _ in hidden:
            by[(cmd, where, what)].add(name)
        print(f"{e}: {n} calls, other exits {failed or 0}{', ' + str(bad) if bad else ''}; hidden in {len({h[0] for h in hidden})} calls")
        for (cmd, where, what), files in sorted(by.items(), key=lambda z: -len(z[1])):
            print(f"    {len(files):5d}  {cmd}: {where} = {what}" + (f"  {sorted(files)}" if ARGS.calls else ""))
