"""MG-3626: the experiment target card. Pure checks of research's six acceptance tests, updated for decision 128."""
import copy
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
assert "no card menu" in refused(PLAN, weights="rock")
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
import review_evidence as ev  # noqa: E402  (hashing through mg_evidence review-serve, MG-3618)
assert cd.digest(CARD) == ev.bytes_hash(ev.canonical(CARD, "compact-ascii").encode())
assert cd.digest(dict(CARD, question=CARD["question"] + "!")) != cd.digest(CARD)
assert ex.fingerprint(PLAN) != ex.fingerprint(variant(("card", "question"), "x"))
# Research review of b960f0b50: pending sound, G3 not measured, missing terms, split timing labels, hookguard, register.
sound_card = dict(CARD, sound={"required": True})
o = cd.outcome(sound_card, PLAN, parent, dict(parent, **{"melody.motif_recurrence": 0.52}), ["pitch"], {}, 0.002)
assert o["better"] == "pending_sound"
thin = {k: v for k, v in parent.items() if k != "melody.range_usage"}
o = cd.outcome(CARD, PLAN, thin, dict(thin, **{"melody.motif_recurrence": 0.52}), ["pitch"], {}, 0.002)
assert {"id": "G3", "metric": "melody.range_usage", "status": "not_measured", "blocking": False} in o["guards"]
o = cd.outcome(CARD, PLAN, parent, {k: v for k, v in parent.items() if k != "melody.motif_recurrence"}, ["pitch"])
assert "term_missing:melody.motif_recurrence" in o["labels"] and o["terms"][0]["delta"] is None
for fields, label in ((["start"], "timing_only"), (["release"], "length_only"), (["start", "release"], "timing_and_length")):
    assert label in cd.outcome(CARD, PLAN, parent, parent, fields)["labels"]
o = cd.outcome(CARD, PLAN, parent, dict(parent, **{"melody.motif_recurrence": 0.52}), ["pitch"], {}, 0.002,
               hook={"verdict": "fail"})
assert {"id": "G1", "status": "fail", "blocking": False} == {k: o["guards"][0][k] for k in ("id", "status", "blocking")}
assert o["better"] is True and "guard_failed:G1" in o["labels"]          # decision 136: a lost hook still counts
assert o["register"] == "not determinable from the edit data"
assert "register" in cd.outcome(CARD, PLAN, parent, parent, ["pitch"], register=True)["labels"]
assert "level_changed" in cd.outcome(CARD, PLAN, parent, dict(parent, **{"expression.velocity_range": .6}),
                                     ["pitch", "velocity"])["labels"]

# MG-3636 industrial card (proposal section 4; fixtures 7, 8 and 9).
IND = copy.deepcopy(PLAN)
IND["card"].pop("allowed_to_fall")
for metric in ("expression.velocity_range", "rhythm.accent_alignment", "rhythm.groove_consistency", "rhythm.meter_coherence"):
    IND["card"]["terms"][0]["metric"] = metric
    assert "reported only" in refused(IND, weights="industrial")
for metric in sorted(cd.MENU["industrial"]):
    IND["card"]["terms"][0]["metric"] = metric
    assert refused(IND, weights="industrial") is None
assert cd.lane_breach(CARD, "industrial", [{"lane": "METAL", "index": 3, "pitch": 61}], "LEAD") == ["locked_lanes: METAL"]
assert cd.lane_breach(CARD, "industrial", [{"lane": "GTR", "index": 1, "start_delta": 1}], "LEAD") == \
    ["riff lane GTR keeps its attack times (start frozen)"]
assert cd.lane_breach(CARD, "industrial", [{"lane": "LEAD", "index": 1, "start_delta": 1}], "LEAD") == []
assert cd.lane_breach(CARD, "funk", [{"lane": "METAL", "index": 3}], "GTL") == []
scale = dict(CARD, terms=[{"metric": "harmony.scale_alignment", "direction": "up", "minimum": .01}])
for status in ("estimated", "unknown", None):
    try:
        cd.check_terms(scale, parent, "industrial", status)
    except ValueError as error:
        assert error.args[0].startswith("I1:")
    else:
        raise AssertionError("undeclared key accepted")
cd.check_terms(scale, parent, "industrial", "declared")
gate = dict(passed=False, reasons=["guitar below standard range"], drop_tuning_only=True)
o = cd.outcome(CARD, PLAN, parent, dict(parent, **{"melody.motif_recurrence": 0.52}), ["pitch"], {}, 0.002,
               weights="industrial", key_status=["declared", "declared"], sections=[["A", 8], ["A", 8]], midi_gate=gate)
ids = {g["id"]: g for g in o["guards"]}
assert ids["I1"]["status"] == "pass" and ids["I9"]["status"] == "pass" and ids["I7"]["status"] == "open"
assert ids["I4"]["blocking"] is False and ids["I9"]["blocking"] is False and "guard_open:I7" in o["labels"]
assert o["midi_gate"] == gate and "guard_failed:I8" not in o["labels"] and o["better"] is True
o = cd.outcome(CARD, PLAN, parent, parent, ["pitch"], weights="industrial", sections=[["A", 8], ["A", 4, "B", 4]])
assert "guard_failed:I9" in o["labels"]
print("card_test: OK")
