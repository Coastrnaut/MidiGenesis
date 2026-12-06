"""governance.r6_claim_table_no_instrument_backing (MG-820): only a rule-holding contrast member of the family backs a
reason; reanalysis, check, census, by_construction and family-less contrast entries never move a status."""
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import claims_common as C  # noqa: E402


def backed_without_member(ft, t):
    fams = {f["family"]: f for f in ft["families"]}
    return [r["id"] for r in t["reasons"] if r["after"] == "newly backed"
            and not any(m["weight"] == "contrast" and m["family"] == r["id"] and m["rule_holds"]
                        for m in fams.get(r["id"], {"members": []})["members"])]


def main():
    fails = []

    def expect(cond, what):
        if not cond:
            fails.append(what)

    specs = [(1, "reanalysis", "none", ["C01-R1"], C.RULE), (2, "check", "none", ["C01-R1"], None),
             (3, "census", "none", ["C01-R1"], None), (4, "by_construction", "none", ["C01-R1"], None),
             (5, "contrast", "none", ["C01-R2"], C.RULE),
             (6, "contrast", "C01-R3", ["C01-R3"], C.RULE)]
    results = {1: ("support", 0.0001, None), 2: ("support", None, None), 3: ("support", None, None),
               4: ("support", None, None), 5: ("support", 0.0001, None), 6: ("null", 0.6, None)}
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        root = C.plant(C.fresh(tmp, "root"), specs, results)
        ft, t = C.write_both(root, tmp / "out")
        rows = {r["id"]: r for r in t["reasons"]}
        expect(rows["C01-R1"]["after"] == "untested", f"instruments backed C01-R1: {rows['C01-R1']['after']}")
        expect([(e["id"], e["role"]) for e in rows["C01-R1"]["entries"]] ==
               [(f"E0{i}", "description or check") for i in range(1, 5)], "instruments listed as description or check")
        expect(rows["C01-R2"]["after"] == "untested", f"family-less contrast moved C01-R2: {rows['C01-R2']['after']}")
        expect(rows["C01-R2"]["entries"][0]["role"] == "description or check", "family-less contrast role")
        expect(rows["C01-R3"]["after"] == "measured: null", "the family member still decides its own reason")
        expect(rows["C02-R1"]["after"] == "untested" and rows["C02-R1"]["entries"] == [],
               "a reason no entry targets (only build features) stays untested")
        expect([f["family"] for f in ft["families"]] == ["C01-R3"], f"families {[f['family'] for f in ft['families']]}")
        expect(t["round_level"]["count"] == 0, "instruments counted at round level")
        # SC-002 across every planted case of this test and the rules scenario
        rs = C.rules_scenario(C.fresh(tmp, "rules"))
        for ftx, tx in ((ft, t), C.write_both(rs, tmp / "rules-out")):
            bad = backed_without_member(ftx, tx)
            expect(bad == [], f"newly backed without a rule-holding contrast member: {bad}")
    return C.report("claim_table_no_instrument_backing", fails)


if __name__ == "__main__":
    sys.exit(main())
