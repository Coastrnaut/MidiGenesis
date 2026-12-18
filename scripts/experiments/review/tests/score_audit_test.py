"""F15 (MG-3622): the independent score calculation agrees with `suggest`, and the strict tests hold at the boundary."""
import copy
import json
import math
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
source = root/"tests/fixtures/chart/funk-002.mgchart"

# Boundary tests on unrounded values: equality never passes, the nearest values either side do the obvious thing.
for goal in (0.90,):
    assert not sa.above_goal(goal, goal)
    assert sa.above_goal(math.nextafter(goal, 1), goal)
    assert not sa.above_goal(math.nextafter(goal, 0), goal)
for base in (0.0, 0.5, 0.899):
    assert not sa.strict_gain(base, base)
    assert sa.strict_gain(base + 2e-9, base)
assert not sa.strict_gain(1e-9, 0.0)                     # a delta of exactly 1e-9 fails
assert sa.strict_gain(math.nextafter(1e-9, 1), 0.0)      # the next representable value passes
# Display rounding hides the difference: 0.8999999999 prints as 90.00 points but is below the goal.
hidden = 0.8999999999
assert "%.2f" % (100*hidden) == "90.00" and not sa.above_goal(hidden)

# The documented funk table: 20 units; the 13 known on a funk chart give the CHART denominator.
units = sa.weight_units("funk")
assert sum(units.values()) == 20 and units["rhythm.syncopation"] == 2 and units["longform.energy_arc_fit"] == 2
industrial = sa.weight_units("industrial")  # MG-3636: 11 units, zero-weight terms reported but never scored
assert sum(industrial.values()) == 11 and min(industrial.values()) > 0 and "harmony.cadence_strength" not in industrial
try:
    sa.weight_units("no-such-profile")
except ValueError:
    pass
else:
    raise AssertionError("unknown profile accepted")
assert abs(sa.midi_relation(13, 0.9, {"longform.energy_arc_fit": (2, 0.5)}) - (13*0.9 + 1)/15) < 1e-15

with tempfile.TemporaryDirectory() as tmp:
    mid = Path(tmp)/"reference.mid"
    subprocess.check_call([cli, "midi-export", source, "--out", mid, "--dialect", "funk", "--credit", "Pair A"])
    report = json.loads(subprocess.check_output([cli, "suggest", source, "--reference-midi", mid, "--dialect", "funk",
                                                 "--lead", "CLAV", "--weights", "funk", "--json"]))
    raw = mid.read_bytes()
    result = sa.audit(report, raw)
    assert result["agrees"], result["differences"]
    assert result["sides"]["chart"]["known_units"] == 13 and result["sides"]["midi"]["known_units"] == 15
    assert result["relation"]["status"] == "shared terms match" and result["relation"]["error"] < 1e-12
    assert result["relation"]["independent_votes"] is False
    assert len(result["recomputed"]["values"]) == 7, result["recomputed"]
    # The command-line form reports the same verdict and exit code 0.
    (Path(tmp)/"s.json").write_text(json.dumps(report))
    p = subprocess.run([sys.executable, "-I", "-B", here/"score_audit.py", Path(tmp)/"s.json", "--midi", mid],
                       capture_output=True)
    assert p.returncode == 0 and json.loads(p.stdout)["agrees"]
    # Planted disagreements are found, never absorbed: a changed weight, a changed score, a changed term value.
    for side, path, value in (("chart", ("terms", "melody.stepwise_ratio", "weight"), 0.1),
                              ("midi", ("score",), report["midi"]["score"] + 1e-10),
                              ("midi", ("terms", "expression.velocity_range", "value"), 0.5)):
        bad = copy.deepcopy(report)
        node = bad[side]
        for key in path[:-1]:
            node = node[key]
        node[path[-1]] = value
        if path[-1] == "value":
            node["contribution"] = value*node["weight"]
        found = sa.audit(bad, raw)
        assert not found["agrees"], (side, path)
print("score_audit_test: OK")
