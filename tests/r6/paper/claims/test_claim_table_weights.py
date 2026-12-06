"""governance.r6_claim_table_weights (MG-820): every listed entry carries weight, family, moves, raw and adjusted p,
support rule and outcome, whatever its outcome; Markdown and JSON agree; writes are deterministic."""
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import claims_common as C  # noqa: E402

KEYS = ("weight", "family", "moves", "p_raw", "adjusted_p", "support_rule", "outcome")


def main():
    fails = []

    def expect(cond, what):
        if not cond:
            fails.append(what)

    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        root = C.rules_scenario(C.fresh(tmp, "root"))
        out = tmp / "out"
        r = C.run("table", "--root", root, "--out", out)
        expect(r.returncode == 3, f"table without a family table exit {r.returncode}")
        ft, t = C.write_both(root, out)
        listed = [e for r in t["reasons"] for e in r["entries"]]
        expect({e["outcome"] for e in listed} == {"support", "null", "contrary", "not_run", "not_estimable"},
               f"outcomes listed {sorted({str(e['outcome']) for e in listed})}")
        for e in listed:
            missing = [k for k in KEYS if k not in e]
            expect(not missing, f"{e['id']} lacks {missing}")
        md = (out / "claim-table.md").read_text(encoding="utf-8")
        lines = md.split("\n")
        for r in t["reasons"]:
            row = next((ln for ln in lines if ln.startswith(f"| {r['id']} | ")), "")
            expect(f"| {r['after']} |" in row, f"{r['id']} status differs in Markdown")
            for e in r["entries"]:
                erow = next((ln for ln in lines if ln.startswith(f"| {r['id']} | {e['id']} | ")), "")
                cells = [c.strip() for c in erow.split(" | ")]
                expect(e["weight"] in cells and str(e["outcome"]) in cells and (e["family"] or "-") in cells,
                       f"{r['id']}/{e['id']} Markdown row lacks weight/outcome/family: {erow}")
                if isinstance(e["adjusted_p"], float):
                    expect(f"{e['adjusted_p']:.6g}" in cells, f"{e['id']} adjusted p missing in Markdown")
                expect(C.RULE in erow or e["support_rule"] is None, f"{e['id']} support rule missing in Markdown")
        md_reasons = [ln.split(" | ")[0][2:] for ln in lines if ln.startswith("| C") and ln.count(" | ") == 5]
        expect(md_reasons == [r["id"] for r in t["reasons"]], f"Markdown reasons {md_reasons}")
        first = {n: (out / n).read_bytes() for n in ("family-table.json", "claim-table.json", "claim-table.md")}
        C.write_both(root, out)
        expect(all((out / n).read_bytes() == b for n, b in first.items()), "second write differs")
        expect(all(b"\r\n" not in b for b in first.values()), "CRLF in output")
    return C.report("claim_table_weights", fails)


if __name__ == "__main__":
    sys.exit(main())
