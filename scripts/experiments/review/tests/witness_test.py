"""MG-3641 witness margins at their exact limits (eng-r7-p2): HD1 0.5 passes, pcset30 0.30 fails, held_ratio 1.25
passes, legato at equal duration passes, RG7 at +-7 passes, E1 at -0.2 passes, gain and goal fail at zero slack.

Synthetic guard results only (the guards themselves are tested in register_test.py and entropy_rule_test.py); the
witness copies each guard's own pass/fail and adds comparator, boundary, slack and at_bound.

    python -I -B witness_test.py
"""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import accept  # noqa: E402

ev = accept.ev
LANE = "21 Strings"


def verdict(chart=0.95, gain=0.01):
    rec = lambda ref: dict(reference=ref, delta=dict(chart=gain, midi=gain), terms_changed=dict(chart=[], midi=[]),
                           full_terms_changed=[])
    pair = dict(source="a" * 64, midi="b" * 64)
    return dict(e1=dict(lead="13 Clavinet", registration=dict(status="new"), flags=[]), records=[rec("parent"), rec("original")],
                scores=dict(final=dict(chart=chart, midi=0.9)), hashes=dict(final=pair, parent=pair, original=pair),
                reader_sha256="c" * 64, rules_stamp=accept.RULES_STAMP, rule_hashes={}, category="171-none")


def guards(share=0.3, pc=0.1, ratio=1.0, longer=0, low=0, high=0, shift=0.0):
    hd_codes = (["harmony_same_interval"] if share > 0.5 else []) + (["harmony_pcset"] if pc >= 0.30 else [])
    reg_codes = (["register_out_of_range"] if low < 0 or high < 0 else []) + (["register_median_shift"] if abs(shift) > 7 else [])
    return dict(
        register=dict(lanes={LANE: dict(o_min=50, o_max=70, cand_min=50 - low, cand_max=70 + high,
                                         shift=shift, codes=reg_codes)}),
        harmony_drift=dict(lanes={LANE: dict(same_interval_share=share, new_pc_share=pc, notes=10, unmatched=0, codes=hd_codes)},
                           bass_line={}, bass_line_provenance="test"),
        legato=dict(lanes={"13 Clavinet": dict(ratio=1.0, longer_than_o=longer, largest_stretch=0,
                                               codes=["legato_stretch"] if longer else []),
                           LANE: dict(ratio=ratio, codes=["legato_ratio"] if ratio > 1.25 else [])}),
        silent=None, lengths=dict(lanes={}))


def witness(v=None, g=None, delta=0.0):
    e = ev.entropy_check(0.5 + delta, 0.5)
    return accept.witness(v or verdict(), g or guards(), e, (dict(ev.HARMONY_RULE), dict(ev.LEGATO_RULE), dict(ev.REGISTER_RULE)))


def one(w, guard, lane=LANE, side=None):
    return next(x for x in w["margins"][guard] if x.get("lane") == lane and x.get("side") == side)


w = witness(g=guards(share=0.5))
hd = one(w, "HD1")
assert hd["boundary"] == "inclusive" and hd["at_bound"] and hd["passes"] and hd["status"] == "proven", hd
assert w["binding_guards"] == ["HD1"] and w["binding_kind"] == "least_slack", w["binding_guards"]

w = witness(g=guards(pc=3 / 10))
pc = one(w, "pcset30")
assert pc["boundary"] == "exclusive" and pc["at_bound"] and not pc["passes"] and pc["status"] == "failed", pc
assert w["guard_status"]["pcset30"] == "failed" and w["binding_guards"] == ["pcset30"] and w["binding_kind"] == "failing"
assert w["first_unresolved_guard"] == "pcset30"

w = witness(g=guards(ratio=5 / 4))
hr = one(w, "held_ratio")
assert hr["at_bound"] and hr["passes"] and hr["boundary"] == "inclusive", hr

w = witness(g=guards(longer=0))
lg = one(w, "legato", "13 Clavinet")
assert lg["boundary"] == "count" and lg["slack"] is None and lg["passes"] and not lg["at_bound"]
assert "legato" not in w["binding_guards"]    # a count guard at zero never binds

w = witness(g=guards(shift=7.0))
md = one(w, "RG7", side="median")
assert md["at_bound"] and md["passes"], md

w = witness(delta=-0.2)
e1 = w["margins"]["E1"][0]
assert e1["observed"] == -0.2 and e1["at_bound"] and e1["passes"] and e1["status"] == "proven", e1
assert "E1" in w["binding_guards"]

w = witness(v=verdict(chart=0.90, gain=1e-9))
assert all(not x["passes"] and x["at_bound"] for x in w["margins"]["gain"]), w["margins"]["gain"]
goal = w["margins"]["goal"][0]
assert goal["at_bound"] and not goal["passes"] and goal["observed"] == repr(0.90)
assert w["binding_kind"] == "failing" and set(w["binding_guards"]) == {"gain", "goal"}

# Exclusive limits keep full precision: just above the floor passes and is never at_bound.
w = witness(v=verdict(gain=1e-9 + 1e-13))
assert all(x["passes"] and not x["at_bound"] and x["slack"] > 0 for x in w["margins"]["gain"]), w["margins"]["gain"]

# E1 with a tolerance in the rule (unrounded delta against -max_drop - tolerance): the comparator says so.
e = dict(ev.entropy_check(0.3, 0.5), rule=dict(ev.E1_RULE, tolerance=1e-12))
w = accept.witness(verdict(), guards(), e, (dict(ev.HARMONY_RULE), dict(ev.LEGATO_RULE), dict(ev.REGISTER_RULE)))
e1 = w["margins"]["E1"][0]
assert e1["passes"] and e1["at_bound"] and e1["tolerance"] == 1e-12 and "- 1e-12" in e1["comparator"], e1

# The id pins the comparators: the same values with another limit give another id.
a, b = witness(), witness()
assert a["id"] == b["id"] and len(a["id"]) == 64
rule = dict(ev.HARMONY_RULE, same_interval_share=0.6)
c = accept.witness(verdict(), guards(), ev.entropy_check(0.5, 0.5), (rule, dict(ev.LEGATO_RULE), dict(ev.REGISTER_RULE)))
assert c["id"] != a["id"]
assert a["guard_status"]["silent"] == "missing" and a["guard_status"]["length"] == "proven"
print("witness_test: OK")
