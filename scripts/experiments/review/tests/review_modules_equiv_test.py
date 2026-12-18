"""MG-3699: the pure helpers of the review modules (chart_review, catalog_review, morph, deliver_review) and
experiment.py's edit_fields now run in mg_evidence review-serve. Every planted case below must give the same answer text
as the Python helpers gave before the move (review_modules_equiv.expected.json, recorded from the base revision named in
it). An answer is json.dumps text in insertion order; a tuple is a list, an exception {"raises": TYPE, "message": TEXT}.
check_patch's answer is its return value and the row it updated.

    python -I -B review_modules_equiv_test.py [BIN_DIR]                  compare the current helpers with the recording
    python -I -B review_modules_equiv_test.py --record OLD_DIR BASE_REV  write the answers of the modules in OLD_DIR
"""
import copy
import json
import os
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
EXPECTED = HERE / "review_modules_equiv.expected.json"


def note(pitch, start, duration=120, velocity=80):
    return dict(pitch=pitch, start=start, duration=duration, velocity=velocity)


def event(i, lane, section, start, pitch, duration=120, velocity=80, role=None, lead=False):
    return dict(id="%s%d-%d" % (lane, section, i), lane=lane, section=section, index=i, role=role, lead=lead,
                beat=1 + start / 480, start=start, pitch=pitch, duration=duration, velocity=velocity, channel=0,
                locked=[], bar=1, tick=start)


def cases():
    out = []
    add = lambda name, module, helper, *args: out.append((name, module, helper, args))
    cr = "chart_review"
    # match_cost: pairing by onset, same pitch first, ambiguity, gross additions and removals.
    add("match_cost.basic", cr, "match_cost", [note(60, 0), note(62, 240), note(67, 2000)],
        [note(60, 1, 150), note(64, 240, 120, 90), note(65, 960)])
    add("match_cost.ambiguous", cr, "match_cost", [note(60, 0)], [note(60, 2), note(60, 0, 130)])
    add("match_cost.near_other_pitch", cr, "match_cost", [note(60, 0)], [note(61, 1), note(62, 2)])
    add("match_cost.empty", cr, "match_cost", [], [])
    add("match_cost.tolerance0", cr, "match_cost", [note(60, 0)], [note(60, 1)], 0)
    add("match_cost.float_start", cr, "match_cost", [note(60, 0.5)], [note(60, 1.5, 120, 81)])
    add("match_cost.order_ties", cr, "match_cost", [note(62, 0), note(60, 0)], [note(61, 1), note(60, 0), note(62, 2)])
    add("match_cost.missing_start", cr, "match_cost", [dict(pitch=60)], [note(60, 0)])
    add("match_cost.missing_in_added", cr, "match_cost", [note(60, 0)], [dict(pitch=60, start=0)])
    # scope_cost: indexed readback, else onset pairing.
    indexed = dict(events=[dict(index=1, before=note(60, 0), after=note(62, 0)),
                           dict(index=2, before=note(64, 240), after=note(64, 250, 110, 70))],
                   omissions=[dict(index=3)], before_count=5, after_count=5, removed=[note(1, 1)], added=[])
    add("scope_cost.indexed", cr, "scope_cost", indexed)
    add("scope_cost.indexed_shrink", cr, "scope_cost", dict(indexed, after_count=2))
    add("scope_cost.indexed_no_omissions", cr, "scope_cost", {k: v for k, v in indexed.items() if k != "omissions"})
    add("scope_cost.missing_count", cr, "scope_cost", {k: v for k, v in indexed.items() if k != "after_count"})
    add("scope_cost.partial_events", cr, "scope_cost",
        dict(events=[dict(index=None, before=note(60, 0), after=note(61, 0))], removed=[note(60, 0)], added=[note(61, 0)]))
    add("scope_cost.no_events", cr, "scope_cost", dict(removed=[note(60, 0)], added=[note(60, 3)]))
    add("scope_cost.empty", cr, "scope_cost", {})
    add("scope_cost.event_missing_after_field", cr, "scope_cost",
        dict(events=[dict(index=1, before=note(60, 0), after=dict(pitch=60))], before_count=1, after_count=1))
    # expanded_cost
    cost = lambda c, a, r, amb=0, **f: dict(changed=c, added=a, removed=r, ambiguous_matches=amb,
                                           fields=dict(dict(pitch=0, start=0, release=0, velocity=0), **f))
    add("expanded_cost.lanes", cr, "expanded_cost", [dict(lane="B", cost=cost(2, 1, 0, 1, pitch=2)),
                                                       dict(lane="A", cost=cost(0, 0, 0)),
                                                       dict(lane="A", cost=cost(1, 0, 3, velocity=1)),
                                                       dict(lane="C", cost=cost(0, 0, 1))])
    add("expanded_cost.empty", cr, "expanded_cost", [])
    add("expanded_cost.over_cap", cr, "expanded_cost", [dict(lane="A", cost=cost(4000, 90, 7))])
    add("expanded_cost.at_cap", cr, "expanded_cost", [dict(lane="A", cost=cost(4000, 96, 0))])
    add("expanded_cost.missing_cost", cr, "expanded_cost", [dict(lane="A")])
    add("expanded_cost.missing_lane", cr, "expanded_cost", [dict(cost=cost(1, 0, 0))])
    add("expanded_cost.missing_field", cr, "expanded_cost", [dict(lane="A", cost=dict(cost(1, 0, 0), fields=dict(pitch=1)))])
    # compare: every status, metric deltas in the caller's order, lost and gained metrics.
    base = dict(chart=.80, midi=.70, chart_coverage=.9, midi_coverage=.8, excluded=["x"], basis="b", warnings=1,
                midi_sha256="m0", hard_gate=True)
    ref = dict(chart={"z.last": .5, "a.first": .25, "m.mid": .1}, midi={"r.one": .4, "b.two": .3})
    good = dict(base, chart=.82, midi=.71, midi_sha256="m1")
    add("compare.eligible", cr, "compare", base, ref, good,
        dict(chart={"z.last": .6, "a.first": .25, "m.mid": .2}, midi={"r.one": .4, "b.two": .35}))
    add("compare.hard_gate", cr, "compare", base, ref, dict(good, hard_gate=False), ref)
    add("compare.identical", cr, "compare", base, ref, dict(good, midi_sha256="m0"), ref)
    add("compare.warnings", cr, "compare", base, ref, dict(good, warnings=2), ref)
    add("compare.coverage", cr, "compare", base, ref, dict(good, chart_coverage=.95),
        dict(chart={"z.last": .5, "a.first": .25}, midi={"r.one": .4, "b.two": .3, "c.new": .2}))
    add("compare.no_gain", cr, "compare", base, ref, dict(good, midi=.70), ref)
    add("compare.int_scores", cr, "compare", dict(base, chart=1, midi=0), ref, dict(good, chart=1, midi=1), ref)
    add("compare.tiny_gain", cr, "compare", base, ref, dict(good, midi=.70 + 1e-10), ref)
    add("compare.metric_order", cr, "compare", base, dict(midi={"y": 1, "x": 2}, chart={"q": 1.5, "p": 0}),
        good, dict(midi={"x": 3, "y": 1.0}, chart={"p": 1, "q": 0.5}))
    add("compare.missing_score", cr, "compare", base, ref, {k: v for k, v in good.items() if k != "midi"}, ref)
    add("compare.missing_warnings", cr, "compare", {k: v for k, v in base.items() if k != "warnings"}, ref, good, ref)
    # check_patch: the row it updates and its return value.
    added = [note(36, 0, 120, 100), note(38, 10, 120, 20), note(42, 20), dict(pitch=46, start=5)]
    profile = dict(blocked_keys=[42, 49], floor_db=-40.0,
                   velocity_bands=[dict(key=38, low=1, high=40, db=-48.5), dict(key=36, low=1, high=127, db=-6),
                                   dict(key=38, low=41, high=127, db=-12)])
    add("check_patch.none", cr, "check_patch", dict(status="eligible", index=1), added, None)
    add("check_patch.blocked", cr, "check_patch", dict(status="eligible", index=1), added, profile)
    add("check_patch.quiet", cr, "check_patch", dict(status="eligible"), added, dict(profile, blocked_keys=[]))
    add("check_patch.allowed", cr, "check_patch", dict(status="eligible"), added,
        dict(allowed_keys=[36, 38], floor_db=-60, velocity_bands=[]))
    add("check_patch.not_eligible", cr, "check_patch", dict(status="identical MIDI"), added, profile)
    add("check_patch.empty_profile", cr, "check_patch", dict(status="eligible", patch_check="old", z=1), added, {})
    add("check_patch.unknown", cr, "check_patch", dict(status="eligible"), [note(40, 0, 120, 64)],
        dict(floor_db=-40, velocity_bands=[dict(key=41, low=1, high=127, db=0)]))
    add("check_patch.missing_pitch", cr, "check_patch", dict(status="eligible"), [dict(start=0)], None)
    add("check_patch.missing_floor", cr, "check_patch", dict(status="eligible"), [note(38, 0, 120, 20)],
        dict(velocity_bands=[dict(key=38, low=1, high=40, db=-48.5)]))
    add("check_patch.missing_status", cr, "check_patch", dict(index=2), [note(38, 0)], None)
    add("check_patch.band_missing_high", cr, "check_patch", dict(status="eligible"), [note(38, 0, 120, 20)],
        dict(floor_db=-40, velocity_bands=[dict(key=38, low=1)]))
    # near_ties
    rows = [dict(index=1, scores=dict(chart=.9, midi=.8, midi_sha256="a")), dict(index=2, scores=dict(chart=.895, midi=.9)),
            dict(index=3, scores=dict(chart=.7, midi=.79)), dict(index=4, scores=dict(chart=.9, midi=.8))]
    add("near_ties.some", cr, "near_ties", rows, [1, 2, 3, 4], .01)
    add("near_ties.empty", cr, "near_ties", rows, [], .01)
    add("near_ties.one", cr, "near_ties", rows, [3], .01)
    add("near_ties.zero_tol", cr, "near_ties", rows, [4, 1, 2], 0)
    add("near_ties.int_scores", cr, "near_ties", [dict(scores=dict(chart=1, midi=1)), dict(scores=dict(chart=1, midi=2))],
        [1, 2], 1)
    add("near_ties.missing", cr, "near_ties", [dict(scores=dict(chart=1))], [1, 1], 0)
    # omissions
    add("omissions.groups", cr, "omissions", [dict(section=1, lane="A", group="g1"), dict(section=2, lane="A"),
                                              dict(section=1, lane="B", group="g1"), dict(section=1, lane="A", group="g2")])
    add("omissions.empty", cr, "omissions", [])
    add("omissions.one", cr, "omissions", [dict(section=1)])
    add("omissions.all_same", cr, "omissions", [dict(section=1, lane="A"), dict(section=1, lane="A")])
    add("omissions.int_float_labels", cr, "omissions", [dict(section=1), dict(section=1.0), dict(section=2)])
    # name_overlap
    scope = dict(request=dict(notes=[note(60, 0), note(62, 120), note(60, 480), note(64, 960)]), begin_tick=1000)
    bundle = dict(bundle=[dict(section=1, index=1, start=470), dict(section=1, index=3, pitch=60),
                          dict(section=1, index=2, pitch=60, start=480), dict(lane="B", section=1, index=1),
                          dict(section=2, index=1), dict(section=1, index=9), dict(section=1, index=True),
                          dict(section=1, index=4, duration=10)])
    msg = "error: chart.write.overlap in lane A: pitch 60 at absolute tick 1480 overlaps"
    add("name_overlap.found", cr, "name_overlap", msg, bundle, "A", 1, scope)
    add("name_overlap.no_match", cr, "name_overlap", "something else", bundle, "A", 1, scope)
    add("name_overlap.not_bundle", cr, "name_overlap", msg, dict(morph={}), "A", 1, scope)
    add("name_overlap.not_dict", cr, "name_overlap", msg, ["bundle"], "A", 1, scope)
    add("name_overlap.newline", cr, "name_overlap", "chart.write.overlap\npitch 60 at absolute tick 1480", bundle, "A", 1, scope)
    add("name_overlap.second_line", cr, "name_overlap", "x\nchart.write.overlap: pitch 64 at absolute tick 1960", bundle, "A", 1, scope)
    add("name_overlap.no_pitch_hit", cr, "name_overlap", "chart.write.overlap pitch 70 at absolute tick 1", bundle, "A", 1, scope)
    add("name_overlap.lazy", cr, "name_overlap", "chart.write.overlap pitch x pitch 62 at absolute tick 5 pitch 60 at absolute tick 1480",
        bundle, "A", 1, scope)
    many = dict(bundle=[dict(section=1, index=1 + i % 2, pitch=60) for i in range(12)])
    add("name_overlap.many", cr, "name_overlap", msg, many, "A", 1, scope)
    add("name_overlap.parts", cr, "name_overlap", msg, dict(bundle=[dict(section=2, index=1)] * 600 + [dict(section=1, index=1)]),
        "A", 1, scope)
    add("name_overlap.missing_begin", cr, "name_overlap", msg, bundle, "A", 1, dict(request=scope["request"]))
    add("name_overlap.note_missing_pitch", cr, "name_overlap", msg, dict(bundle=[dict(section=1, index=1)]), "A", 1,
        dict(scope, request=dict(notes=[dict(start=0)])))
    # lead_selection
    req = dict(lane="L", scope_sha256="s" * 64, notes=[note(60, 0), note(67, 120), note(68, 240), note(72, 360)])
    lscope = dict(request=req, begin_tick=100)
    line = [[100, 60], [220, 67], [340, 68], [460, 72], [580, 60]]
    sel = dict(select="lead_moves_over_two", policy=dict(transpose=-12))
    add("lead_selection.default", cr, "lead_selection", sel, lscope, line, "L")
    add("lead_selection.map_keys", cr, "lead_selection", dict(sel, policy={"map_keys": {"67": 65, "60": 62}},
                                                              indices=[4, 2], scope_sha256="s" * 64), lscope, line, "L")
    add("lead_selection.float_line", cr, "lead_selection", sel, lscope, [[100.0, 60], [220.0, 67.0]], "L")
    add("lead_selection.wrong_select", cr, "lead_selection", dict(sel, select="x"), lscope, line, "L")
    add("lead_selection.wrong_lane", cr, "lead_selection", sel, lscope, line, "M")
    add("lead_selection.extra_key", cr, "lead_selection", dict(sel, extra=1), lscope, line, "L")
    add("lead_selection.two_policies", cr, "lead_selection", dict(sel, policy=dict(transpose=1, map_keys={})), lscope, line, "L")
    add("lead_selection.policy_not_dict", cr, "lead_selection", dict(sel, policy=["transpose"]), lscope, line, "L")
    add("lead_selection.stale", cr, "lead_selection", dict(sel, scope_sha256="t"), lscope, line, "L")
    add("lead_selection.dup", cr, "lead_selection", dict(sel, indices=[2, 2]), lscope, line, "L")
    add("lead_selection.range", cr, "lead_selection", dict(sel, indices=[5]), lscope, line, "L")
    add("lead_selection.bool_index", cr, "lead_selection", dict(sel, indices=[True]), lscope, line, "L")
    add("lead_selection.empty_indices", cr, "lead_selection", dict(sel, indices=[]), lscope, line, "L")
    add("lead_selection.no_targets", cr, "lead_selection", dict(sel, indices=[1]), lscope, line, "L")
    add("lead_selection.missing_select", cr, "lead_selection", dict(policy=dict(transpose=1)), lscope, line, "L")
    add("lead_selection.missing_sha", cr, "lead_selection", dict(sel, scope_sha256="s" * 64),
        dict(lscope, request={k: v for k, v in req.items() if k != "scope_sha256"}), line, "L")
    add("lead_selection.missing_begin", cr, "lead_selection", sel, dict(request=req), line, "L")
    # catalog_review.observations
    a1 = [event(1, "A", 1, 0, 60, 480, 90, "lead", True), event(2, "A", 1, 480, 67, 240, 40, "lead", True),
          event(3, "A", 1, 700, 72, 120, 100, "lead", True), event(4, "A", 1, 1000, 60, 200, 64, "lead", True)]
    b1 = [event(1, "B", 1, 0, 48, 960, 70, "bass"), event(2, "B", 1, 470, 55, 480, 85, "bass"),
          event(3, "B", 1, 1100, 36, 100, 30, "bass")]
    a2 = [event(1, "A", 2, 0, 62, 480, 95, "lead", True), event(2, "A", 2, 500, 74, 240, 20, "lead", True)]
    d1 = [event(1, "D", 1, -50, 38, 60, 127, None)]
    add("observations.all", "catalog_review", "observations", [a1, b1, a2, d1])
    add("observations.linked", "catalog_review", "observations", [a1, b1, a2, d1], ("bass",))
    add("observations.linked_none", "catalog_review", "observations", [a1, b1], ("pad",))
    add("observations.one_line", "catalog_review", "observations", [a2])
    add("observations.single_event", "catalog_review", "observations", [d1])
    add("observations.empty", "catalog_review", "observations", [])
    add("observations.missing_velocity", "catalog_review", "observations", [[dict(event(1, "A", 1, 0, 60), velocity=None)]])
    add("observations.missing_role", "catalog_review", "observations",
        [[{k: v for k, v in event(1, "A", 1, 0, 60).items() if k != "role"}]], ("x",))
    # morph.grid_diagnostics
    metres = [dict(start=0, numerator=4, denominator=4), dict(start=1920, numerator=6, denominator=8),
              dict(start=3360, numerator=4, denominator=4)]
    cands = [note(38, 0), note(38, 130), note(45, 2100), note(50, 2000), note(41, 4000), note(36, 4500),
             note(48, 4380), note(38, 5000)]
    for name in ("pc_brush_accents", "pc_tom_fill", "pc_phrase_boundary_fills", "tr_drum_fill", "other"):
        add("grid." + name, "morph", "grid_diagnostics", name, cands, metres, 5280)
    add("grid.tolerance", "morph", "grid_diagnostics", "pc_tom_fill", cands, metres, 5280, 10)
    add("grid.float_tolerance", "morph", "grid_diagnostics", "pc_brush_accents", cands, metres, 5280, 0.5)
    add("grid.no_candidates", "morph", "grid_diagnostics", "pc_tom_fill", [], metres, 5280)
    add("grid.one_metre", "morph", "grid_diagnostics", "pc_phrase_boundary_fills", cands, metres[:1], 1920)
    add("grid.five_metres", "morph", "grid_diagnostics", "pc_phrase_boundary_fills", cands,
        [dict(start=i * 1920, numerator=4, denominator=4) for i in range(5)], 9600)
    add("grid.zero_step", "morph", "grid_diagnostics", "pc_tom_fill", cands, [dict(start=0, numerator=4, denominator=4096)], 100)
    add("grid.missing_denominator", "morph", "grid_diagnostics", "tr_drum_fill", cands, [dict(start=0, numerator=4)], 100)
    add("grid.missing_pitch", "morph", "grid_diagnostics", "tr_drum_fill", [dict(start=0)], metres, 5280)
    # morph.choose_profiles
    controls = {"ex_z": ["velocity"], "ex_accent_shaping": ["velocity"], "ex_phrase_crescendo": ["velocity"], "ex_b": ["start"]}
    add("choose.both", "morph", "choose_profiles", controls, "both", None, [])
    add("choose.all", "morph", "choose_profiles", controls, "all", None, [dict(strategy="ex_b", strength=0.5)])
    add("choose.single", "morph", "choose_profiles", controls, "ex_b", None, [dict(strategy="ex_b", strength=1)])
    add("choose.focus", "morph", "choose_profiles", controls, "all", ["ex_b", "ex_z"], [dict(strategy="ex_z", strength=.25)])
    add("choose.focus_bad_strategy", "morph", "choose_profiles", controls, "ex_b", ["ex_b"], [])
    add("choose.focus_unknown", "morph", "choose_profiles", controls, "all", ["nope"], [])
    add("choose.focus_dup", "morph", "choose_profiles", controls, "both", ["ex_b", "ex_b"], [])
    add("choose.focus_empty", "morph", "choose_profiles", controls, "all", [], [])
    add("choose.pins_not_list", "morph", "choose_profiles", controls, "all", None, {})
    add("choose.pin_bad_strength", "morph", "choose_profiles", controls, "all", None, [dict(strategy="ex_b", strength=0)])
    add("choose.pin_bool", "morph", "choose_profiles", controls, "all", None, [dict(strategy="ex_b", strength=True)])
    add("choose.pin_extra", "morph", "choose_profiles", controls, "all", None, [dict(strategy="ex_b", strength=.5, x=1)])
    add("choose.pin_not_chosen", "morph", "choose_profiles", controls, "both", None, [dict(strategy="ex_b", strength=.5)])
    add("choose.too_many_pins", "morph", "choose_profiles", controls, "all", None, [dict(strategy="ex_b", strength=.5)] * 51)
    add("choose.unknown_single", "morph", "choose_profiles", controls, 7, None, [])
    # deliver_review.match
    catalogue = dict(entries=[dict(manual_review=True, evidence="g2", available={"e1": ["pitch"], "e2": []}),
                              dict(manual_review=False, evidence="g0", available={"e1": ["pitch"]}),
                              dict(manual_review=True, evidence="g1", available={"e3": ["velocity", "start"]}),
                              dict(manual_review=True, evidence="g2", available={"e2": ["start"]}),
                              dict(manual_review=True, evidence="g3", available={"e9": ["pitch"]})])
    ev_row = dict(evidence=[dict(events=[dict(index=1, id="e1", before=note(60, 0), after=note(62, 0)),
                                         dict(index=None, id="e3", before=note(60, 0), after=note(60, 5))]),
                            dict(events=[dict(index=2, id="e3", before=note(60, 0), after=note(60, 0, 120, 90)),
                                         dict(index=3, id="e2", before=note(60, 0), after=note(60, 0))])])
    add("match.found", "deliver_review", "match", catalogue, ev_row)
    add("match.no_evidence", "deliver_review", "match", catalogue, dict())
    add("match.missing_index", "deliver_review", "match", catalogue, dict(evidence=[dict(events=[dict(id="e1")])]))
    add("match.missing_after", "deliver_review", "match", catalogue,
        dict(evidence=[dict(events=[dict(index=1, id="e1", before=note(60, 0), after=dict(start=0))])]))
    add("match.missing_entries", "deliver_review", "match", {}, ev_row)
    # experiment.edit_fields
    ev_blocks = [dict(lane="A", section=1, events=[dict(changed_fields=["duration", "velocity"], before=note(60, 0),
                                                        after=note(60, 0, 100, 90)),
                                                   dict(changed_fields=["start", "odd"], before=dict(start=5), after={})]),
                 dict(lane="B", section=2, events=[], omissions=[1])]
    add("edit_fields.basic", "experiment", "edit_fields", dict(evidence=ev_blocks))
    add("edit_fields.none", "experiment", "edit_fields", dict())
    add("edit_fields.contacts", "experiment", "edit_fields",
        dict(evidence=[], semitones=dict(examples=[dict(lower_track="A", upper_track="B")])))
    add("edit_fields.end_release", "experiment", "edit_fields",
        dict(evidence=[dict(lane="A", section=1, events=[dict(changed_fields=["end", "release", "pitch"])])]))
    add("edit_fields.missing_lane", "experiment", "edit_fields",
        dict(evidence=[dict(section=1, events=[dict(changed_fields=["pitch"])])]))
    add("edit_fields.missing_events", "experiment", "edit_fields", dict(evidence=[dict(lane="A", section=1)]))
    add("edit_fields.bad_value", "experiment", "edit_fields",
        dict(evidence=[dict(lane="A", section=1, events=[dict(changed_fields=["pitch"], before=dict(pitch="x"))])]))
    add("edit_fields.missing_contact", "experiment", "edit_fields", dict(evidence=[], semitones=dict(examples=[{}])))
    # more edge cases: float counts and onsets, non-ASCII text, negative rank index, other inputs
    add("scope_cost.float_counts", cr, "scope_cost", dict(indexed, after_count=6.0))
    add("scope_cost.float_zero", cr, "scope_cost", dict(indexed, after_count=3.5, before_count=5))
    add("expanded_cost.floats", cr, "expanded_cost", [dict(lane="A", cost=cost(1.0, 0, 0, velocity=0.5))])
    add("compare.basis_differs", cr, "compare", base, ref, dict(good, basis="c"), ref)
    add("compare.excluded_order", cr, "compare", base, ref, dict(good, excluded=["x"]), ref)
    add("name_overlap.non_ascii", cr, "name_overlap", "\u00e9 chart.write.overlap \u2013 pitch 60 at absolute tick 1480",
        bundle, "A", 1, scope)
    add("name_overlap.default_lane", cr, "name_overlap", msg, dict(bundle=[dict(lane="A", section=1, index=3)]), "A", 1, scope)
    add("near_ties.negative_index", cr, "near_ties", rows, [0, 1], .5)
    add("lead_selection.indices_not_list", cr, "lead_selection", dict(sel, indices=2), lscope, line, "L")
    add("lead_selection.float_index", cr, "lead_selection", dict(sel, indices=[2.0]), lscope, line, "L")
    fl = [dict(event(1, "F", 1, 0, 60), start=10.5), dict(event(2, "F", 1, 130, 72), start=-7.25, duration=60.0)]
    add("observations.float_start", "catalog_review", "observations", [fl, b1])
    add("observations.str_sections", "catalog_review", "observations",
        [[dict(e, section="b") for e in a1], [dict(e, section="a") for e in a2]])
    add("grid.offbeat_metre", "morph", "grid_diagnostics", "pc_brush_accents", cands,
        [dict(start=0, numerator=3, denominator=4), dict(start=1440, numerator=6, denominator=8)], 3000)
    add("choose.focus_pins", "morph", "choose_profiles", controls, "both", ["ex_accent_shaping"],
        [dict(strategy="ex_accent_shaping", strength=1.0)])
    add("match.overwrite", "deliver_review", "match", catalogue,
        dict(evidence=[dict(events=[dict(index=1, id="e1", before=note(60, 0), after=note(62, 0)),
                                    dict(index=1, id="e1", before=note(60, 0), after=note(60, 0))])]))
    add("edit_fields.float", "experiment", "edit_fields",
        dict(evidence=[dict(lane="A", section=1, events=[dict(changed_fields=["velocity"], before=dict(velocity=1.5),
                                                              after=dict(velocity=1))])]))
    return out


def show(value):
    if isinstance(value, (set, frozenset)):
        return sorted(show(v) for v in value)
    if isinstance(value, (tuple, list)):
        return [show(v) for v in value]
    if isinstance(value, dict):
        return {k: show(v) for k, v in value.items()}
    return value


def answers(modules):
    found = {}
    for name, module, helper, args in cases():
        args = copy.deepcopy(args)
        try:
            value = getattr(modules[module], helper)(*args)
            # check_patch updates its row; the tuple check keeps the old type of the unmeasured pairs visible.
            value = show([value, args[0]]) if helper == "check_patch" else show(value)
            if helper == "check_patch":
                value.append([type(p).__name__ for p in args[0].get("patch_check", {}).get("unmeasured", [])]
                             if isinstance(args[0].get("patch_check"), dict) else None)
        except Exception as error:  # noqa: BLE001 - the exception type and text are part of the answer
            value = dict(raises=type(error).__name__, message=str(error))
        found[name] = json.dumps(value)
    return found


def load(folder):
    sys.path.insert(0, str(folder))
    import catalog_review, chart_review, deliver_review, experiment, morph  # noqa: E401,E402
    return dict(catalog_review=catalog_review, chart_review=chart_review, deliver_review=deliver_review,
                experiment=experiment, morph=morph)


if sys.argv[1:2] == ["--record"]:
    found = answers(load(Path(sys.argv[2]).resolve()))
    EXPECTED.write_text(json.dumps(dict(base_revision=sys.argv[3], answers=found), indent=1) + "\n", encoding="utf-8")
    print("recorded", len(found), "cases")
    sys.exit(0)

if len(sys.argv) > 1:
    os.environ["MG_BIN_DIR"] = str(Path(sys.argv[1]).resolve())
recorded = json.loads(EXPECTED.read_text(encoding="utf-8"))["answers"]
now = answers(load(HERE.parent))
assert set(now) == set(recorded), sorted(set(now) ^ set(recorded))
bad = [name for name in recorded if now[name] != recorded[name]]
for name in bad:
    print("DIFF", name, "\n  old:", recorded[name], "\n  new:", now[name])
assert not bad, "%d of %d cases differ" % (len(bad), len(recorded))
print("review_modules_equiv: OK (%d cases byte-identical)" % len(recorded))
