"""MG-3636: the industrial weight profile and its fixed sound lanes, on the repository's industrial fixture."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile

folder = Path(sys.argv[1]).resolve()
here = Path(__file__).resolve().parents[1]
root = here.parents[2]
sys.path.insert(0, str(here))
import score_audit as sa

cli = folder/"midigenesis.exe"
chart = root/"tests/fixtures/chart/industrial-035.mgchart"
funk = root/"tests/fixtures/chart/funk-002.mgchart"
REWARDED = {"melody.motif_recurrence", "melody.stepwise_ratio", "harmony.scale_alignment", "arrangement.role_separation",
            "arrangement.section_contrast"}
REPORTED = {"expression.velocity_range", "rhythm.accent_alignment", "rhythm.groove_consistency", "rhythm.meter_coherence",
            "rhythm.syncopation", "expression.microtiming", "harmony.chromaticism"}


def suggest(src, mid, dialect, lead, weights):
    return json.loads(subprocess.check_output([cli, "suggest", src, "--reference-midi", mid, "--dialect", dialect,
                                               "--lead", lead, "--weights", weights, "--json"]))


with tempfile.TemporaryDirectory() as tmp:
    mid = Path(tmp)/"industrial.mid"
    subprocess.check_call([cli, "midi-export", chart, "--out", mid, "--dialect", "industrial", "--credit", "Fixture"])
    before = hashlib.sha256(mid.read_bytes()).hexdigest()
    ind = suggest(chart, mid, "industrial", "LEAD", "industrial")
    # 1 and 2: the profile resolves; only the five rewarded terms (plus energy arc on MIDI) carry weight; the report-only
    # terms are still measured and listed.
    assert ind["verified"] and set(ind["chart"]["terms"]) <= REWARDED, sorted(ind["chart"]["terms"])
    assert abs(sum(t["weight"] for t in ind["chart"]["terms"].values()) - 1) < 1e-12
    assert set(ind["midi"]["terms"]) <= REWARDED | {"longform.energy_arc_fit", "harmony.chord_tone_ratio",
                                                    "longform.theme_recurrence"}
    assert REPORTED <= set(ind["midi"]["known"]) and not REPORTED & set(ind["chart"]["terms"])
    motif = ind["chart"]["terms"].get("melody.motif_recurrence")
    assert motif and abs(motif["weight"] - 2/sum(sa.weight_units("industrial")[k] for k in ind["chart"]["terms"])) < 1e-12
    # Independent audit: weights, composites and the MIDI-side terms recomputed with metal hits and impacts unpitched.
    audit = sa.audit(ind, mid.read_bytes())
    assert audit["agrees"], audit["differences"]
    assert audit["recomputed"]["pitched_tracks"] < sa.recompute_terms(mid.read_bytes(), ind["track"])["pitched_tracks"]
    rock = suggest(chart, mid, "industrial", "LEAD", "rock")
    assert sa.recompute_terms(mid.read_bytes(), rock["track"])["values"]["arrangement.role_separation"] == \
        rock["midi"]["known"]["arrangement.role_separation"]     # other profiles keep every lane pitched
    # 3 (velocity invariance): the velocity term has no weight, so a velocity-only change cannot move the composite.
    assert "expression.velocity_range" not in ind["chart"]["terms"] and "expression.velocity_range" in rock["chart"]["terms"]
    # 5: the lane class is analysis only; the exported MIDI is byte-identical and the reader still verifies it.
    subprocess.check_call([cli, "midi-export", chart, "--out", mid, "--dialect", "industrial", "--credit", "Fixture"])
    assert hashlib.sha256(mid.read_bytes()).hexdigest() == before and ind["midi_sha256"] == before
    # 11: the CHART/MIDI relation is recorded, not assumed.
    print("industrial relation:", audit["relation"].get("formula", audit["relation"]["status"]))
    # The funk profile is unchanged: its independent audit still agrees.
    fm = Path(tmp)/"funk.mid"
    subprocess.check_call([cli, "midi-export", funk, "--out", fm, "--dialect", "funk", "--credit", "Pair A"])
    assert sa.audit(suggest(funk, fm, "funk", "CLAV", "funk"), fm.read_bytes())["agrees"]
print("industrial_profile_test: OK")
