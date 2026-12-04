"""MG-666 governance.r6_runner_bin_root: a --bin-root tree whose CLIs report the recorded commit, build type, /fp
mode, Qt flag and compiler, with frozen rules and a clean committed driving tree, gives a registered run of record
(manifest records each CLI's --version --json and an informational binary sha256); a tree reporting another build
type, /fp mode, Qt flag or compiler version is refused as `not_run: wrong_build`; a dirty tree is refused as
`not_run: dirty_tree`; a fixture-set hash differing from the record as `not_run: fixture_mismatch`; a recorded result
is never overwritten (exit 7, files unchanged)."""
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import plant as P  # noqa: E402

NAME = "r6_runner_bin_root"


def run(pl):
    r = pl.run("E93", "--bin-root", str(pl.bin_root))
    d = pl.result_dir("E93")
    return r, (pl.read(d, "result.json") if (d / "result.json").is_file() else {}), d


def main():
    bins = P.bins_from_args()
    f = []
    with P.Planted(bins=bins, evidence=True, git=True) as pl:
        r, res, d = run(pl)
        if r.returncode != 0 or res.get("outcome") != "support" or res.get("mode") != "registered":
            f.append(f"matching tree: exit {r.returncode} {res} {r.stderr[-400:]}")
        else:
            man = pl.read(d, "manifest.json")
            v = P.version_json(pl.bin_root / "release" / P.exe_name("midigenesis"))
            cli = man["configurations"]["release"]["clis"]
            if man.get("evidence_source_commit") != v["sourceCommit"] or man.get("of_record") is not True:
                f.append(f"manifest evidence commit / of record: {man.get('evidence_source_commit')}")
            if cli.get("midigenesis", {}).get("version_json") != v or not cli["midigenesis"].get("binary_sha256_informational"):
                f.append("manifest lacks the CLI version JSON or the informational binary sha256")
            if man.get("compiler") != v["compiler"] or man.get("preset") != "windows-msvc-release":
                f.append(f"manifest compiler/preset: {man.get('compiler')} {man.get('preset')}")
            if not man.get("driving_clean") or not man.get("driving_commit"):
                f.append("manifest driving tree not recorded clean")
            before = {n: (d / n).read_bytes() for n in ("result.json", "manifest.json", "attempts.jsonl")}
            pl.commit()
            r2 = pl.run("E93", "--bin-root", str(pl.bin_root))
            if r2.returncode != 7 or any((d / n).read_bytes() != b for n, b in before.items()):
                f.append(f"recorded result overwritten or rerun accepted: exit {r2.returncode}")
    for field, value in (("build_type", "Debug"), ("fp_mode", "fast"), ("qt", False), ("compiler", "MSVC 19.00.0.0")):
        with P.Planted(bins=bins, evidence=True, git=True, record_overrides={"release." + field: value}) as pl:
            r, res, _ = run(pl)
            if r.returncode != 7 or not res.get("reason", "").startswith(f"wrong_build: midigenesis release {field}"):
                f.append(f"{field} differing: exit {r.returncode} {res.get('reason')}")
    with P.Planted(bins=bins, evidence=True, git=True) as pl:
        (pl.root / "stray.txt").write_text("uncommitted\n", encoding="utf-8")
        r, res, _ = run(pl)
        if r.returncode != 7 or not res.get("reason", "").startswith("dirty_tree"):
            f.append(f"dirty tree: exit {r.returncode} {res.get('reason')}")
    with P.Planted(bins=bins, evidence=True, git=True, record_overrides={"fixture_set_sha256": "0" * 64}) as pl:
        r, res, _ = run(pl)
        if r.returncode != 7 or not res.get("reason", "").startswith("fixture_mismatch"):
            f.append(f"fixture mismatch: exit {r.returncode} {res.get('reason')}")
    return P.report(NAME, f, "matching tree of record; build type, /fp, Qt, compiler, dirty, fixture, overwrite refused")


if __name__ == "__main__":
    sys.exit(main())
