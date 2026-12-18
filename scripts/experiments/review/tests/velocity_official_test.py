"""MG-3702 (owner decision 242): the official CHART reading holds expression.velocity_range at O. Synthetic inputs only:
planted scorer documents, and the repository's funk fixture with one velocity-only edit for the end-to-end verdict."""
import copy
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

folder = Path(sys.argv[1]).resolve()
here = Path(__file__).resolve().parents[1]
root = here.parents[2]
sys.path.insert(0, str(here))
import accept

VR, W = accept.VR_TERM, 1 / 13


def doc(chart, vr=None, weight=W):
    terms = {"melody.stepwise_ratio": dict(value=0.5, weight=W, contribution=0.5 * W)}
    if vr is not None:
        terms[VR] = dict(value=vr, weight=weight, contribution=vr * (weight or 0))
    return {"chart": dict(score=chart, terms=terms)}


# 1. Widened step: raw 0.905 crosses, official holds 0.70 at O's 0.55 and does not.
o = doc(0.89, 0.55)
r = accept.official_reading(doc(0.905, 0.70), o, "999-s001", "a" * 64)
assert r["status"] == "held at O" and abs(r["chart"] - (0.905 - W * 0.15)) < 1e-15 and not r["above_goal"], r
assert r["vr_eff"] == 0.55 and r["weight"] == W and r["o_scorer_sha256"] == "a" * 64 and r["term"] == VR
d184, cap = r["record_only"]["decision_184"], r["record_only"]["cap05"]
assert d184 == dict(label="record-only", chart=0.905, above_goal=True, grandfathered=False, note=None), d184
assert cap["label"] == "record-only" and abs(cap["chart"] - (0.905 - (W * 0.15 - 0.005))) < 1e-15 and not cap["above_goal"]

# 2. A velocity-only edit cannot flip the official verdict: 20 widenings of a step whose raw CHART rises with the term.
for base, vr_o in ((0.899, 0.55), (0.901, 0.55), (0.85, 0.30)):
    ref = accept.official_reading(doc(base, vr_o), doc(0.80, vr_o))
    flips = 0
    for k in range(1, 21):
        vs = vr_o + (1.0 - vr_o) * k / 20
        x = accept.official_reading(doc(base + W * (vs - vr_o), vs), doc(0.80, vr_o))
        flips += x["above_goal"] != ref["above_goal"]
        assert abs(x["chart"] - ref["chart"]) < 1e-12 and x["status"] == "held at O", (base, k, x)
    assert flips == 0, (base, flips)

# 3. Step == O and 4. a narrowed step: official equals raw exactly (a narrowing keeps its loss).
for vs in (0.55, 0.40):
    x = accept.official_reading(doc(0.91, vs), o)
    assert x["chart"] == x["raw_chart"] == 0.91 and x["status"] == "not widened" and x["above_goal"], x
    assert x["record_only"]["cap05"]["chart"] == 0.91 and x["vr_eff"] == vs

# 5. A profile without the term (industrial-v2): official = raw, no error, cap05 = raw.
for a, b in ((doc(0.93), doc(0.80)), (doc(0.93, 0.9), doc(0.80)), (doc(0.93, 0.9, None), doc(0.80, 0.5))):
    x = accept.official_reading(a, b)
    assert x["status"] == "velocity_range absent" and x["chart"] == 0.93 and x["record_only"]["cap05"]["chart"] == 0.93, x
    assert x["vr_step"] is None and x["weight"] is None and x["above_goal"]

# 6. A weight that differs between the step and O is a scorer fault, never a chosen weight.
try:
    accept.official_reading(doc(0.9, 0.7), doc(0.8, 0.5, 1 / 12))
    raise AssertionError("weight mismatch accepted")
except accept.Error as e:
    assert "weight differs" in str(e)

# 7. Grandfathered steps: decision 184 is flagged, the official reading still applies.
x = accept.official_reading(doc(0.905, 0.70), o, "076-s008")
assert x["record_only"]["decision_184"]["note"] == "grandfathered (decision 184)" and not x["above_goal"]
assert accept.official_reading(doc(0.905, 0.70), o, None, None, "grandfathered")["record_only"]["decision_184"]["grandfathered"]
assert "VRO_242" in accept.rule_table() and accept.rule_modes()["VRO_242"] == (True, True)

# 8. End to end through verdict(): the funk fixture as O and one velocity-only edit as the step, with planted scores
# (the real scorer documents, CHART and velocity_range values replaced) so the raw CHART crosses only by widening.
cli = folder / "midigenesis.exe"
sha = accept.ev.file_hash
with tempfile.TemporaryDirectory() as tmp:
    tmp = Path(tmp)
    pairs = {}
    text = (root / "tests/fixtures/chart/funk-002.mgchart").read_text(encoding="utf-8")
    for name, body in (("O", text), ("step", text.replace("M @68 F#4 8 A4 8", "M @30 F#4 8 A4 8", 1))):
        assert body != text or name == "O"
        src, mid = tmp / (name + ".mgchart"), tmp / (name + ".mid")
        src.write_text(body, encoding="utf-8", newline="")
        subprocess.check_call([cli, "midi-export", src, "--out", mid, "--dialect", "funk", "--credit", "Pair A"],
                              stderr=subprocess.DEVNULL)
        pairs[name] = {"source": {"path": src.name, "sha256": sha(src)}, "midi": {"path": mid.name, "sha256": sha(mid)}}
    c = dict(schema="mg.accept.contract/1", title="fixture", weights="funk", dialect="funk", lead="CLAV",
             final=pairs["step"], parent=pairs["O"], original=pairs["O"])
    real = {k: accept.suggest(cli, c, {p: tmp / v[p]["path"] for p in v}) for k, v in pairs.items()}
    w = real["O"]["chart"]["terms"][VR]["weight"]

    def planted(name, chart, midi, vr):
        d = copy.deepcopy(real[name])
        d["chart"]["score"], d["midi"]["score"] = chart, midi
        d["chart"]["terms"][VR]["value"] = vr
        return d
    key = lambda n: (pairs[n]["source"]["sha256"], pairs[n]["midi"]["sha256"])

    # O is the title's registered parent (parents.json, its v2): matched by title id and both sha256s.
    row = lambda n: dict(id="fixture", lead="CLAV", source_sha256=pairs[n]["source"]["sha256"],
                         midi_sha256=pairs[n]["midi"]["sha256"])
    (tmp / "parents.json").write_text(json.dumps([row("O")]), encoding="utf-8")
    registered = accept.load_parents(tmp / "parents.json")

    def run(step_vr, step_chart, parents=registered):
        scored = {key("O"): planted("O", 0.893, 0.80, 0.55), key("step"): planted("step", step_chart, 0.81, step_vr)}
        return accept.verdict(c, tmp, folder, scored=scored, edit_sizes=False, parents=parents)
    held = run(0.70, 0.905)
    reg = held["official"]["o_registered"]
    assert reg["checked"] and reg["id"] == "fixture" and reg["parents_sha256"] == sha(tmp / "parents.json"), reg
    # Research's condition 2: without --parents O is not checked, the official reading is "not computed (O not
    # checked)" and the run can never be an official crossing, even with a raw CHART above the goal and no widening.
    for vr in (0.55, 0.70):
        nc = run(vr, 0.95, None)
        o2 = nc["official"]
        assert o2["status"] == "not computed (O not checked)" and o2["chart"] is None and o2["above_goal"] is False, o2
        assert o2["o_registered"] == dict(checked=False, note="not checked (no --parents)") and o2["raw_chart"] == 0.95
        assert any(x.startswith("CHART official reading not computed (O not checked") for x in nc["causes"]), nc["causes"]
        g2 = nc["witness"]["margins"]["goal"][0]
        assert g2["passes"] is False and g2["status"] == "missing" and nc["verdict"] != "strict pass"
        assert nc["witness"]["guard_status"]["goal"] == "missing"
        assert "VRO_242" in [r["id"] for r in nc["rule_hashes"]["rules"]]   # condition 1, also here
    for rows, words in (([row("step")], "not title fixture's registered parent O"), ([dict(row("O"), id="001")], "not in")):
        (tmp / "p2.json").write_text(json.dumps(rows), encoding="utf-8")
        try:
            run(0.70, 0.905, accept.load_parents(tmp / "p2.json"))
            raise AssertionError("an unregistered O was accepted")
        except accept.Error as e:
            assert words in str(e), str(e)
    off = held["official"]
    assert off["status"] == "held at O" and abs(off["chart"] - (0.905 - w * 0.15)) < 1e-15 and not off["above_goal"]
    assert held["scores"]["final"]["chart"] == 0.905 and off["raw_chart"] == 0.905 and off["o_scorer_sha256"] == sha(cli)
    goal = [x for x in held["causes"] if x.startswith("CHART ")]
    assert len(goal) == 1 and "(official reading, velocity_range held at O; raw 0.905" in goal[0], goal
    g = held["witness"]["margins"]["goal"][0]
    assert g["observed"] == repr(off["chart"]) and g["passes"] is False and held["verdict"] != "strict pass"
    assert next(r for r in held["rule_hashes"]["rules"] if r["id"] == "VRO_242")["blocking_mode"] is True
    assert off["record_only"]["decision_184"]["above_goal"] is True
    # The same step without the widening (velocity_range equal to O's): official = raw, today's goal text, no goal cause.
    same = run(0.55, 0.905)
    assert same["official"]["chart"] == 0.905 and same["official"]["status"] == "not widened"
    assert not any(x.startswith("CHART ") for x in same["causes"]) and same["witness"]["margins"]["goal"][0]["passes"]
    # Below the goal without a widening: the cause text is today's, byte for byte.
    low = run(0.55, 0.85)
    assert "CHART %.15f is not above %.2f" % (0.85, accept.GOAL) in low["causes"], low["causes"]
    # Research's condition 1: wherever an official block is written, the VRO_242 rule_hashes row is written with it:
    # the verdict, its witness (the batch's strict section carries the witness) and the runner's top-level rules.
    for v in (held, same, low):
        assert "official" in v
        for rh in (v["rule_hashes"], v["witness"]["rule_hashes"]):
            row242 = next(r for r in rh["rules"] if r["id"] == "VRO_242")
            assert row242["enabled"] and row242["blocking_mode"] and len(row242["code_sha256"]) == 64, row242
    assert any(r["id"] == "VRO_242" and r["enabled"] for r in accept.run_rules()["rule_hashes"]["rules"])
    # Decision 243 check: an O the scorer refuses (range gate, parse) gives that title "not computed (O not scorable:
    # <reason>)", never an official crossing and never an error; a --batch on that O finishes with every row saying so.
    bad = {"range": text.replace("M @68 F#4 8 A4 8", "M @68 C0 8 A4 8", 1), "parse": text.replace("M @68 F#4 8 A4 8", "M @68 Q#4 8 A4 8", 1)}   # Q#4 is no pitch
    for kind, body in bad.items():
        src = tmp / ("O-%s.mgchart" % kind)
        src.write_text(body, encoding="utf-8", newline="")
        mid = tmp / ("O-%s.mid" % kind)
        if kind == "range":
            subprocess.check_call([cli, "midi-export", src, "--out", mid, "--dialect", "funk", "--credit", "Pair A"],
                                  stderr=subprocess.DEVNULL)
        else:
            shutil.copyfile(tmp / "O.mid", mid)   # the parse failure is in the source the scorer reads
        o_bad = {"source": {"path": src.name, "sha256": sha(src)}, "midi": {"path": mid.name, "sha256": sha(mid)}}
        cb = dict(c, final=pairs["step"], parent=o_bad, original=o_bad)
        v = accept.verdict(cb, tmp, folder, edit_sizes=False)
        off = v["official"]
        want = "hard gate failed (gate.range)" if kind == "range" else "suggest: Chart check failed"
        assert off["status"] == "not computed (O not scorable: %s)" % want, off["status"]
        assert off["chart"] is None and off["above_goal"] is False and v["verdict"] == "inconclusive", v["verdict"]
        assert v["causes"] == ["O not scorable: %s" % want] and off["raw_chart"] == real["step"]["chart"]["score"]
        assert any(r["id"] == "VRO_242" and r["enabled"] for r in v["rule_hashes"]["rules"]) and v["rules_stamp"]
        (tmp / ("cb-%s.json" % kind)).write_text(json.dumps(cb), encoding="utf-8")
        p = subprocess.run([sys.executable, "-I", "-B", str(here / "accept.py"), str(tmp / ("cb-%s.json" % kind)),
                            "--bin-dir", str(folder)], capture_output=True)
        one = json.loads(p.stdout)
        assert p.returncode == 3 and one["verdict"] == "inconclusive" and one["official"]["status"] == off["status"], p.stderr
        assert one["states"]["strict"] == "inconclusive"
        bj = dict(schema="mg.suggest.score_batch.input/1", dialect="funk", weights="funk", lead="CLAV", title="fixture",
                  original=o_bad, candidates=[dict(id="a", **pairs["step"]), dict(id="b", **pairs["O"])])
        (tmp / ("batch-%s.json" % kind)).write_text(json.dumps(bj), encoding="utf-8")
        p = subprocess.run([sys.executable, "-I", "-B", str(here / "accept.py"), "--batch", str(tmp / ("batch-%s.json" % kind)),
                            "--bin-dir", str(folder)], capture_output=True)
        out = json.loads(p.stdout)
        assert p.returncode == 0 and out["original"]["not_scorable"] == want, (p.returncode, out.get("causes"))
        assert [r["id"] for r in out["candidates"]] == ["a", "b"] and out["counts"]["o_not_scorable"] == 2
        for r in out["candidates"]:
            assert r["status"] == "o_not_scorable" and r["official"]["status"] == off["status"] and not r["official"]["above_goal"]
            assert r["strict"]["verdict"] == "inconclusive"
        assert any(r["id"] == "VRO_242" for r in out["rule_hashes"]["rules"])
print("velocity_official_test: OK")
