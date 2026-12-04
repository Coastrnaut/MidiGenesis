"""MG-666 governance.r6_runner_refuses_changed_hash: every registered entry hash (Index) equals the recomputed hash
and the runner's frozen hash; a planted one-character change is refused as `not_run: freeze_mismatch` (exit 7) before
any analysis, also when the Index is edited with it; an unknown entry id exits 2 and writes nothing; an entry
without its analysis is `not_run: analysis_missing`; the frozen-file writer is add-only."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import plant as P  # noqa: E402
from runner import entry as E  # noqa: E402
from runner import freeze  # noqa: E402

NAME = "r6_runner_refuses_changed_hash"


def main():
    f = []
    probs = freeze.check(P.REPO)
    f += [f"repository frozen file: {p}" for p in probs]
    with P.Planted() as pl:
        ok = pl.run("E94", "--dry-run")
        if ok.returncode != 0 or "outcome: support" not in ok.stdout:
            f.append(f"baseline E94 dry run: exit {ok.returncode} {ok.stdout} {ok.stderr}")
        exp = pl.root / "docs/lab/round6/experiments-r6.md"
        text = exp.read_text(encoding="utf-8")
        planted = text.replace("- **Primary metric**: planted primary of E94", "- **Primary metric**: planted primary of E94!")
        assert planted != text
        exp.write_text(planted, encoding="utf-8")
        r = pl.run("E94", "--dry-run")
        res = pl.read(pl.dry_dir("E94"), "result.json")
        if r.returncode != 7 or "not_run: freeze_mismatch" not in r.stdout:
            f.append(f"changed entry not refused: exit {r.returncode} {r.stdout}")
        if res["outcome"] != "not_run" or not res["reason"].startswith("freeze_mismatch") or "primary" in res:
            f.append(f"changed entry result: {res}")
        if "registered" not in res["reason"] or "computed" not in res["reason"]:
            f.append("freeze_mismatch reason does not name the registered and computed hashes")
        man = pl.read(pl.dry_dir("E94"), "manifest.json")
        if [c["step"] for c in man["checks"]] != ["entry_hash"] or man["checks"][0]["status"] != "fail":
            f.append(f"analysis or later checks ran after a freeze mismatch: {man['checks']}")
        # entry and Index edited together: still refused by the frozen file
        new = E.sha256_text(E.entry_texts(planted.replace("\r\n", "\n"))["E94"])
        old = E.entry_texts(text.replace("\r\n", "\n"))["E94"]
        exp.write_text(planted.replace(E.sha256_text(old), new), encoding="utf-8")
        r = pl.run("E94", "--dry-run")
        if r.returncode != 7 or "freeze_mismatch" not in r.stdout:
            f.append(f"entry + Index edit not refused by the frozen file: exit {r.returncode} {r.stdout}")
        code, msgs = freeze.write(pl.root)
        if code != 7:
            f.append(f"freeze.py --write changed a recorded hash (exit {code}): {msgs}")
        # unknown id
        r = pl.run("E99", "--dry-run")
        if r.returncode != 2 or pl.dry_dir("E99").exists():
            f.append(f"unknown entry: exit {r.returncode}, folder written {pl.dry_dir('E99').exists()}")
        r = pl.run("Ex1", "--dry-run")
        if r.returncode != 2:
            f.append(f"malformed entry id: exit {r.returncode}")
        # entry without analysis
        r = pl.run("E96", "--dry-run")
        res = pl.read(pl.dry_dir("E96"), "result.json")
        if r.returncode != 7 or not res["reason"].startswith("analysis_missing"):
            f.append(f"E96 without analysis: exit {r.returncode} {res}")
    return P.report(NAME, f, "42 registered entries frozen; planted change, Index edit, unknown id, missing analysis")


if __name__ == "__main__":
    sys.exit(main())
