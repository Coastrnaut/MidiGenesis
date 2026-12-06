"""governance.r6_evidence_build_record (MG-769, R6-230, User Story 3): after the evidence-build freeze, a commit that
changes a build input (src/, include/, cmake/, CMakePresets.json, any CMakeLists.txt outside tests/) without a newer
record fails, naming the commit and the path; docs, tests and scripts/experiments changes pass; an unknown freeze
commit is `history_missing`, never a silent pass; no record is `pre_freeze`. Planted repositories first, then the live
check on this repository."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import planted as P  # noqa: E402

BUILD_INPUTS = ("src/core/a.cpp", "include/midigenesis/a.h", "cmake/a.cmake", "CMakePresets.json", "CMakeLists.txt",
                "src/cli/CMakeLists.txt")
NOT_INPUTS = ("docs/lab/a.md", "tests/CMakeLists.txt", "tests/r6/a/x.cmake", "scripts/experiments/a.py",
              "tests/cli/studio/CMakeLists.txt")


def frozen_repo(scratch: Path, name: str) -> P.Repo:
    """A repository with a base commit, the freeze commit and its record committed after it."""
    r = P.Repo(scratch, name)
    r.commit({"src/core/a.cpp": "int a;\n", "README.md": "planted\n"}, "base")
    fc = r.commit({"docs/x.md": "freeze\n"}, "freeze commit")
    r.write_json(P.RECORD, P.record(fc, ["MG-601"], fc))
    r.commit(msg="record")
    return r


def main(argv=None) -> int:
    a = P.args(argv)
    scratch = Path(a.scratch).resolve() / "record"
    c = P.Checks("record")

    r = P.Repo(scratch, "none")
    r.commit({"src/a.cpp": "x\n"})
    c.outcome(r.run("build-check", "record"), "pre_freeze", "no record -> pre_freeze")

    for i, path in enumerate(BUILD_INPUTS):
        r = frozen_repo(scratch, f"input{i}")
        sha = r.commit({path: "changed\n"}, f"change {path}")
        c.outcome(r.run("build-check", "record"), "build_input_after_freeze", f"{path} after the freeze fails",
                  [sha[:12], path])

    r = frozen_repo(scratch, "noinput")
    r.commit({p: "changed\n" for p in NOT_INPUTS}, "docs, tests and experiments only")
    c.outcome(r.run("build-check", "record"), "ok", "docs, tests/**/CMakeLists.txt, tests/**/*.cmake and "
                                                     "scripts/experiments pass")

    r = frozen_repo(scratch, "newer")
    r.commit({"src/core/b.cpp": "changed\n"}, "build input change")
    nc = r.head()
    r.write_json(P.RECORD, P.record(nc, ["MG-601"], nc))
    r.commit(msg="newer record")
    c.outcome(r.run("build-check", "record"), "ok", "a newer record after the change passes")

    r = frozen_repo(scratch, "unknown")
    r.write_json(P.RECORD, P.record("ab" * 20, ["MG-601"], "ab" * 20))
    r.commit(msg="record naming an unknown commit")
    c.outcome(r.run("build-check", "record"), "history_missing", "unknown source_commit -> history_missing",
              ["ab" * 20])

    r = frozen_repo(scratch, "incomplete")
    rec = P.record(r.head(), ["MG-601"], r.head())
    del rec["configurations"]["release"]["compiler"]
    r.write_json(P.RECORD, rec)
    c.outcome(r.run("build-check", "record"), "record_incomplete", "a record without a field is incomplete",
              ["release.compiler"])

    live = P.run(P.REPO, "build-check", "record")
    c.outcome(live, (live[1] or {}).get("outcome") if (live[1] or {}).get("outcome") in ("ok", "pre_freeze")
              else "ok|pre_freeze", "live check on this repository (ok or pre_freeze)")
    return c.finish()


if __name__ == "__main__":
    sys.exit(main())
