"""MG-3696: the experiment.py row helpers now run in mg_evidence review-serve. Every planted case below must give the
same answer text as the Python helpers gave before the move (rows_equiv.expected.json, recorded from the base revision
named in it). An answer is json.dumps text in insertion order; a set is a sorted list, a tuple a list, an exception
{"raises": TYPE, "message": TEXT}.

    python -I -B rows_equiv_test.py [BIN_DIR]                  compare the current helpers with the recorded answers
    python -I -B rows_equiv_test.py --record OLD_DIR BASE_REV  write the answers of OLD_DIR/experiment.py
"""
import copy
import json
import os
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
EXPECTED = HERE / "rows_equiv.expected.json"


def scored(**extra):
    row = dict(id="r", state="completed", scores=dict(chart=.91, midi=.85, midi_sha256="m1", hard_gate=True),
               delta=dict(chart=.01, midi=.02), dual=True, strict=True, eligible=True, status="eligible", control=False,
               contacts=0, coverage=dict(chart=dict(lost=[]), midi=dict(lost=[])), effects=["e1"], metrics="k1",
               source_sha256="s1", cached=False, comparable=True, terms=["t"], lead_track="L")
    row.update(extra)
    return row


def cases():
    out = []
    add = lambda name, helper, *args: out.append((name, helper, args))
    # routes: order by (round, id); every refusal.
    add("routes.order", "routes", [dict(id="b"), dict(id="a", round=2, when=dict(b="dual")), dict(id="c", control=True)])
    add("routes.empty", "routes", [])
    add("routes.not_list", "routes", {"id": "a"})
    add("routes.bad_id", "routes", [dict(id="a b")])
    add("routes.dup_id", "routes", [dict(id="a"), dict(id="a")])
    add("routes.bad_round", "routes", [dict(id="a", round=4)])
    add("routes.bool_round", "routes", [dict(id="a", round=True)])
    add("routes.bad_control", "routes", [dict(id="a", control=1)])
    add("routes.when_not_dict", "routes", [dict(id="a", when=["b"])])
    add("routes.when_later", "routes", [dict(id="a", when=dict(b="dual")), dict(id="b")])
    add("routes.when_unknown_pred", "routes", [dict(id="a"), dict(id="b", round=2, when=dict(a="maybe"))])
    add("routes.missing_id", "routes", [dict(round=1)])
    # observed
    add("observed.pending", "observed", dict(state="pending"))
    add("observed.refused_unscored", "observed", dict(state="completed"))
    add("observed.full", "observed", scored(contacts=2, coverage=dict(chart=dict(lost=["x"]))))
    add("observed.tie_nogain", "observed", dict(state="completed", scores={}, dual=False, strict=False,
                                                delta=dict(chart=0, midi=0), status="both scores must improve",
                                                eligible=False, coverage={}))
    add("observed.loss_refused", "observed", scored(delta=dict(chart=-.01, midi=.02), eligible=False, status="x", dual=0))
    add("observed.identical", "observed", scored(status="identical MIDI", strict=False))
    add("observed.missing_dual", "observed", dict(state="completed", scores={}))
    # conditions: alias, pending, failed, invalid, unmet, unknown prior.
    done = scored()
    rows = dict(A=done, B=dict(state="invalid"), C=dict(state="pending"), D=dict(state="skipped"),
                E=dict(state="alias", alias="A"), F=dict(state="failed"), G=scored(delta=dict(chart=-.1, midi=.2)))
    for name, when in (("met", dict(A="dual")), ("unmet", dict(A="loss")), ("invalid", dict(B="refused")),
                       ("pending", dict(C="dual")), ("skipped", dict(D="dual")), ("alias", dict(E="dual")),
                       ("failed", dict(F="dual")), ("mixed", dict(G="loss", C="dual", A="contact", F="x")),
                       ("none", {}), ("unknown_key", dict(Z="dual"))):
        add("conditions." + name, "conditions", dict(when=when), rows)
    add("conditions.no_when", "conditions", dict(id="x"), rows)
    # choose: ties keep input order, distinct MIDI, strict and useful, effect spread for the third pick.
    pool = [scored(id="r1", delta=dict(chart=.02, midi=.02), effects=["a"]),
            scored(id="r0", delta=dict(chart=.02, midi=.02), effects=["a"], scores=dict(chart=.91, midi=.85, midi_sha256="m2", hard_gate=True)),
            scored(id="r2", delta=dict(chart=.01, midi=.05), effects=["b"], scores=dict(chart=.91, midi=.85, midi_sha256="m3", hard_gate=True)),
            scored(id="r3", delta=dict(chart=.01, midi=.05), effects=["c", "d"], scores=dict(chart=.91, midi=.85, midi_sha256="m4", hard_gate=True)),
            scored(id="r4", delta=dict(chart=.03, midi=.01), strict=False, scores=dict(chart=.91, midi=.85, midi_sha256="m5", hard_gate=True)),
            scored(id="r5", control=True, scores=dict(chart=.91, midi=.85, midi_sha256="m6", hard_gate=True)),
            scored(id="r6", useful=False, delta=dict(chart=.5, midi=.5), scores=dict(chart=.91, midi=.85, midi_sha256="m7", hard_gate=True)),
            scored(id="r7", eligible=False), dict(id="r8", state="pending", control=False)]
    add("choose.top2", "choose", pool)
    add("choose.top3", "choose", pool, 3)
    add("choose.top1", "choose", pool, 1)
    add("choose.dup_midi", "choose", [scored(id="x"), scored(id="y")])
    add("choose.empty", "choose", [])
    # account
    acc = [scored(id="a1"), scored(id="a2", cached=True, delta=dict(chart=0, midi=0), status="both scores must improve",
                                   eligible=False, strict=False, control=True),
           dict(id="a3", state="alias", alias="a1", control=False), dict(id="a4", state="invalid", control=False),
           dict(id="a5", state="pending", control=False), dict(id="a6", state="failed", control=False),
           dict(id="a7", state="skipped", control=False),
           scored(id="a8", scores=dict(chart=.91, midi=.85, midi_sha256="m9", hard_gate=True), effects=["e2", "e3"],
                  metrics="k2", source_sha256="s2", comparable=False, dual=False)]
    add("account.mixed", "account", acc)
    add("account.empty", "account", [])
    add("account.inconsistent", "account", [dict(id="z", state="weird", control=False)])
    add("account.int_float_scores", "account", [scored(id="i1", scores=dict(chart=1, midi=1, midi_sha256="m")),
                                               scored(id="i2", scores=dict(chart=1.0, midi=1.0, midi_sha256="m"))])
    # check_groups
    ids = ["P", "S1", "S2"]
    add("check_groups.ok", "check_groups", [dict(id="g", primary="P", members=["S1", "S2"], required=["S1"])], ids)
    add("check_groups.empty", "check_groups", [], ids)
    for name, bad in (("not_list", {}), ("bad_primary", [dict(id="g", primary="X", members=[])]),
                      ("primary_member", [dict(id="g", primary="P", members=["P"])]),
                      ("required_not_member", [dict(id="g", primary="P", members=["S1"], required=["S2"])]),
                      ("extra_key", [dict(id="g", primary="P", extra=1)]),
                      ("dup", [dict(id="g", primary="P"), dict(id="g", primary="P")]),
                      ("bad_id", [dict(id="g h", primary="P")]), ("int_id", [dict(id=5, primary="P")]),
                      ("missing_id", [dict(primary="P")]), ("members_not_list", [dict(id="g", primary="P", members="S1")]),
                      ("too_many", [dict(id="g%d" % i, primary="P") for i in range(65)])):
        add("check_groups." + name, "check_groups", bad, ids)
    # group_results
    g = [dict(id="g", primary="P", members=["S2", "S1"], required=["S1"])]
    loss = scored(delta=dict(chart=-.01, midi=-.01))
    add("group_results.qualified", "group_results", g, dict(P=scored(strict=True), S1=loss, S2=dict(state="failed")))
    add("group_results.unresolved", "group_results", g, dict(P=scored(), S1=dict(state="pending"), S2=scored()))
    add("group_results.complete", "group_results", g, dict(P=dict(state="alias", alias="Q"), Q=scored(strict=False),
                                                          S1=scored(), S2=dict(state="alias", alias="S1")))
    add("group_results.skipped_required", "group_results", g, dict(P=dict(state="failed"), S1=dict(state="skipped"), S2=scored()))
    add("group_results.missing_row", "group_results", g, dict(P=scored()))
    add("group_results.none", "group_results", [], {})
    # record and link_records (10A synthetic numbers: O=(0.890,0.840), S=(0.899,0.845)).
    def final(chart, midi, src="f", **extra):
        row = dict(source_sha256=src, scores=dict(chart=chart, midi=midi, midi_sha256="m", hard_gate=True), terms=["t"],
                   lead_track="L", comparable=True, strict=True, delta=dict(chart=chart - .899, midi=midi - .845))
        row.update(extra)
        return row
    O = dict(scores=dict(chart=.890, midi=.840), terms=["t"], track="L", role="original")
    for name, row, base, floor in (("step_pass", final(.901, .846), None, 1e-9), ("step_loss", final(.901, .843), None, 1e-9),
                                   ("orig_pass", final(.901, .846), O, 1e-9), ("orig_lead", final(.901, .846), dict(O, track="X"), 1e-9),
                                   ("orig_threshold", final(.90, .846), O, 1e-9), ("orig_no_role", final(.95, .9), dict(O, role=None), 0),
                                   ("orig_default_role", final(.95, .9), {k: O[k] for k in ("scores", "terms", "track")}, 0),
                                   ("terms_int_float", final(.95, .9, terms=[1]), dict(O, terms=[1.0]), 0),
                                   ("terms_bool", final(.95, .9, terms=[True]), dict(O, terms=[1]), 0),
                                   ("comparable_one", final(.95, .9, comparable=1), O, 0),
                                   ("hard_gate_missing", final(.95, .9, scores=dict(chart=.95, midi=.9, midi_sha256="m")), O, 0),
                                   ("int_scores", final(1, 1, scores=dict(chart=1, midi=1, midi_sha256="m", hard_gate=True)), dict(O, scores=dict(chart=0, midi=0)), 0),
                                   ("strict_missing", {k: v for k, v in final(.95, .9).items() if k != "strict"}, None, 0),
                                   ("missing_source", {k: v for k, v in final(.95, .9).items() if k != "source_sha256"}, O, 0)):
        add("record." + name, "record", row, base, floor)
    add("link_records.pass", "link_records", dict(parent="original", final=dict(source_sha256="f", midi_sha256="m"), strict=True),
        dict(parent="parent", final=dict(source_sha256="f", midi_sha256="m"), strict=True))
    add("link_records.fail_both", "link_records", dict(parent="original", final=dict(source_sha256="f", midi_sha256="m"), strict=False),
        dict(parent="parent", final=dict(source_sha256="g", midi_sha256="m"), strict=0))
    # key_status, term_values, term_points, bundle_fields
    bounds = dict(bounds=dict(chart=dict(bottlenecks=[dict(metric="z.m", value=.5, contribution=.25),
                                                      dict(metric="a.m", value=1, contribution=3),
                                                      dict(metric="z.m", value=.7, contribution=.125)])))
    add("key_status.declared", "key_status", dict(key_estimate=dict(status="declared")))
    add("key_status.no_status", "key_status", dict(key_estimate={}))
    add("key_status.not_dict", "key_status", dict(key_estimate="C"))
    add("key_status.none", "key_status", {})
    add("term_values.order", "term_values", bounds)
    add("term_values.none", "term_values", {})
    add("term_points.order", "term_points", bounds)
    add("term_points.none", "term_points", dict(bounds={}))
    add("bundle_fields.all", "bundle_fields", [dict(index=1, start_delta=1), dict(index=2, velocity=70, octaves=1),
                                               dict(release_ticks=3), dict(duration=4), dict(accent_from=2), dict(pitch=60)])
    add("bundle_fields.none", "bundle_fields", [dict(index=1)])
    add("bundle_fields.empty", "bundle_fields", [])
    # Python value rules at the edges: str concatenation with a non-str, float sums, empty deltas, float top.
    add("link_records.parent_none", "link_records", dict(parent=None, final=dict(source_sha256="f", midi_sha256="m"), strict=False),
        dict(parent="parent", final=dict(source_sha256="f", midi_sha256="m"), strict=True))
    add("conditions.int_predicate", "conditions", dict(when=dict(A=5)), rows)
    add("term_points.text", "term_points", dict(bounds=dict(chart=dict(bottlenecks=[dict(metric="m", contribution="x")]))))
    add("term_points.bool", "term_points", dict(bounds=dict(chart=dict(bottlenecks=[dict(metric="m", contribution=True)]))))
    add("choose.float_top", "choose", pool, 2.5)
    add("routes.int_signal", "routes", [dict(id="a"), dict(id="b", round=2, when=dict(a=1))])
    add("routes.float_round", "routes", [dict(id="a", round=1.0)])
    add("observed.empty_delta", "observed", scored(delta={}))
    add("observed.bool_delta", "observed", scored(delta=dict(chart=True, midi=0)))
    add("account.float_control", "account", [scored(id="c1", control=1.0), scored(id="c2", control=True,
                                                    scores=dict(chart=.5, midi=.5, midi_sha256="z"))])
    add("account.string_effects", "account", [scored(id="s1", effects="ab"), scored(id="s2", effects=["a", "b"],
                                                     scores=dict(chart=.5, midi=.5, midi_sha256="z"))])
    add("account.missing_state", "account", [scored(id="x"), dict(id="y", alias="x")])
    add("record.int_float_delta", "record", final(1, 1, scores=dict(chart=1, midi=1.0, midi_sha256="m", hard_gate=True)),
        dict(O, scores=dict(chart=True, midi=0)), 0)
    add("group_results.dup_member", "group_results", [dict(id="g", primary="P", members=["S1", "S1"])],
        dict(P=scored(), S1=scored()))
    add("check_groups.bool_id", "check_groups", [dict(id=True, primary="P"), dict(id=1, primary="P")], ids)
    add("check_groups.none_primary", "check_groups", [dict(id="g")], ids)
    return out


def show(value):
    if isinstance(value, (set, frozenset)):
        return sorted(show(v) for v in value)
    if isinstance(value, tuple):
        return [show(v) for v in value]
    if isinstance(value, list):
        return [show(v) for v in value]
    if isinstance(value, dict):
        return {k: show(v) for k, v in value.items()}
    return value


def answers(ex):
    found = {}
    for name, helper, args in cases():
        try:
            value = show(getattr(ex, helper)(*copy.deepcopy(args)))
        except Exception as error:  # noqa: BLE001 - the exception type and text are part of the answer
            value = dict(raises=type(error).__name__, message=str(error))
        found[name] = json.dumps(value)
    return found


if sys.argv[1:2] == ["--record"]:
    sys.path.insert(0, str(Path(sys.argv[2]).resolve()))
    import experiment as old  # noqa: E402
    EXPECTED.write_text(json.dumps(dict(base_revision=sys.argv[3], answers=answers(old)), indent=1) + "\n", encoding="utf-8")
    print("recorded", len(cases()), "cases")
    sys.exit(0)

if len(sys.argv) > 1:
    os.environ["MG_BIN_DIR"] = str(Path(sys.argv[1]).resolve())
sys.path.insert(0, str(HERE.parent))
import experiment as ex  # noqa: E402

recorded = json.loads(EXPECTED.read_text(encoding="utf-8"))["answers"]
now = answers(ex)
assert set(now) == set(recorded), sorted(set(now) ^ set(recorded))
bad = [name for name in recorded if now[name] != recorded[name]]
for name in bad:
    print("DIFF", name, "\n  old:", recorded[name], "\n  new:", now[name])
assert not bad, "%d of %d cases differ" % (len(bad), len(recorded))
print("rows_equiv: OK (%d cases byte-identical)" % len(recorded))
