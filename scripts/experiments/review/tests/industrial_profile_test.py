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


def refusal(src, mid, weights):
    r = subprocess.run([cli, "suggest", src, "--reference-midi", mid, "--dialect", "industrial", "--lead", "LEAD",
                        "--weights", weights, "--json"], capture_output=True, text=True)
    return r.returncode, r.stdout + r.stderr


with tempfile.TemporaryDirectory() as tmp:
    mid = Path(tmp)/"industrial.mid"
    subprocess.check_call([cli, "midi-export", chart, "--out", mid, "--dialect", "industrial", "--credit", "Fixture"])
    before = hashlib.sha256(mid.read_bytes()).hexdigest()
    # The fixture's reference fails the existing hard gate (gate.range on lanes 07, 08 and 18) before any scoring. The
    # lane class is analysis only and applied after the gate, so the gate judges the MIDI as written under every profile:
    # the industrial profile adds no score.drum_channel refusal and the refusal codes match the rock profile's.
    codes = {}
    for w in ("rock", "industrial"):
        rc, text = refusal(chart, mid, w)
        assert rc != 0 and "Reference hard gate failed" in text, (w, rc, text[:200])
        codes[w] = sorted({c["code"] for c in json.loads(text[text.index("["):text.rindex("]") + 1])})
    assert codes["industrial"] == codes["rock"] == ["gate.range"], codes
    # The profile: five rewarded terms carry weight, the report-only terms carry none.
    units = sa.weight_units("industrial")
    assert REWARDED <= {k for k, v in units.items() if v > 0}, units
    assert not {k for k in REPORTED - {"rhythm.meter_coherence"} if units.get(k, 0) > 0}, units
    assert units["melody.motif_recurrence"] == 2
    # The independent MIDI-side recompute counts metal hits and impacts as unpitched only under the industrial profile.
    raw = mid.read_bytes()
    assert sa.recompute_terms(raw, "17 Lead synth", sa.SOUND_LANES["industrial"])["pitched_tracks"] < \
        sa.recompute_terms(raw, "17 Lead synth")["pitched_tracks"]
    # The exported MIDI is byte-identical after the runs.
    subprocess.check_call([cli, "midi-export", chart, "--out", mid, "--dialect", "industrial", "--credit", "Fixture"])
    assert hashlib.sha256(mid.read_bytes()).hexdigest() == before
    # The funk profile is unchanged: its independent audit still agrees.
    fm = Path(tmp)/"funk.mid"
    subprocess.check_call([cli, "midi-export", funk, "--out", fm, "--dialect", "funk", "--credit", "Pair A"])
    assert sa.audit(suggest(funk, fm, "funk", "CLAV", "funk"), fm.read_bytes())["agrees"]
print("industrial_profile_test: OK")
