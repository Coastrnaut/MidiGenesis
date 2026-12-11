"""Tests for o_analysis.py: the rulings 36 Newcombe goldens first, then the synthetic tree from make_fixtures.py.

Usage:  python -I -B test_o_analysis.py [--show]
"""
import argparse
import importlib.util
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)


def load(name):
    spec = importlib.util.spec_from_file_location(name, os.path.join(HERE, name + ".py"))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


oa, fx = load("o_analysis"), load("make_fixtures")
CHECKS = []
Z95 = 1.959964


def check(name, cond):
    CHECKS.append((name, bool(cond)))
    print(("PASS " if cond else "FAIL ") + name)


def close(a, b, tol=1e-12):
    return a is not None and abs(a - b) < tol


def limits(t, method, z=Z95, d=4):
    r = oa.newcombe(*t, z=z, method=method)
    return round(r["lower"], d), round(r["upper"], d)


def goldens():
    """Rulings 36 and agents-1210b/b11 (Newcombe 1998 Table III, 95%)."""
    r10, r8 = oa.newcombe(20, 12, 2, 16, z=Z95, method=10), oa.newcombe(20, 12, 2, 16, z=Z95, method=8)
    check("(20,12,2,16) 95% method 10 = 0.056156 to 0.329207",
          round(r10["lower"], 6) == 0.056156 and round(r10["upper"], 6) == 0.329207)
    check("(20,12,2,16) 95% method 8 = 0.061805 to 0.324162",
          round(r8["lower"], 6) == 0.061805 and round(r8["upper"], 6) == 0.324162)
    rows = {(35, 14, 0, 1): ((0.1573, 0.4149), (0.1461, 0.4175)), (1, 98, 0, 1): ((0.9174, 0.9916), (0.9171, 0.9916)),
            (27, 0, 0, 27): ((0.0, 0.0), (-0.0351, 0.0351)), (54, 0, 0, 0): ((-0.0664, 0.0664), (-0.0664, 0.0664)),
            (0, 30, 0, 0): ((0.8395, 1.0), (0.8395, 1.0)), (2, 97, 1, 0): ((0.8721, 0.9854), (0.8721, 0.9854)),
            (36, 12, 2, 0): ((0.0569, 0.3404), (0.0569, 0.3404)), (18, 12, 2, 18): ((0.0618, 0.3239), (0.0562, 0.3290)),
            (36, 14, 0, 0): ((0.1528, 0.4167), (0.1528, 0.4167)), (18, 14, 0, 18): ((0.1504, 0.3910), (0.1441, 0.3963)),
            (0, 29, 1, 0): ((0.6666, 0.9882), (0.6666, 0.9882)), (2, 98, 0, 0): ((0.9178, 0.9945), (0.9178, 0.9945)),
            (53, 0, 0, 1): ((-0.0640, 0.0640), (-0.0729, 0.0729)), (30, 0, 0, 24): ((-0.0074, 0.0074), (-0.0358, 0.0358)),
            (29, 0, 0, 25): ((-0.0049, 0.0049), (-0.0354, 0.0354)), (28, 0, 0, 26): ((-0.0025, 0.0025), (-0.0352, 0.0352))}
    for t, (m8, m10) in rows.items():
        got8, got10 = limits(t, 8), limits(t, 10)
        check(f"{t} 95% method 8 {m8}, method 10 {m10}", got8 == m8 and got10 == m10)
    check("(1,97,1,1) method 8 0.8737-0.9850 (method-10 lower not a golden, print slip)", limits((1, 97, 1, 1), 8) == (0.8737, 0.9850))
    check("margin zero (54,0,0,0) and (0,30,0,0): phi 0", oa.newcombe(54, 0, 0, 0, method=10)["phi"] == 0
          and oa.newcombe(0, 30, 0, 0, method=10)["phi"] == 0)
    check("negative phi (2,97,1,0) used as computed, methods agree", oa.newcombe(2, 97, 1, 0, method=10)["phi"] < 0
          and limits((2, 97, 1, 0), 8, d=12) == limits((2, 97, 1, 0), 10, d=12))
    t1 = oa.newcombe(34, 20, 1, 5, method=10)
    check("T1 at 90%: method 10 0.203371-0.422641, phi 0.225374", round(t1["lower"], 6) == 0.203371
          and round(t1["upper"], 6) == 0.422641 and round(t1["phi"], 6) == 0.225374)
    check("T1 at 90%: method 8 0.207473-0.419933", limits((34, 20, 1, 5), 8, z=oa.Z90, d=6) == (0.207473, 0.419933))
    check("n = 0: not estimable", oa.newcombe(0, 0, 0, 0) is None)


def arm(r, a):
    return [x for x in r["per_arm"] if x["arm"] == a][0]


def tree(tmp):
    out = os.path.join(tmp, "fx")
    os.makedirs(out)
    fx.build(out)
    args = ["--f-root", os.path.join(out, "F"), "--o-root", os.path.join(out, "O"), "--f-songs-root",
            os.path.join(out, "F-songs"), "--rc", os.path.join(out, "rc.txt"), "--reasons", os.path.join(out, "reasons.txt"),
            "--order", os.path.join(out, "order.txt")]
    ns = argparse.Namespace(f_root=args[1], o_root=args[3], f_songs_root=args[5], o_songs_root=None, rc=args[7],
                            reasons=args[9], order=args[11], f_pattern="{brief}-s{seed}",
                            o_pattern="p{pair:02d}_{brief}_s{seed}_{arm}")
    r = oa.analyse(ns)
    cells = {(c["arm"], c["pair"]): c for c in r["cells"]}

    # Order file (rulings 43, b30 section 3).
    check("generated order rows: sha256 6411c6e3...ef80", r["order"]["generated_sha256"] == oa.ORDER_SHA256_LF)
    check("order file (CRLF, comment line) LF data rows match", r["order"]["file_sha256_lf_data_rows"] == oa.ORDER_SHA256_LF)

    # Primary F vs O (O minus F).
    p = r["f_vs_o"]["primary"]
    check("F vs O cells e,f,g,h = 25, 8, 3, 1 (n 37)", p["cells_efgh"] == [25, 8, 3, 1] and p["n"] == 37)
    check("F vs O estimate = 5/37", close(p["method10_90"]["estimate"], 5 / 37))
    m10, m8 = oa.newcombe(25, 8, 3, 1, method=10), oa.newcombe(25, 8, 3, 1, method=8)
    check("F vs O method 10 and method 8 at 90% match the formula on the table",
          p["method10_90"] == m10 and p["method8_90"] == m8 and m10 != m8)
    check("F vs O O-b sensitivity (pair 1 out) = 25, 8, 2, 1", r["f_vs_o"]["sens_without_transport_pairs"]["cells_efgh"] == [25, 8, 2, 1])
    check("F vs O G4 sensitivity (pair 38 O not complete) = 25, 8, 3, 2", r["f_vs_o"]["sens_g4_as_not_complete"]["cells_efgh"] == [25, 8, 3, 2])
    miss = {m["pair"]: " ".join(m["reasons"]) for m in r["f_vs_o"]["missing_pairs"]}
    check("F vs O missing pairs 37, 38, 40", sorted(miss) == [37, 38, 40])
    check("pair 37: configuration (role_tool_turns 31)", "configuration" in miss[37] and "role_tool_turns=31" in miss[37])
    check("pair 38: cap stop inside the song (G4)", "cap stop inside the song" in miss[38])
    check("pair 40: no folder, credit yield reason", "credit: yielded to registered lines" in miss[40])

    # O vs O-min (O minus O-min).
    q = r["o_vs_omin"]
    check("O vs O-min cells = 25, 7, 1, 3 (n 36)", q["primary"]["cells_efgh"] == [25, 7, 1, 3] and q["primary"]["n"] == 36)
    check("O vs O-min O-b sensitivity = 25, 7, 1, 2", q["sens_without_transport_pairs"]["cells_efgh"] == [25, 7, 1, 2])
    check("O vs O-min G4 sensitivity = 25, 7, 2, 3", q["sens_g4_as_not_complete"]["cells_efgh"] == [25, 7, 2, 3])
    mq = {m["pair"]: " ".join(m["reasons"]) for m in q["missing_pairs"]}
    check("O vs O-min missing pairs 37-40", sorted(mq) == [37, 38, 39, 40])
    check("pair 39 O-min: cap priority for O", "Omin: no folder: cap priority for O" in mq[39])

    # Cell rules.
    check("O pair 39 read from -a2; decoys never read", cells[("O", 39)]["used"].endswith("-a2")
          and cells[("O", 39)]["song"]["tool_calls"] == 20 and cells[("O", 39)]["status"] == "complete")
    check("booked not billed O = 0.5 (pair 39 attempt 1)", close(arm(r, "O")["booked_not_billed_usd"], 0.5))
    check("O pair 1: transport failure after tokens", cells[("O", 1)]["status"] == "transport failure after tokens")
    check("O pair 3: rc file 4 overrides derived 0, not complete", cells[("O", 3)]["rc"] == 4 and cells[("O", 3)]["rc_derived"] == 0
          and cells[("O", 3)]["status"].startswith("not complete") and arm(r, "O")["rc_mismatch"] == [3])
    check("O pair 36: rc 0, committed, .mid not indexed -> not complete (O-d)",
          "indexed .mid False" in cells[("O", 36)]["status"] and cells[("O", 36)]["rc"] == 0)
    check("F pair 10: rc derived", cells[("F", 10)]["rc_source"] == "derived" and arm(r, "F")["rc_derived_used"] == 1)
    check("F pairs 31, 32 (response.truncated) and 33-40 (provider.max_tokens): plan max-tokens stop",
          all(cells[("F", n)]["status"] == "plan provider max-tokens stop" for n in range(31, 41)))
    check("F pairs 5, 6: plan refused", cells[("F", 5)]["status"] == cells[("F", 6)]["status"] == "plan refused")

    # Per arm (O-T4).
    f, o, om = arm(r, "F"), arm(r, "O"), arm(r, "Omin")
    check("F: 40 analysable, 28 complete, 2 refused, 10 stops", (f["analysable"], f["complete"], f["plan_refused"],
                                                                  f["plan_max_tokens_stop"]) == (40, 28, 2, 10))
    check("O: 40 folders, 2 missing, 38 analysable, 1 operational, 33 complete, 1 transport",
          (o["attempt_folders"], o["missing"], o["analysable"], o["operational"], o["complete"], o["transport"]) == (40, 2, 38, 1, 33, 1))
    check("O-min: 2 missing, 28 complete, 5 refused, 5 stops, tool calls max 0",
          (om["missing"], om["complete"], om["plan_refused"], om["plan_max_tokens_stop"], om["tool_calls_max"]) == (2, 28, 5, 5, 0))
    check("O repairs mean 10/38, max 2", close(o["repairs_mean"], 10 / 38) and o["repairs_max"] == 2)
    check("O repair reason codes = sent-for-repair codes", o["repair_reason_codes"] == ["mgl.key.mismatch", "mgl.section.count"])
    check("O tool calls mean 740/38", close(o["tool_calls_mean"], 740 / 38))
    check("O loop_limit = 7 (pairs 5, 10, ..., 35)",
          o["loop_limit"] == 7)
    check("F plans >= 8192: 10; O: 5 (repaired 9000)", f["plan_tokens_at_8192"] == 10 and o["plan_tokens_at_8192"] == 5)
    check("F USD mean = (28 x 1.00 + 12 x 0.28) / 40", close(f["usd_mean"], (28 + 12 * 0.28) / 40))
    check("O USD max 3.0, sum = 35 x 3.0 + 3 x 0.5", close(o["usd_max"], 3.0) and close(o["usd_sum"], 35 * 3.0 + 3 * 0.5))

    # Form guard (O-g).
    check("O form: 33 measured, 29 all within", (o["form_measured"], o["form_all_within"]) == (33, 29))
    check("O form parts 32/32/32/32/33", list(o["form_parts"].values()) == [32, 32, 32, 32, 33])
    check("F and O-min form: all within", f["form_all_within"] == f["form_measured"] == 28 and om["form_all_within"] == 28)
    check("pop-1 9 sections within 8-9; chiptune-1 6 within 4+", cells[("F", 3)]["form"]["sections_within"] and cells[("O", 35)]["form"]["sections_within"])
    check("pair 4 length 100 s outside; pair 7 tempo; pair 9 key; pair 11 sections",
          not cells[("O", 4)]["form"]["length_within"] and not cells[("O", 7)]["form"]["tempo_match"]
          and not cells[("O", 9)]["form"]["key_match"] and not cells[("O", 11)]["form"]["sections_within"])
    check("3/4 metre read for folk-1 and waltz-1", cells[("F", 23)]["form"]["metre_match"] and cells[("O", 33)]["form"]["metre_match"])
    check("length measured 180 s at 74 BPM (lofi-1)", close(cells[("F", 1)]["form"]["seconds"], 180.0, 0.01))

    # O-T5, O-T6, O-T7.
    check("O-T5: F failures completed by O = 5, 6, 31-35, 39",
          [x["pair"] for x in r["f_failures_completed_by_o"]] == [5, 6, 31, 32, 33, 34, 35, 39])
    mp = r["metric_profile"]
    check("O-T6: 2 metrics looked at, 25 pairs, medians +0.5 and -1.0", mp["metrics_looked_at"] == 2
          and [(x["n_pairs"], x["median_o_minus_f"]) for x in mp["rows"]] == [(25, 0.5), (25, -1.0)])
    first, second = [0, 0], [0, 0]
    for n in range(1, 41):
        for a, ok in (("O", fx.plan("O", n)), ("Omin", fx.plan("Omin", n))):
            if ok in ("nofolder", "config", "cap"):
                continue
            slot = first if (a == "O") == (n % 2 == 1) else second
            slot[0] += ok in ("complete", "billing_then_complete") and not (a == "O" and n == 3)
            slot[1] += 1
    check(f"O-T7 position: first {first}, second {second}", r["order_position"] == {"first": first, "second": second})

    # Command line: two runs byte-identical; markdown renders.
    outs = []
    for i in (1, 2):
        md, js = os.path.join(tmp, f"r{i}.md"), os.path.join(tmp, f"r{i}.json")
        subprocess.run([sys.executable, "-I", "-B", os.path.join(HERE, "o_analysis.py"), *args, "--md", md, "--json", js],
                       check=True, capture_output=True)
        outs.append((open(md, "rb").read(), open(js, "rb").read()))
    check("two runs byte-identical (markdown and JSON)", outs[0] == outs[1])
    check("markdown carries both labels", oa.LABEL_O.encode() in outs[0][0] and oa.LABEL_OMIN.encode() in outs[0][0])
    if "--show" in sys.argv:
        print(outs[0][0].decode("utf-8"))

    # Empty roots: nothing estimable, no crash.
    os.makedirs(os.path.join(tmp, "e"))
    ns.f_root = ns.o_root = os.path.join(tmp, "e")
    ns.f_songs_root = ns.rc = ns.reasons = ns.order = None
    e = oa.analyse(ns)
    check("empty roots: n 0, not estimable", e["f_vs_o"]["primary"]["n"] == 0 and e["f_vs_o"]["primary"]["method10_90"] is None)


def main():
    goldens()
    with tempfile.TemporaryDirectory() as tmp:
        tree(tmp)
    failed = [n for n, ok in CHECKS if not ok]
    print(f"{len(CHECKS) - len(failed)}/{len(CHECKS)} checks passed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
