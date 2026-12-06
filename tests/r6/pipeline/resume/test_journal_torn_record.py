"""MG-789 governance.r6_journal_torn_record: a torn last journal record (no line end, or a bad checksum) is ignored,
listed as a deviation in resume.json and the run log, and its stage re-runs to the reference content root; a damaged
record before the last gives outcome stale_journal (exit 0) with nothing run, written or removed."""
import shutil
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import resume_common as RC  # noqa: E402

PP = RC.PP
NAME = "r6_journal_torn_record"


def tear(lines, how):
    last = lines[-1]
    if how == "no line end":
        return b"".join(ln + b"\n" for ln in lines[:-1]) + last[: len(last) // 2]
    flipped = last.replace(b'"event":"done"', b'"event":"DONE"', 1)  # parses, checksum no longer verifies
    return b"".join(ln + b"\n" for ln in lines[:-1] + [flipped])


def main():
    bins = PP.bins_from_args()
    f = []
    with PP.three(bins) as p:
        ref, root, _ = RC.reference(p, bins, "ref")
        lines = (ref / "journal.jsonl").read_bytes().splitlines()
        for parent, how in (("cut", "no line end"), ("flip", "checksum or JSON")):
            out = p.tmp / parent / "run"
            shutil.copytree(ref, out)
            (out / "journal.jsonl").write_bytes(tear(lines, how))
            r = RC.resume(p, bins, out)
            rec = RC.resume_doc(out)
            torn = rec.get("torn") or {}
            if r.returncode or (r.doc or {}).get("outcome") != "complete":
                f.append(f"{how}: exit {r.returncode} {r.stdout[-300:]} {r.stderr[-300:]}")
            if torn.get("line") != len(lines) or torn.get("reason") != how:
                f.append(f"{how}: torn record {torn}")
            if not any("torn" in d for d in rec.get("deviations", [])):
                f.append(f"{how}: no deviation in resume.json")
            if "torn last journal record" not in (out / "run.log").read_text(encoding="utf-8"):
                f.append(f"{how}: no deviation in run.log")
            if (rec.get("first_rerun") or {}).get("stage") != "bundle" or rec.get("rerun") != ["bundle"]:
                f.append(f"{how}: the torn record's stage did not re-run alone: {rec.get('first_rerun')} {rec.get('rerun')}")
            if PP.content_root(out) != root:
                f.append(f"{how}: content root differs from the reference")
        out = p.tmp / "middle" / "run"
        shutil.copytree(ref, out)
        bad = list(lines)
        bad[1] = bad[1][:-5] + b"xxxx}"
        (out / "journal.jsonl").write_bytes(b"".join(ln + b"\n" for ln in bad))
        before = RC.snapshot(out)
        r = RC.resume(p, bins, out)
        if r.returncode or (r.doc or {}).get("outcome") != "stale_journal":
            f.append(f"damaged middle record: exit {r.returncode} {r.stdout[-300:]}")
        if RC.snapshot(out) != before:
            f.append("damaged middle record: the run folder changed")
    return PP.report(NAME, f, "torn last record ignored, listed and its stage re-run; damaged middle record stale_journal")


if __name__ == "__main__":
    sys.exit(main())
