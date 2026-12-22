"""Small exploratory tables for the RP-314..318 results review. Python standard library only; reads, never writes.

  python -I rp314_318_results.py C:/GIT/MidiGenesis-out     (run from the repository root)

It reads recorded offline results only: E47, E07, E09, E17 and E44 under rc1/offline. No model reply, no paid run.
Parts: 1 critic mention and stop (E47), 2 export drop items (E07), 3 plan and seed shares (E09, E17, E44).
"""
import hashlib
import json
import re
import sys
from collections import Counter, defaultdict
from pathlib import Path
from statistics import mean, median, pstdev

RUNS = Path(sys.argv[1]) / "rc1" / "offline"
SEEDS = range(20261203, 20261208)
SONGS = [f"main-{i:02d}" for i in range(1, 25)]


def folder(entry):
    return RUNS / f"{entry}-r2" / f"E-{entry[1:]}"


def load(entry, name):
    return json.loads((folder(entry) / name).read_text(encoding="utf-8"))


def reply(entry, number):
    return load(entry, f"recorded/call-{number:04d}.json")["result"]


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def pct(x):
    return f"{100 * x:.1f}%"


# ---- 1. E47: does the critic mention the planted place, and does it stop once the fault is gone? ----

def critic():
    print("## 1. E47 critic, planted place mentioned with the fault / still mentioned without it")
    print("persisted = the same place is also flagged in the original song; stop rate = share of mentioned pairs not persisted")
    pairs = [p for call in load("E47", "steps.json")["songs"] for p in reply("E47", call["call"])["pairs"]]
    print("pairs", len(pairs), "scored", sum(p["status"] == "scored" for p in pairs))
    for arm in ("critic@0.10", "critic@0.15", "critic@0.25", "guard", "diagnose", "mock"):
        table = defaultdict(Counter)
        for p in pairs:
            a = p["arms"].get(arm) if p["status"] == "scored" else None
            if not a or a["status"] != "scored":
                continue
            for key in ("all", p["class"]):
                table[key].update(n=1, mentioned=a["mentioned"], kept=a["mentioned"] and a["persisted"],
                                  kept_unmentioned=(not a["mentioned"]) and a["persisted"])
        for key in (sorted(table) if arm == "critic@0.15" else ["all"]):
            c = table[key]
            stopped = c["mentioned"] - c["kept"]
            print(f"{arm:12} {key:22} n {c['n']:3} mentioned {c['mentioned']:3} ({pct(c['mentioned'] / c['n'])}) "
                  f"stopped {stopped:3} ({pct(stopped / c['mentioned'])}) "
                  f"persisted-but-not-mentioned {c['kept_unmentioned']}")


# ---- 2. E07: what the export reports listed, beside what the two comparison methods saw ----

def export():
    print("\n## 2. E07 export")
    units = load("E07", "units.json")
    print("units", len(units), "notes", sum(u["notes_a"] for u in units), "drop-report items",
          sum(u["drop_items"] for u in units), "units with items", sum(u["drop_items"] > 0 for u in units))
    print("differences seen: exact method", sum(u["lost"] + u["added"] + len(u["diffs"]) for u in units),
          "| onset/pitch F1 method", sum(u["f1"]["fn"] + u["f1"]["fp"] for u in units),
          "| matched to a drop item", sum(len(u["reported"]) for u in units))
    for kind in ("engine_fixture", "r6_song"):
        rows = [u for u in units if u["kind"] == kind]
        print(kind, len(rows), "items", sum(u["drop_items"] for u in rows))
    same = differ = 0
    for u in load("E07", "steps.json")["units"]:
        inputs = reply("E07", u["calls"]["diff"])["inputs"]
        same += inputs["a"]["sha256"] == inputs["b"]["sha256"]
        differ += (reply("E07", u["calls"]["export"])["revision"]["score_hash"]
                   != reply("E07", u["calls"]["reimport"])["score_hash"])
    print("compared files byte-identical", same, "| score hash of the composition differs from the re-import", differ)


# ---- 3. Plan and seed ----

def two_way(values):
    """{(plan, seed): number} balanced -> shares of plan, seed, plan x seed. One value per cell, no repeat noise."""
    plans, seeds = sorted({p for p, _ in values}), sorted({s for _, s in values})
    grand = mean(values.values())
    total = sum((v - grand) ** 2 for v in values.values())
    plan = len(seeds) * sum((mean(values[p, s] for s in seeds) - grand) ** 2 for p in plans)
    seed = len(plans) * sum((mean(values[p, s] for p in plans) - grand) ** 2 for s in seeds)
    return plan / total, seed / total, (total - plan - seed) / total


def check_shares():
    """Answers worked by hand: no seed effect; and two plans, two seeds with only an interaction."""
    a, b = Counter("aa"), Counter("bb")
    assert shares(distances({(1, 1): a, (1, 2): a, (2, 1): b, (2, 2): b})) == (1, 0, 0)
    assert shares(distances({(1, 1): a, (1, 2): b, (2, 1): b, (2, 2): a})) == (0, 0, 1)
    assert two_way({(1, 1): 0, (1, 2): 0, (2, 1): 2, (2, 2): 2}) == (1, 0, 0)


def composite():
    print("\n### 3a. E09 composite, 24 plans x 20 seeds")
    values = {}
    for cell in load("E09", "steps.json")["seeds"]:
        ranking = reply("E09", cell["rank_call"])["ranking"]
        for row in ranking["order"]:
            values[row["id"][:7], cell["seed"]] = row["score"]
    print("cells", len(values), "shares plan, seed, plan x seed:", *map(pct, two_way(values)))


def read_notes(path):
    """[(track name, onset, pitch, duration, velocity)] of a Standard MIDI File; a drum channel gets pitch + 1000."""
    data, notes = path.read_bytes(), []
    position = 14
    while position < len(data):
        size = int.from_bytes(data[position + 4:position + 8], "big")
        chunk, i, tick, status, name, held = data[position + 8:position + 8 + size], 0, 0, 0, "", defaultdict(list)
        position += 8 + size

        def number(i):
            value = 0
            while True:
                value = value * 128 + (chunk[i] & 127)
                i += 1
                if chunk[i - 1] < 128:
                    return value, i
        while i < len(chunk):
            delta, i = number(i)
            tick += delta
            if chunk[i] >= 128:
                status, i = chunk[i], i + 1
            if status in (0xFF, 0xF0, 0xF7):
                kind = chunk[i] if status == 0xFF else None
                length, i = number(i + (status == 0xFF))
                if kind == 3:
                    name = chunk[i:i + length].decode("utf-8", "replace")
                i += length
                continue
            a = chunk[i]
            b = 0 if status >> 4 in (0xC, 0xD) else chunk[i + 1]
            i += 1 if status >> 4 in (0xC, 0xD) else 2
            pitch = a + 1000 * (status & 15 == 9)
            if status >> 4 == 9 and b:
                held[pitch].append((tick, b))
            elif status >> 4 in (8, 9) and held[pitch]:
                start, velocity = held[pitch].pop(0)
                notes.append((name, start, pitch, tick - start, velocity))
    return notes


def distances(events):
    """1 - F1 of the event lists of every pair of songs."""
    keys = sorted(events)
    size = {k: sum(events[k].values()) for k in keys}
    return {(a, b): 1 - 2 * sum((events[a] & events[b]).values()) / (size[a] + size[b])
            for i, a in enumerate(keys) for b in keys[i + 1:]}


def shares(table, without=None):
    """Shares of plan, seed and plan x seed from the distance table; 1 - F1 is taken as the squared distance
    (McArdle and Anderson 2001: a sum of squares is a sum of squared distances within groups / group size)."""
    keys = sorted({k for pair in table for k in pair if k[0] != without})
    plans, seeds = {k[0] for k in keys}, {k[1] for k in keys}
    total = within_plan = within_seed = 0.0
    for i, a in enumerate(keys):
        for b in keys[i + 1:]:
            d = table[a, b]
            total += d / len(keys)
            within_plan += d / len(seeds) if a[0] == b[0] else 0
            within_seed += d / len(plans) if a[1] == b[1] else 0
    return (total - within_plan) / total, (total - within_seed) / total, (within_plan + within_seed - total) / total


def family(block):
    """Stratum of one TRACK block of a plan: its engine family, or authored / mixed when a theme or phrase is used."""
    engines = {e.split("_")[0] for e in re.findall(r"ENGINE (\w+)", block)}
    written = bool(re.search(r"\b(THEME|PHRASE|NOTES|MOTIF)\b", block))
    if not engines:
        return "authored only"
    return "engine and authored" if written else "+".join(sorted(engines))


def plan_strata(song):
    text = Path(f"tests/fixtures/r6/main/songs/{song}.mgl").read_text(encoding="utf-8")
    blocks = re.split(r"(?m)^(?=[A-Z]+ )", text)
    return {b.split()[1]: family(b) for b in blocks if b.startswith("TRACK ")}


def note_distance():
    print("\n### 3b. E17 default-arm MIDI, 24 plans x 5 seeds, note-event distance")
    core, full, tracks, checked = {}, {}, defaultdict(dict), 0
    for r in load("E17", "steps.json")["records"]:
        if r["mode"] != "default":
            continue
        notes = read_notes(folder("E17") / r["smf"])
        checked += len(notes) == reply("E17", r["calls"][0])["notes"]
        key = r["song"], r["seed"]
        core[key] = Counter((t, p) for _, t, p, _, _ in notes)
        full[key] = Counter(n[1:] for n in notes)
        strata = plan_strata(r["song"])
        for name in {n[0] for n in notes}:
            tracks[strata.get(name, "unmatched track name"), r["song"], name][r["seed"]] = \
                Counter((t, p) for n, t, p, _, _ in notes if n == name)
    print("files", len(core), "note count equals the recorded count", checked)
    for label, events in (("onset and pitch", core), ("onset, pitch, length, velocity", full)):
        table = distances(events)
        print(f"{label}: plan, seed, plan x seed:", *map(pct, shares(table)))
        left_out = [shares(table, song)[0] for song in SONGS]
        print("   plan share leaving each plan out in turn:", pct(min(left_out)), "to", pct(max(left_out)))

    def between_seeds(by_seed):
        lists = [by_seed.get(s, Counter()) for s in SEEDS]
        return mean(1 - 2 * sum((a & b).values()) / (sum(a.values()) + sum(b.values()))
                    for i, a in enumerate(lists) for b in lists[i + 1:])
    print("mean distance between two seeds of one plan (1 - F1, onset and pitch):",
          f"median {median(between_seeds({s: core[g, s] for s in SEEDS}) for g in SONGS):.3f},",
          f"range {min(between_seeds({s: core[g, s] for s in SEEDS}) for g in SONGS):.3f}",
          f"to {max(between_seeds({s: core[g, s] for s in SEEDS}) for g in SONGS):.3f}")
    print("by engine family (track level): tracks, songs, tracks the seed never changes, mean seed distance")
    rows = defaultdict(list)
    for (stratum, song, _), by_seed in tracks.items():
        rows[stratum].append((song, between_seeds(by_seed)))
    for stratum, r in sorted(rows.items(), key=lambda x: -mean(d for _, d in x[1])):
        print(f"  {stratum:22} {len(r):3} {len({s for s, _ in r}):3} {sum(d == 0 for _, d in r):3} {mean(d for _, d in r):.3f}")


def engine_swap():
    print("\n### 3c. E44 realisations: 24 briefs x 4 engine sets x 5 seeds (E44 itself is not_run; values only)")
    rows = load("E44", "realisations.json")
    values = {(r["unit"], r["family"], r["seed"]): r["values"] for r in rows}
    families = ("declared", "primary", "alternate", "contrast")
    hashes = {(r["unit"], r["family"], r["seed"]): r["notes_sha256"] for r in rows}
    for f in families:
        print(f"  {f:10} songs whose notes the seed never changes:",
              sum(len({hashes[g, f, s] for s in SEEDS}) == 1 for g in SONGS))
    metrics = [m for m in rows[0]["values"] if all(isinstance(v.get(m), (int, float)) for v in values.values())]
    metrics = [m for m in metrics if pstdev(v[m] for v in values.values()) > 1e-12]
    print("  metrics known in all 480 and not constant:", len(metrics))
    part = {}
    for m in metrics:
        v = {k: x[m] for k, x in values.items()}
        grand = mean(v.values())
        total = sum((x - grand) ** 2 for x in v.values())
        brief = engine = seed = 0.0
        for g in SONGS:
            centre = mean(v[g, f, s] for f in families for s in SEEDS)
            brief += 20 * (centre - grand) ** 2
            engine += 5 * sum((mean(v[g, f, s] for s in SEEDS) - centre) ** 2 for f in families)
            seed += 4 * sum((mean(v[g, f, s] for f in families) - centre) ** 2 for s in SEEDS)
        part[m] = [x / total for x in (brief, engine, seed, total - brief - engine - seed)]
    names = ("brief", "engine set within brief", "seed within brief", "engine set x seed within brief")
    for i, name in enumerate(names):
        column = [p[i] for p in part.values()]
        print(f"  {name:32} mean share {pct(mean(column))}, median {pct(median(column))}")
    inside = [(p[1], p[2], p[3]) for p in part.values() if sum(p[1:]) > 1e-9]
    print("  within a brief, mean of metrics: engine set, seed, interaction:",
          *(pct(mean(x[i] / sum(x) for x in inside)) for i in range(3)), f"({len(inside)} metrics)")


def sources():
    print("\n## Files read (sha256)")
    for entry, name in (("E47", "steps.json"), ("E47", "manifest.json"), ("E07", "units.json"), ("E07", "steps.json"),
                        ("E07", "manifest.json"), ("E09", "steps.json"), ("E09", "manifest.json"), ("E17", "steps.json"),
                        ("E17", "manifest.json"), ("E44", "realisations.json"), ("E44", "manifest.json")):
        path = folder(entry) / name
        print(sha(path), path.relative_to(RUNS).as_posix())


check_shares()
critic()
export()
print("\n## 3. Plan and seed")
composite()
note_distance()
engine_swap()
sources()
