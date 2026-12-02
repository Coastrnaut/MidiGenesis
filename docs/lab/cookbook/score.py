"""Score the sweep: per preset x role, rank engines by a role score plus the song composite.
Composite replicates src/analysis/analysis.cpp genreWeightProfiles (common weights when the preset has no profile)."""
import json, sys, statistics as st
from collections import defaultdict

IN, OUT_MD, OUT_JSON = sys.argv[1], sys.argv[2], sys.argv[3]

COMMON = {"harmony.scale_alignment": 2, "harmony.chord_tone_ratio": 2, "harmony.cadence_strength": 1,
          "melody.motif_recurrence": 2, "melody.stepwise_ratio": 1, "rhythm.meter_coherence": 1,
          "arrangement.role_separation": 1, "longform.energy_arc_fit": 2, "longform.theme_recurrence": 1,
          "longform.final_resolution": 1, "expression.velocity_range": 1}
EXTRA = {
    "progressive_trance": ({"rhythm.groove_consistency": 2, "arrangement.section_contrast": 1}, {"rhythm.syncopation": 0.3}),
    "techno": ({"rhythm.groove_consistency": 3, "longform.repetition_balance": 2, "melody.pitch_entropy": 1}, {"melody.pitch_entropy": 0.3}),
    "ambient": ({"harmony.dissonance_rate": 1, "arrangement.polyphony": 1, "rhythm.meter_coherence": 0.5}, {"harmony.dissonance_rate": 0.05}),
    "synthwave": ({"rhythm.groove_consistency": 1, "melody.contour_variety": 1}, {}),
    "classical": ({"harmony.voice_leading_smoothness": 2, "melody.leap_recovery": 2, "melody.phrase_development": 1}, {}),
    "cinematic": ({"arrangement.section_contrast": 2, "expression.dynamic_arc_fit": 2}, {}),
    "jazz": ({"expression.microtiming": 2, "rhythm.syncopation": 2, "harmony.chromaticism": 1}, {"harmony.chromaticism": 0.4}),
    "progressive_rock": ({"rhythm.diversity": 2, "rhythm.syncopation": 1}, {}),
    "piano_solo": ({"expression.velocity_arc": 2, "expression.articulation_variety": 1, "harmony.voice_leading_smoothness": 1}, {}),
}
# Presets without their own profile borrow the nearest one (stated in the report).
BORROW = {"house": "techno", "downtempo": None, "boom_bap": None, "singer_songwriter": None, "funk": None, "bossa_nova": "jazz"}

ROLE_METRICS = {  # metric: +1 more is better, -1 less is better
    "drums": {"rhythm.groove_consistency": 1, "rhythm.meter_coherence": 1, "rhythm.accent_alignment": 1, "arrangement.register_collisions": -1},
    "bass": {"harmony.chord_tone_ratio": 1, "harmony.scale_alignment": 1, "arrangement.role_separation": 1, "arrangement.register_collisions": -1, "rhythm.groove_consistency": 1},
    "piano": {"harmony.voice_leading_smoothness": 1, "harmony.chord_tone_ratio": 1, "harmony.dissonance_rate": -1, "arrangement.register_collisions": -1, "arrangement.role_separation": 1},
    "lead": {"melody.motif_recurrence": 1, "melody.stepwise_ratio": 1, "melody.leap_recovery": 1, "melody.phrase_development": 1, "longform.theme_recurrence": 1, "harmony.chord_tone_ratio": 1, "arrangement.register_collisions": -1},
}
for r in ("chords", "pad", "strings", "guitar"):
    ROLE_METRICS[r] = ROLE_METRICS["piano"]
ROLE_METRICS["arpeggio"] = ROLE_METRICS["piano"]
ROLE_METRICS["percussion"] = ROLE_METRICS["drums"]


def profile(preset):
    name = preset if preset in EXTRA else BORROW.get(preset)
    w = dict(COMMON)
    t = {}
    if name:
        w.update(EXTRA[name][0]); t = EXTRA[name][1]
    s = sum(w.values())
    return name or "common", {k: v / s for k, v in w.items()}, t


def composite(rec, prof):
    _, w, t = prof
    acc = kw = 0.0
    for k, x in w.items():
        if k not in rec:
            continue
        v = rec[k] if k not in t else 1 - abs(rec[k] - t[k])
        acc += x * v; kw += x
    return acc / kw if kw else None


# Heuristic target bands for melody (not calibrated): reward balance, not maximal repetition or stepwise motion.
LEAD_TARGETS = {"melody.stepwise_ratio": 0.65, "melody.motif_recurrence": 0.7, "melody.interval_entropy": 0.65,
                "melody.range_usage": 0.75, "melody.contour_variety": 0.5, "melody.phrase_development": 0.7}


def band(v, t):
    return max(0.0, 1 - abs(v - t) / max(t, 1 - t))


def role_score(rec, role):
    ms = ROLE_METRICS.get(role, {})
    vals = [(rec[k] if s > 0 else 1 - rec[k]) for k, s in ms.items() if k in rec]
    if role == "lead":
        vals = [1 - rec[k] for k in ("arrangement.register_collisions",) if k in rec]
        vals += [rec[k] for k in ("harmony.chord_tone_ratio", "longform.theme_recurrence") if k in rec]
        vals += [band(rec[k], t) for k, t in LEAD_TARGETS.items() if k in rec]
    return sum(vals) / len(vals) if vals else None


recs = [json.loads(l) for l in open(IN)]
groups = defaultdict(list)
for r in recs:
    groups[(r["preset"], r["role"], r["engine"])].append(r)
defaults = defaultdict(list)
for (p, role, e), rs in groups.items():
    if e == "(default)":
        defaults[p] += rs

rows = []
for (p, role, e), rs in groups.items():
    if e == "(default)":
        continue
    prof = profile(p)
    ok = [r for r in rs if r["ok"]]
    gate = all(r.get("gate") for r in ok) and len(ok) == len(rs)
    comp = [composite(r, prof) for r in ok]
    rsc = [role_score(r, role) for r in ok]
    comp = [c for c in comp if c is not None]; rsc = [c for c in rsc if c is not None]
    if not comp or not rsc:
        rows.append({"preset": p, "role": role, "engine": e, "gate": False, "score": None}); continue
    base = [composite(r, prof) for r in defaults[p] if r["ok"]]
    base_role = [role_score(r, role) for r in defaults[p] if r["ok"]]
    score = 0.5 * st.mean(comp) + 0.5 * st.mean(rsc)
    base_score = 0.5 * st.mean(base) + 0.5 * st.mean(base_role) if base else None
    rows.append({"preset": p, "role": role, "engine": e, "gate": gate, "profile": prof[0],
                 "composite": st.mean(comp), "role_score": st.mean(rsc), "score": score,
                 "spread": (max(comp) - min(comp)) if len(comp) > 1 else 0.0,
                 "delta_vs_default": (score - base_score) if base_score is not None else None,
                 "collisions": st.mean([r.get("arrangement.register_collisions", float("nan")) for r in ok])})

json.dump(rows, open(OUT_JSON, "w"), indent=1)

# default engines per preset/role
from subprocess import run
B = r"C:/GIT/MidiGenesis/build/windows-msvc/Release/midigenesis.exe"

lines = []
by = defaultdict(list)
for r in rows:
    by[(r["preset"], r["role"])].append(r)
presets = sorted({r["preset"] for r in rows}, key=lambda x: list(dict.fromkeys(r["preset"] for r in recs)).index(x))
total = len(recs); failed = sum(1 for r in recs if not r["ok"])
lines.append('Lead scores use heuristic target bands (stepwise 0.65, motif recurrence 0.7, interval entropy 0.65, range 0.75, contour variety 0.5, phrase development 0.7), not \"more is better\".\n')
lines.append(f"Runs: {total} generations ({failed} failed), seeds 1-3, Release CLI, main at the commit of this file.\n")
for p in presets:
    prof = profile(p)[0]
    base = [composite(r, profile(p)) for r in defaults[p] if r["ok"]]
    lines.append(f"### {p}\n")
    lines.append(f"Weight profile: `{prof}`. Preset defaults composite {st.mean(base):.3f}.\n")
    lines.append("| role | top engines (score, Δ vs preset default) | avoid (generation errors, then lowest) |")
    lines.append("|---|---|---|")
    for role in sorted({k[1] for k in by if k[0] == p}):
        rs = [r for r in by[(p, role)] if r["score"] is not None]
        good = sorted([r for r in rs if r["gate"]], key=lambda r: -r["score"])[:3]
        bad = [r for r in rs if not r["gate"]]
        low = sorted([r for r in rs if r["gate"]], key=lambda r: r["score"])[:2]
        top = ", ".join(f"`{r['engine']}` {r['score']:.3f} ({r['delta_vs_default']:+.3f})" for r in good)
        avoid = ", ".join(f"`{r['engine']}`" for r in (bad[:3] + low))
        nbad = f" ({len(bad)} fail to generate in some seed)" if bad else ""
        lines.append(f"| {role} | {top} | {avoid}{nbad} |")
    lines.append("")
open(OUT_MD, "w", encoding="utf-8").write("\n".join(lines))
print("rows", len(rows))
