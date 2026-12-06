"""governance.r6_family_holm_once (MG-820): Holm once per family over the preregistered members, m never reduced."""
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import claims_common as C  # noqa: E402


def main():
    fails = []

    def expect(cond, what):
        if not cond:
            fails.append(what)

    specs = [(1, "contrast", "C01-R1", ["C01-R1"], C.RULE), (2, "contrast", "C01-R1", ["C01-R1"], C.RULE),
             (3, "contrast", "C01-R1", ["C01-R1"], C.RULE),
             (4, "contrast", "C01-R2", ["C01-R2"], C.RULE), (5, "contrast", "C01-R2", ["C01-R2"], C.RULE),
             (6, "contrast", "C01-R2", ["C01-R2"], C.RULE),
             (7, "census", "none", ["C01-R1"], None), (8, "check", "none", ["C01-R1"], None),
             (9, "by_construction", "none", ["C01-R1"], None), (10, "reanalysis", "none", ["C01-R1"], None),
             (11, "contrast", "none", ["C01-R2"], None)]
    results = {1: ("support", 0.01, None), 2: ("support", 0.04, None), 3: ("null", 0.03, None),
               4: ("support", 0.01, None), 5: ("not_run", None, {"reason": "freeze_mismatch"}),
               6: ("not_estimable", None, {"reason": "no paired units"}),
               7: ("support", None, None), 8: ("support", None, None), 10: ("support", 0.001, None)}
    with tempfile.TemporaryDirectory() as tmp:
        root = C.plant(C.fresh(Path(tmp), "root"), specs, results)
        before = C.result_hashes(root)
        out = Path(tmp) / "out"
        r = C.run("holm", "--root", root, "--out", out)
        expect(r.returncode == 0 and r.doc and r.doc.get("outcome") == "family_table_written", f"holm: {r.stderr}")
        first = (out / "family-table.json").read_bytes()
        ft = C.json.loads(first)
        fam = {f["family"]: f for f in ft["families"]}
        expect(sorted(fam) == ["C01-R1", "C01-R2"], f"families {sorted(fam)}")
        f1 = fam.get("C01-R1", {"members": [], "m": 0})
        ref = C.ref_holm([0.01, 0.04, 0.03])
        expect(f1["m"] == 3, f"C01-R1 m {f1['m']}")
        got = [m["adjusted_p"] for m in f1["members"]]
        expect(len(got) == 3 and all(abs(a - b) <= 1e-12 for a, b in zip(got, ref)), f"adjusted {got} vs {ref}")
        expect(all(abs(a - b) <= 1e-12 for a, b in zip(ref, [0.03, 0.06, 0.06])), "reference Holm values")
        expect([m["rule_holds"] for m in f1["members"]] == [True, False, False], "rule holds only below 0.05")
        f2 = fam.get("C01-R2", {"members": [], "m": 0, "p1_named": []})
        expect(f2["m"] == 3, f"C01-R2 m {f2['m']} (must stay the preregistered count)")
        expect([p["id"] for p in f2["p1_named"]] == ["E05", "E06"], f"named p = 1 members {f2['p1_named']}")
        expect([m["p_used"] for m in f2["members"]] == [0.01, 1.0, 1.0], "unrun members counted with p = 1")
        expect(abs(f2["members"][0]["adjusted_p"] - 0.03) <= 1e-12, "run member adjusted = 3 x raw")
        members = {m["id"] for f in ft["families"] for m in f["members"]}
        expect(not members & {"E07", "E08", "E09", "E10", "E11"}, "instruments or family-less entries in a family")
        lvl = ft["round_level"]
        expect(lvl["m"] == 6 and lvl["threshold"] == 6, f"round level m {lvl['m']}")
        rl_ref = C.ref_holm([0.01, 0.04, 0.03, 0.01, 1.0, 1.0])
        expect(all(abs(m["adjusted_p"] - x) <= 1e-12 for m, x in zip(lvl["members"], rl_ref)), "round-level Holm")
        r2 = C.run("holm", "--root", root, "--out", out)
        expect(r2.returncode == 0 and (out / "family-table.json").read_bytes() == first, "second write differs")
        expect(C.result_hashes(root) == before, "a result file changed")
        # Holm runs once per family and once at round level: count stats.holm calls in process
        import evidence  # noqa: E402
        calls = []
        real = evidence.stats.holm
        evidence.stats.holm = lambda cells, alpha=0.05: calls.append(len(cells)) or real(cells, alpha)
        try:
            evidence.family_table(root)
        finally:
            evidence.stats.holm = real
        expect(sorted(calls) == [3, 3, 6], f"stats.holm calls {calls} (one per family, one round level)")
    return C.report("family_holm_once", fails)


if __name__ == "__main__":
    sys.exit(main())
