"""governance.r6_evidence_build_configurations (MG-769, R6-230, User Story 2): the evidence-build record lists every
field for release, core-release and fp-fast-probe; fp-fast-probe alone reports /fp:fast, core-release alone has no Qt,
one compiler across the three, everything built inside out/r6-evidence/<commit>/ (never a slot), parser inputs merged
or excluded, no absolute path; the runner accepts a same-version rebuild whose binary sha256 differ and refuses a record
of another commit as wrong_build. Planted records first (with the slot's Release CLIs for the runner), then the live
check on this repository."""
import copy
import json
import shutil
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import planted as P  # noqa: E402

sys.path.insert(0, str(P.REPO / "scripts" / "experiments"))
import evidence as EV  # noqa: E402
import run_experiment as RX  # noqa: E402


def planted_with(r: P.Repo, rec, what: str, c: P.Checks, want: str, names=()):
    r.write_json(P.RECORD, rec)
    c.outcome(r.run("build-check", "configurations"), want, what, names)


def main(argv=None) -> int:
    a = P.args(argv, bins=True)
    scratch = Path(a.scratch).resolve() / "configurations"
    c = P.Checks("configurations")
    r = P.Repo(scratch, "repo")
    fc = r.commit({"src/a.cpp": "int a;\n"}, "freeze commit")
    good = P.record(fc, ["MG-601"], fc)

    c.outcome(r.run("build-check", "configurations"), "pre_freeze", "no record -> pre_freeze")
    planted_with(r, good, "complete planted record -> ok", c, "ok")

    for k in EV.RECORD_FIELDS:
        rec = copy.deepcopy(good)
        del rec[k]
        planted_with(r, rec, f"missing {k}", c, "record_incomplete", [k])
    for name in P.CLIS:
        for k in EV.CONFIG_FIELDS:
            rec = copy.deepcopy(good)
            del rec["configurations"][name][k]
            planted_with(r, rec, f"missing {name}.{k}", c, "record_incomplete", [f"{name}.{k}"])
    rec = copy.deepcopy(good)
    del rec["configurations"]["fp-fast-probe"]
    planted_with(r, rec, "two configurations only", c, "record_incomplete", ["configurations"])

    def variant(what, want, names, **edits):
        rec = copy.deepcopy(good)
        for path, value in edits.items():
            cfg, _, key = path.partition("__")
            target = rec["configurations"][cfg.replace("_", "-")] if key else rec
            target[key or cfg] = value
        planted_with(r, rec, what, c, want, names)

    variant("fp-fast-probe without /fp:fast", "fp_split_wrong", ["fp-fast-probe"],
            fp_fast_probe__compile_flags="/DWIN32 /O2")
    variant("fp-fast-probe with fp_mode precise", "fp_split_wrong", ["fp-fast-probe"], fp_fast_probe__fp_mode="precise")
    variant("release with /fp:fast", "fp_split_wrong", ["release"], release__compile_flags="/fp:fast /O2")
    variant("core-release with Qt", "qt_split_wrong", ["core-release"], core_release__qt=True)
    variant("release without Qt", "qt_split_wrong", ["release"], release__qt=False)
    variant("compilers differ", "compiler_differs", ["MSVC 19.50"], core_release__compiler="MSVC 19.50.1.0")
    variant("source worktree in a slot", "built_outside_bin_root", ["source_worktree"],
            source_worktree=".claude/worktrees/slot-3")
    variant("build tree in a slot", "built_outside_bin_root", ["release: build_tree"],
            release__build_tree=".claude/worktrees/slot-3/build/windows-msvc-ninja")
    variant("bin dir of another commit", "built_outside_bin_root", ["core-release: bin_dir"],
            core_release__bin_dir=f"out/r6-evidence/{'0' * 40}/core-release")
    variant("drive-letter path", "absolute_path_in_record", ["release.build_tree"],
            release__build_tree="C:/GIT/x/trees/release")
    variant("leading-slash path", "absolute_path_in_record", ["bin_root"], bin_root="/home/someone/out")
    variant("UNC path", "absolute_path_in_record", ["source_worktree"], source_worktree="\\\\host\\share\\src")
    rec = copy.deepcopy(good)
    rec["parser_inputs"]["prompt_tempo_parser_fix"]["decision"] = "pending"
    planted_with(r, rec, "tempo branch undecided", c, "parser_inputs_undecided", ["prompt_tempo_parser_fix"])
    rec = copy.deepcopy(good)
    rec["parser_inputs"]["prompt_key_parser_fix"].update(decision="excluded", merge_commit=None)
    planted_with(r, rec, "key branch must be merged", c, "parser_inputs_undecided", ["prompt_key_parser_fix"])
    (r.root / P.RECORD).unlink()

    # runner: a planted bin-root with copies of the slot's CLIs (a same-version rebuild; recorded sha256 differ)
    bins = scratch / "bin-root"
    if bins.exists():
        shutil.rmtree(bins)
    for cfg in ("release", "core-release"):
        (bins / cfg).mkdir(parents=True)
        for src in (Path(a.midigenesis), Path(a.studio_core)):
            shutil.copy2(src, bins / cfg / src.name)
    entry, problems = EV.config_record("core-release", bins, "f" * 40)
    c.expect(entry["compiler"] and entry["build_type"] == "Release" and entry["clis"] == P.CLIS["core-release"],
             "config_record reads the CLIs' own --version --json", json.dumps(entry)[:300])
    c.expect(any("sourceCommit" in p for p in problems), "config_record names a sourceCommit other than the freeze "
                                                         "commit", json.dumps(problems))
    c.expect(entry["bin_dir"] == f"out/r6-evidence/{'f' * 40}/core-release" and not EV.absolute_paths(entry),
             "config_record writes relative paths only", json.dumps(entry)[:300])
    doc, detail = RX.version_json(bins / "release" / Path(a.midigenesis).name)
    c.expect(doc is not None, "the copied midigenesis answers --version --json", detail)
    doc = doc or {}
    record = {"source_commit": doc.get("sourceCommit"), "configurations": {}}
    for cfg in ("release", "core-release"):
        record["configurations"][cfg] = {
            "preset": "windows-msvc", "build_type": doc.get("buildType"), "fp_mode": doc.get("fpMode"),
            "qt": doc.get("qt"), "compiler": doc.get("compiler"), "engine_version": doc.get("engineVersion"),
            "clis": ["midigenesis", "midigenesis_studio_core"],
            "binary_sha256": {"midigenesis": "0" * 64, "midigenesis_studio_core": "0" * 64}}
    ok, why, _ = RX.check_evidence_build(record, bins, ["release"])
    c.expect(ok, "same-version rebuild with different binary sha256 accepted by the runner", why)
    other = dict(record, source_commit="e" * 40)
    ok, why, _ = RX.check_evidence_build(other, bins, ["release"])
    c.expect(not ok and why.startswith("wrong_build"), "a record of another commit is refused as wrong_build", why)
    ok, why, _ = RX.check_evidence_build(record, bins, ["fp-fast-probe"])
    c.expect(not ok and why.startswith("wrong_build"), "a configuration missing from the record is wrong_build", why)

    live = P.run(P.REPO, "build-check", "configurations")
    got = (live[1] or {}).get("outcome")
    c.outcome(live, got if got in ("ok", "pre_freeze") else "ok|pre_freeze",
              "live check on this repository (ok or pre_freeze)")
    return c.finish()


if __name__ == "__main__":
    sys.exit(main())
