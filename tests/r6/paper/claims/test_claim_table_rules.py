"""governance.r6_claim_table_rules (MG-820): statuses follow the frozen rules R2-R4; the rules hash must be frozen."""
import json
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

    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        root = C.rules_scenario(C.fresh(tmp, "root"))
        ft, t = C.write_both(root, tmp / "out")
        after = {r["id"]: r["after"] for r in t["reasons"]}
        want = {"C01-R1": "newly backed", "C01-R2": "measured: contrary", "C01-R3": "measured: null",
                "C01-R4": "measured: not backed after Holm", "C02-R1": "untested", "C02-R2": "untested"}
        expect(after == want, f"statuses {after}")
        expect([r["id"] for r in t["reasons"]] == list(want), "every reason once, inventory order")
        expect([r["before"] for r in t["reasons"]] == C.INVENTORY["C01"] + C.INVENTORY["C02"], "before = column (e)")
        c2 = next(r for r in t["reasons"] if r["id"] == "C02-R1")
        expect([p["id"] for p in c2["p1_named"]] == ["E08", "E09"], f"untested reason names its unrun members {c2}")
        expect(t["unknown_reasons"] == [{"entries": ["E10"], "id": "C09-R9"}], f"unknown reasons {t['unknown_reasons']}")
        rl = t["round_level"]
        # round level m = 9 primaries; C01-R1: 0.001 x 9 < 0.05 holds; C01-R2 has a contrary
        expect(rl == {"count": 1, "threshold": 6, "met": False, "reasons": ["C01-R1"]}, f"round level {rl}")
        r = C.run("table", "--root", root, "--out", tmp / "out")
        expect(r.doc == {"outcome": "claim_table_written", "reasons": 6,
                         "round_level": {"count": 1, "met": False, "threshold": 6}}, f"stdout {r.stdout}")
        # a changed rules file: both commands exit 5 naming the rules file and write nothing
        bad = C.fresh(tmp, "bad")
        C.rules_scenario(bad)
        rules = bad / C.RULES
        rules.write_bytes(rules.read_bytes() + b"\nA late rule.\n")
        for cmd in ("holm", "table"):
            out = tmp / f"bad-{cmd}"
            if cmd == "table":
                out.mkdir()
                (out / "family-table.json").write_bytes((tmp / "out" / "family-table.json").read_bytes())
            r = C.run(cmd, "--root", bad, "--out", out)
            expect(r.returncode == 5 and "claim-table-rules.md" in r.stderr, f"{cmd} with changed rules: {r.returncode} {r.stderr}")
            expect(not (out / "claim-table.json").exists() and (cmd == "table" or not out.exists()), f"{cmd} wrote output")
        # a family table made under other rules (rules changed and re-frozen afterwards)
        C.freeze_rules(bad)
        out = tmp / "bad-table"
        r = C.run("table", "--root", bad, "--out", out)
        expect(r.returncode == 5 and "other claim-table rules" in r.stderr, f"stale family table: {r.returncode} {r.stderr}")
        expect(not (out / "claim-table.md").exists(), "stale family table wrote a claim table")
        # analyze U1: a result whose family differs from the entry is a registry problem
        prob = C.fresh(tmp, "problem")
        C.rules_scenario(prob)
        res = prob / C.RESULTS / "E-01" / "result.json"
        doc = json.loads(res.read_text(encoding="utf-8"))
        res.write_text(json.dumps(dict(doc, family="C01-R2")), encoding="utf-8")
        r = C.run("holm", "--root", prob, "--out", tmp / "prob-out")
        expect(r.returncode == 5 and "registry problem" in r.stderr and not (tmp / "prob-out").exists(),
               f"registry problem: {r.returncode} {r.stderr}")
        # missing experiments file: exit 3
        r = C.run("holm", "--root", C.fresh(tmp, "empty"), "--out", tmp / "empty-out")
        expect(r.returncode == 3, f"missing experiments file exit {r.returncode}")
        r = C.run("sideways")
        expect(r.returncode == 2, f"unknown subcommand exit {r.returncode}")
        # the repository's own inventory and rules: 80 reasons, each once
        ft, t = C.write_both(C.REPO, tmp / "repo-out")
        ids = [r["id"] for r in t["reasons"]]
        want_ids = [f"C{c:02d}-R{r}" for c in range(1, 21) for r in range(1, 5)]
        expect(sorted(ids) == sorted(want_ids) and len(ids) == 80, f"repository reasons {len(ids)}")
        expect(t["rules_sha256"] == json.loads((C.REPO / "scripts/experiments/frozen.json").read_text())
               ["claim_table_rules"]["sha256"], "repository rules hash is the frozen one")
    return C.report("claim_table_rules", fails)


if __name__ == "__main__":
    sys.exit(main())
