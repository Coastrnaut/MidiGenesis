"""MG-3626: the experiment target card. Pure checks of research's six acceptance tests, updated for decision 128."""
import copy
import hashlib
import json
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import card as cd
import experiment as ex


def refused(plan, weights="funk", lead="20 Tenor sax"):
    try:
        cd.validate(plan, weights, lead)
    except ValueError as error:
        return str(error)
    return None


CARD = {"schema": "mg.card/1", "question": "Let the lead come through when the band returns.", "writer": "claude",
        "unit": "single", "terms": [{"metric": "melody.motif_recurrence", "direction": "up", "minimum": 0.01}],
        "allowed_to_fall": ["melody.stepwise_ratio"], "chart_minimum_points": 0.1,
        "protections": {"lead": {"track": "20 Tenor sax"}, "frozen_fields": ["start", "release", "velocity"],
                        "keep_doublings": True},
        "sound": {"required": False, "reason": "pitch-only phrase edit"}}
PLAN = {"schema": "mg.experiment/1", "question": CARD["question"], "card": CARD,
        "guards": {"profile": "funk-g1", "sha256": "0" * 64}}

assert cd.validate({"schema": "mg.experiment/1", "question": "q"}, "funk", None) is None   # plans without a card
assert refused({"guards": {"profile": "x", "sha256": "0"}}) == "guards need a card"
assert cd.validate(PLAN, "funk", "20 Tenor sax") == cd.digest(CARD)

# 1. Schema refusals name the field.
def variant(path, value):
    plan = copy.deepcopy(PLAN)
    node = plan
    for k in path[:-1]:
        node = node[k]
    if value is KeyError:
        node.pop(path[-1])
    else:
        node[path[-1]] = value
    return plan
for metric in ("expression.velocity_range", "rhythm.syncopation", "rhythm.meter_coherence", "harmony.chromaticism"):
    assert "reported only" in refused(variant(("card", "terms", 0, "metric"), metric))
three = [{"metric": m, "direction": "up", "minimum": .01} for m in sorted(cd.MENU["funk"])[:3]]
assert "one or two" in refused(variant(("card", "terms"), three))
assert "minimum" in refused(variant(("card", "terms", 0, "minimum"), 0))
assert "card keys" in refused(variant(("card", "extra"), 1))
assert "card.question" in refused(variant(("question",), "something else"))
assert "lead" in refused(PLAN, lead="10 Scratch guitar")
assert "reason" in refused(variant(("card", "sound"), {"required": False}))
assert "objective" in refused(variant(("card", "sound"), {"required": True}))
assert "no card menu" in refused(PLAN, weights="industrial")
assert "linked_group" in refused(variant(("card", "unit"), "linked_group"))
# Rules 5 and 6 against the parent: known, not at the clamp, reachable.
for parent, why in (({}, "not a known term"), ({"melody.motif_recurrence": 1.0}, "clamp"),
                    ({"melody.motif_recurrence": 0.995}, "cannot move")):
    try:
        cd.check_terms(CARD, parent)
    except ValueError as error:
        assert why in str(error)
    else:
        raise AssertionError(why)
cd.check_terms(CARD, {"melody.motif_recurrence": 0.5})
assert cd.frozen_breach(CARD, {"pitch", "start"}) == ["start"]
assert ex.bundle_fields([{"index": 1, "start_delta": 1}, {"index": 2, "velocity": 70}]) == {"start", "velocity"}

parent = {"melody.motif_recurrence": 0.50, "melody.stepwise_ratio": 0.40, "harmony.scale_alignment": 0.80,
          "arrangement.role_separation": 0.30, "melody.pitch_entropy": 0.6, "melody.range_usage": 0.5}
# 2. Velocity-only: report-only label; the velocity points are reported.
o = cd.outcome(CARD, PLAN, parent, dict(parent), ["velocity"], {"expression.velocity_range": 0.969}, 0.00969)
assert "velocity_only" in o["labels"] and o["velocity_points"] == 0.969 and "card_missed" in o["labels"]
assert "gain_off_card" in o["labels"]
# 3. Timing-only from the edit fields, though scale_alignment moved by 1e-6; under decision 128 it is a label only.
timing_card = dict(CARD, terms=[{"metric": "harmony.scale_alignment", "direction": "up", "minimum": 1e-7}])
child = dict(parent, **{"harmony.scale_alignment": 0.800001})
o = cd.outcome(timing_card, PLAN, parent, child, ["start"], {}, 0.0075)
assert "timing_only" in o["labels"] and "card_met" in o["labels"] and o["better"], o
# 4. Met vs missed (063-s001 motif +0.0113 vs 0.01; 193-s002 role +0.0278 vs 0.03).
o = cd.outcome(CARD, PLAN, parent, dict(parent, **{"melody.motif_recurrence": 0.5113}), ["pitch"], {}, 0.002)
assert "card_met" in o["labels"] and o["terms"][0]["met"] and o["better"]
role = dict(CARD, terms=[{"metric": "arrangement.role_separation", "direction": "up", "minimum": 0.03}])
role.pop("chart_minimum_points")
o = cd.outcome(role, PLAN, parent, dict(parent, **{"arrangement.role_separation": 0.3278}), ["pitch"], {}, 0.00214)
assert "card_missed" in o["labels"] and not o["better"]
# 5. Hidden guards stay out of the editor's view; the hook guard (G1) is open and report-only (decision 136).
assert "guards" not in cd.editor_view(PLAN) and "guards" not in json.dumps(cd.editor_view(PLAN)["card"])
o = cd.outcome(CARD, PLAN, parent, dict(parent, **{"melody.motif_recurrence": 0.52}), ["pitch"], {}, 0.002)
assert "guard_open:G1" in o["labels"] and o["better"] and o["guards_hidden"]
o = cd.outcome(CARD, PLAN, parent, dict(parent, **{"melody.motif_recurrence": 0.52, "melody.range_usage": 0.4}),
               ["pitch"], {}, 0.002)
assert "guard_failed:G3" in o["labels"] and not o["better"]
o = cd.outcome(role, PLAN, parent, dict(parent, **{"arrangement.role_separation": 0.4, "melody.motif_recurrence": 0.4}),
               ["pitch"], {}, 0.01)
assert "guard_failed:G2" in o["labels"] and not o["better"]
# 6. The card is pinned: its digest is the sha256 of the canonical JSON and changes with one character.
canon = json.dumps(CARD, sort_keys=True, separators=(",", ":")).encode()
assert cd.digest(CARD) == hashlib.sha256(canon).hexdigest()
assert cd.digest(dict(CARD, question=CARD["question"] + "!")) != cd.digest(CARD)
assert ex.fingerprint(PLAN) != ex.fingerprint(variant(("card", "question"), "x"))
print("card_test: OK")
