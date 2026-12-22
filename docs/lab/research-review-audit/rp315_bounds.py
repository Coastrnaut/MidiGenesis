"""Exploratory tables for RP-315. Python standard library only; reads recorded files, writes only the bounds table.

  python -I rp315_bounds.py C:/GIT/MidiGenesis-out     (run from the repository root)

1 replays the velocity counterexample of one metric with and without whole-number rounding (E41)
2 between-piece SD of every metric and the proposed bound, 0.2 SD (E17 default arm, 24 songs x 5 seeds)
3 two one-sided tests (TOST) for the eight metrics that failed in E41. The metrics are rewritten here from their
  published formulas; a metric is used only for songs where the rewrite gives the recorded product value
4 E51: labels per rule and polarity, a corrected control count, and what the product said about the 419 song rows
"""
import hashlib
import json
import re
import sys
from collections import Counter, defaultdict
from math import floor, sqrt
from pathlib import Path
from statistics import fmean as mean, stdev

RUNS = Path(sys.argv[1]) / "rc1" / "offline"
E17, E41, E51 = RUNS / "E17-r2/E-17", RUNS / "E41-r2/E-41", RUNS / "E51-r2/E-51"
OUT = Path("docs/lab/research-review-audit/rp315-metric-bounds.tsv")
T = {24: 1.713872, 19: 1.734064, 18: 1.739607}      # one-sided 95% point of Student's t, by number of songs
SHARE = 0.2         # proposed bound as a share of the between-piece SD
FAILED = ["rhythm.accent_alignment", "rhythm.metric_accent_alignment", "expression.dynamic_arc_fit",
          "groove.accent_agreement", "expressive.velocity_contour_correlation", "expressive.accent_consistency",
          "melody.phrase_development", "seam.density_step"]


def load(path):
    return json.loads(path.read_text(encoding="utf-8"))


def scaled(v):
    return max(1, min(127, floor(v * 0.82 + 0.5)))


def pearson(x, y):
    a, b = mean(x), mean(y)
    top = sum((p - a) * (q - b) for p, q in zip(x, y))
    low = sum((p - a) ** 2 for p in x) * sum((q - b) ** 2 for q in y)
    return top / sqrt(low) if low > 1e-12 else None


def spread(values):
    centre = mean(values)
    return sum((v - centre) ** 2 for v in values)


# ---- 1 ----
def replay():
    print("## 1. E41 counterexample of expression.dynamic_arc_fit, replayed by hand formula")
    energy, notes = [0.8, 0.9, 0.2], [[34, 119, 100], [108, 62], [108, 44, 104]]
    recorded = load(E41 / "counterexamples/expression.dynamic_arc_fit__velocity_scale.json")
    for label, change in (("original", lambda v: v), ("x0.82, rounded", scaled), ("x0.82, not rounded", lambda v: v * 0.82)):
        print(f"{label:20} {(pearson(energy, [mean(map(change, s)) for s in notes]) + 1) / 2:.6f}")
    print("recorded before/after", recorded["before"], recorded["after"])


# ---- songs ----
def read_notes(path):
    """(track name, is drum, start, pitch, length, velocity) of a MIDI file."""
    data, notes, position = path.read_bytes(), [], 14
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
            short = status >> 4 in (0xC, 0xD)
            a, b = chunk[i], 0 if short else chunk[i + 1]
            i += 1 if short else 2
            if status >> 4 == 9 and b:
                held[a].append((tick, b))
            elif status >> 4 in (8, 9) and held[a]:
                start, velocity = held[a].pop(0)
                notes.append((name, status & 15 == 9, start, a, tick - start, velocity))
    return notes, int.from_bytes(data[12:14], "big")


def plan(song):
    text = Path(f"tests/fixtures/r6/main/songs/{song}.mgl").read_text(encoding="utf-8")
    num, den = map(int, re.search(r"(?m)^METER (\d+)/(\d+)", text).groups())
    sections = [(int(bars), float(e)) for bars, e in re.findall(r"(?m)^SECTION \S+ (\d+) BARS \{[^\n]*?ENERGY ([0-9.]+)", text)]
    roles = dict(re.findall(r"(?m)^TRACK (\S+) \{[^\n]*?ROLE (\w+)", text))
    return num, den, sections, roles


def level(num, den, slot):
    """Metrical level of a sixteenth slot: 0 is the bar start."""
    unit, splits = num * 16 // den, []
    if den == 8 and num % 3 == 0 and num > 3:
        splits = ([num // 3] if num > 3 else []) + [3, 2]
    else:
        splits = [2, 2] if num == 4 else [num] if num > 1 else []
        per_beat = 16 // den
        while per_beat > 1:
            splits.append(2)
            per_beat //= 2
    if slot % unit == 0:
        return 0
    for depth, split in enumerate(splits, 1):
        unit //= split
        if unit and slot % unit == 0:
            return depth
    return len(splits)


def measure(notes, ppq, song, shift=0):
    """The eight metrics of one song; shift moves every note and section by whole bars."""
    num, den, sections, roles = plan(song)
    beat, bar = ppq * 4 // den, ppq * 4 * num // den
    notes = [(n, d, s + shift * bar, p, l, v) for n, d, s, p, l, v in notes]
    out = {}
    on = [v for _, _, s, _, _, v in notes if s % bar % beat == 0]
    off = [v for _, _, s, _, _, v in notes if s % bar % beat]
    out[FAILED[0]] = min(1, max(0, 0.5 + (mean(on) - mean(off)) / 64)) if on and off else 0.5
    accents, by_slot, parts = Counter(), defaultdict(list), defaultdict(dict)
    per_bar = num * 16 // den
    for n, _, s, _, _, v in notes:
        slot = floor(s / (ppq / 4) + 0.5)
        accents[slot] += v
        by_slot[slot % per_bar].append(v)
        parts[n][slot] = max(v, parts[n].get(slot, 0))
    out[FAILED[1]] = pearson(list(accents.values()), [-level(num, den, x % per_bar) for x in accents])
    start, means = shift * bar, []
    for bars, _ in sections:
        inside = [v for _, _, s, _, _, v in notes if start <= s < start + bars * bar]
        means.append(mean(inside) if inside else 0)
        start += bars * bar
    out[FAILED[2]] = ((pearson([e for _, e in sections], means) or 0) + 1) / 2
    profiles = []
    for loud in parts.values():
        slots = defaultdict(list)
        for slot, v in loud.items():
            slots[slot % per_bar].append(v)
        profiles.append({k: mean(v) for k, v in slots.items()})
    pairs = []
    for i, a in enumerate(profiles):
        for b in profiles[i + 1:]:
            both = sorted(a.keys() & b.keys())
            r = pearson([a[k] for k in both], [b[k] for k in both]) if len(both) >= 3 else None
            pairs += [r] if r is not None else []
    out[FAILED[3]] = mean(pairs) if pairs else None
    line = {}
    for n, _, s, p, _, v in notes:
        if roles.get(n) == "LEAD" and (s not in line or p > line[s][0]):
            line[s] = (p, v)
    line = sorted(line.items())
    out[FAILED[4]] = pearson([p for _, (p, _) in line], [v for _, (_, v) in line]) if len(line) > 2 else None
    groups = [g for g in by_slot.values() if len(g) > 1]
    pool = [v for g in groups for v in g]
    total, within = spread(pool) if pool else 0, sum(map(spread, groups))
    out[FAILED[5]] = 1 - within / total if total else None
    phrases = defaultdict(list)
    for (_, (p, _)), (s, (q, _)) in zip(line, line[1:]):
        phrases[s // (2 * bar)].append(q - p)
    order, same = [phrases[k] for k in sorted(phrases)], []
    for a, b in zip(order, order[1:]):
        same.append(0.25 <= sum(x == y for x, y in zip(a, b)) / max(len(a), len(b)) < 0.95)
    out[FAILED[6]] = mean(same) if same else None
    counts, steps, at = Counter(s // bar for _, _, s, _, _, _ in notes), [], shift
    for bars, _ in sections:
        if at > 0 and max(counts[at], counts[at - 1]):      # the product skips only a boundary at tick 0
            steps.append(abs(counts[at] - counts[at - 1]) / max(counts[at], counts[at - 1]))
        at += bars
    out[FAILED[7]] = mean(steps) if steps else None
    return out


def songs():
    for r in load(E17 / "steps.json")["records"]:
        if r["mode"] == "default":
            report = load(E17 / f"recorded/call-{r['calls'][1]:04d}.json")["result"]["report"]["metrics"]
            yield r["song"], E17 / r["smf"], {m["id"]: None if m["unknown"] else m["raw"] for m in report}


# ---- 2 ----
def bounds(rows):
    table = defaultdict(lambda: defaultdict(list))
    for song, _, values in rows:
        for metric, v in values.items():
            if v is not None:
                table[metric][song].append(v)
    ids = sorted({m for _, _, values in rows for m in values})
    sd, lines = {}, ["metric\tsongs\tmean\tbetween_piece_sd\tproposed_bound\tnote"]
    for m in ids:
        per_song = [mean(v) for v in table[m].values()]
        if len(per_song) < 2:
            lines.append(f"{m}\t{len(per_song)}\t\t\t\tnot measured on these songs")
            continue
        s = stdev(per_song)
        s = 0.0 if s < 1e-9 else s
        sd[m] = s
        note = "no spread between songs: no bound" if not s else "fewer than 20 songs" if len(per_song) < 20 else ""
        lines.append(f"{m}\t{len(per_song)}\t{mean(per_song):.6g}\t{s:.6g}\t{f'{SHARE * s:.6g}' if s else ''}\t{note}")
    OUT.write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")
    good = [s for s in sd.values() if s]
    print("\n## 2. Bounds:", len(ids), "metrics;", len(good), "with a bound;", sum(not s for s in sd.values()), "with no spread;",
          len(ids) - len(sd), "not measured")
    print("bound below 0.05:", sum(SHARE * s < 0.05 for s in good), " below 0.02:", sum(SHARE * s < 0.02 for s in good),
          " bounds run from", f"{SHARE * min(good):.2g} to {SHARE * max(good):.3g}")
    print("the 95% interval of an SD from 24 songs is 0.78 to 1.40 times the estimate (chi-square, 23 df)")
    return sd


# ---- 3 ----
def equivalence(rows, sd):
    match, change = Counter(), defaultdict(lambda: defaultdict(list))
    for song, path, values in rows:
        notes, ppq = read_notes(path)
        base = measure(notes, ppq, song)
        soft = measure([n[:5] + (scaled(n[5]),) for n in notes], ppq, song)
        moved = {k: measure(notes, ppq, song, k) for k in (1, 2, 3)}
        for m in FAILED:
            a, b = base[m], values[m]
            if (a is None) != (b is None) or (a is not None and abs(a - b) > 1e-6):
                match[m, "differs"] += 1
                continue
            match[m, "equal"] += 1
            if a is None:
                continue
            for label, other in [("velocity x0.82", soft)] if m in FAILED[:6] else [(f"+{k} bars", moved[k]) for k in moved]:
                if other[m] is not None:
                    change[m, label][song].append(other[m] - a)
    print("\n## 3. TOST, paired by song (mean over the seeds). Rewrite equal to the product value, of 120 files:")
    for m in FAILED:
        print(f"  {m:42} {match[m, 'equal']}")
    print("metric | change | songs | mean change | 90% interval | bound 0.2 SD | inside | largest single file | files over the bound")
    for (m, label), by_song in change.items():
        d, single = [mean(v) for v in by_song.values()], [x for v in by_song.values() for x in v]
        half, e = T[len(d)] * stdev(d) / sqrt(len(d)), SHARE * sd[m]
        low, high = mean(d) - half, mean(d) + half
        print(f"{m} | {label} | {len(d)} | {mean(d):+.5f} | [{low:+.5f}, {high:+.5f}] | {e:.5f} | {-e < low and high < e} | "
              f"{max(map(abs, single)):.5f} | {sum(abs(x) > e for x in single)} of {len(single)}")


# ---- 4 ----
def theory():
    print("\n## 4. E51 test labels: rule, positive, hard_negative; permissive precision if hard negatives are counted")
    labels = Counter()
    for path in sorted((E51 / "split-gen/test").glob("*.label.json")):
        if "holdout" not in path.name.lower():
            plant = (load(path).get("construction") or {}).get("plant") or {}
            labels[plant.get("rule"), plant.get("polarity")] += 1
    recorded = load(E51 / "result.json")["secondary"]["reference"]
    for rule in sorted(recorded):
        true, negative = recorded[rule]["tp"], labels[rule, "hard_negative"]
        print(f"  {rule:30} {labels[rule, 'positive']} {negative}  {true} / {true + negative} = {true / (true + negative):.3f}"
              f"   recorded hard_negatives {recorded[rule]['hard_negatives']}")
    print("labels with polarity 'negative':", sum(n for (_, p), n in labels.items() if p == "negative"))
    index = {r["call"]: r for r in map(json.loads, (E51 / "recorded/index.jsonl").read_text(encoding="utf-8").splitlines())}
    said, errors = {}, Counter()
    for u in load(E51 / "steps.json")["songs"]:
        voice = load(E51 / index[u["check_call"]]["path"])["result"]["families"]["voice"]
        if "error" in voice:
            errors[voice["error"]["message"]] += 1
        else:
            said[u["unit"]] = {x["rule_id"]: f"{x['reason']}/{x.get('cause')}" for x in voice["not_applicable"]}
    print("song calls refused:", dict(errors), " song calls answered:", len(said))
    rows = load(E51 / "disagreements.json")["songs"]
    print("song rows called product_error, by what the product said for that rule:",
          dict(Counter(said[r["unit"]].get(r["rule"], "scored") for r in rows)))
    exports = [r["argv"] for r in index.values() if "export-notes" in r["argv"]]
    print("note exports", len(exports), "with --humanize off:", sum("--humanize" in a for a in exports))


replay()
ROWS = list(songs())
equivalence(ROWS, bounds(ROWS))
theory()
print("\n## Files read (sha256)")
for f in (E17 / "steps.json", E17 / "manifest.json", E41 / "pairs.json", E41 / "result.json", E51 / "result.json", E51 / "disagreements.json",
          E51 / "steps.json", RUNS / "E49-r2/E-49/counterexamples.json"):
    print(hashlib.sha256(f.read_bytes()).hexdigest(), f.relative_to(RUNS).as_posix())
