"""research.r6_e13 (MG-778, R6-046, User Story 1): the registered E13 analysis, run by the repository's runner on a
planted root holding the real E13 entry and a synthetic recorded corpus (dry runs, never of record)."""
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import e13_fixture as F  # noqa: E402

EP = F.EP


def rows_of(res):
    return {(r["provider"], r["class"]): r for r in res["primary"]["by_provider_class"]}


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e13")

    with F.plant() as p:  # AC1 + AC2 + AC4
        r, res = p.run(dev_bin=a.dev_bin)
        ok = c.expect(r.returncode == 0 and res and res["outcome"] == "support", f"AC1 support: {r.stdout} {r.stderr}")
        if ok:
            rows = rows_of(res)
            for key, (calls, wr, cap, ref, mal, usage) in F.EXPECTED.items():
                row = rows.get(key) or {}
                got = tuple(row.get(k) for k in ("calls", "with_result", "cap_stops", "refusals", "malformed",
                                                  "usage_incomplete"))
                c.expect(got == (calls, wr, cap, ref, mal, usage), f"AC1 {key}: {got} != planted")
            c.expect(set(rows) == set(F.EXPECTED), f"AC1 no extra or missing class: {sorted(rows)}")
            pr = res["primary"]
            c.expect(pr["cap_stops"] == F.CALL_CAP and pr["n_calls_with_result"] == F.CALL_WITH_RESULT
                     and abs(pr["estimate"] - F.CALL_CAP / F.CALL_WITH_RESULT) < 1e-6, f"AC1 pooled primary: {pr['estimate']}")
            c.expect(pr["mde"].startswith("not_applicable") and "interval" not in pr and "p_raw" not in pr,
                     "FR-005 no interval and no p")
            c.expect(rows[("claude", "call:-")]["stop_reasons"] == {"(none)": 1, "end_turn": 1, "max_tokens": 2,
                                                                     "refusal": 1}, "AC1 stop-reason table")
            c.expect(all(lbl.startswith("recorded ") for r in rows.values() for lbl in r["labels"]),
                     "recorded figures labelled with model and date")
            sec = res["secondary"]
            c.expect(sec["rt_c12_1"]["claude"]["verdict_rt_c12_1"] == "upheld", "RT-C12-1 from the loader census")
            cost = {(x["provider"], x["class"]): x for x in sec["cost_by_provider_class"]}
            c.expect(cost[("local", "call:sub")]["wall_ms_total"] == 2001 + 2002 + 2003
                     and cost[("claude", "call:-")]["usd_recorded"] == 0.08, "FR-003 cost table from recorded metadata")
            c.expect(any(t["class"] == "stage:qwen" and t["calls"] == 1 for t in sec["too_few"]),
                     "AC4 classes under 5 calls listed in too_few")
            au = sec["audit_export"]
            c.expect(au.get("ran") and au.get("calls") == 6 and au["fields"]["provider"] == 1.0
                     and au["fields"]["millis"] == round(5 / 6, 6), f"AC2 audit export completeness: {au}")
            c.expect(not (p.out / "audit-calls.jsonl").exists(), "FR-007 the audit arm writes no file")
            c.expect(sec["paper_comparison"]["made"] is False, "paper comparison stated as not made")
            calls = [x for x in p.attempts() if x.get("kind") == "call"]
            c.expect(len(calls) == 1 and calls[0]["args"][:2] == ["audit", "export"], "studio CLI is the only product call")
            text = (p.out / "result.json").read_text(encoding="utf-8")
            c.expect("req_" not in text and "PLANTED" not in text and "MGL 1" not in text,
                     "FR-008 no request id, transcript or plan text in the result")

    with F.plant(with_corpus=False) as p:  # AC3
        r, res = p.run(dev_bin=a.dev_bin)
        c.expect(res and res["outcome"] == "not_estimable" and len([x for x in res.get("coverage", [])
                                                                    if x.get("present") is False]) == 3,
                 f"AC3 absent sources -> not_estimable with coverage: {r.stdout} {r.stderr}")

    with F.plant(with_results=False) as p:  # AC5
        r, res = p.run(dev_bin=a.dev_bin)
        c.expect(res and res["outcome"] == "null", f"AC5 no call results -> null: {r.stdout} {res and res.get('reason')}")

    with F.plant(paper_figures={"claude": {"cap_hits": 1, "refusals": 1}}) as p:  # falsifier: paper figures
        r, res = p.run(dev_bin=a.dev_bin)
        d = (res or {}).get("secondary", {}).get("paper_comparison", {})
        c.expect(res and res["outcome"] == "contrary" and d.get("differences") == [
            {"provider": "claude", "figure": "cap_hits", "paper": 1, "census": 2}], f"paper figure differs: {d}")

    with F.plant(paper_figures={"claude": {"cap_hits": 2, "refusals": 1}}) as p:
        r, res = p.run(dev_bin=a.dev_bin)
        c.expect(res and res["outcome"] == "support", "matching paper figures keep support")

    with F.plant() as p:  # no binaries: the census still runs, the audit arm says why it did not
        r, res = p.run()
        c.expect(res and res["outcome"] == "support"
                 and res["secondary"]["audit_export"]["ran"] is False, f"no binaries: {json.dumps(res)[:300]}")
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
