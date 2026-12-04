"""governance.r6_repin_cause (MG-651, spec User Story 5).

Plants commits in a temporary git repository and runs scripts/repin_cause_check.py over each one:
  1. a fixture-only modification without a cause -> exit 1 naming the commit and the file;
  2. fixture + product source in one commit -> accepted (cause product);
  3. "Re-pin-cause: MG-651" and "Re-pin-cause: <sha>" -> accepted; "Re-pin-cause:" without a value -> rejected;
  4. a reason line added to the modified fixture -> accepted;
  5. added and deleted fixture files and merge commits are not events; a test source whose changed line differs only
     in a hex literal is an event (rejected without a cause).
Usage: python -I test_repin_cause.py [--cmake <ignored>]
"""
import argparse
import sys
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import goldens_common as g  # noqa: E402

NAME = "governance.r6_repin_cause"
SCRIPT = g.ROOT / "scripts" / "repin_cause_check.py"
H1 = "0123456789abcdef" * 4
H2 = "fedcba9876543210" * 4


def check_one(repo, sha):
    return g.run([sys.executable, "-I", SCRIPT, "--repo", repo, "--range", f"{sha}~1..{sha}"])


def body():
    tmp = g.tempdir("mg651_repin_")
    try:
        repo = g.init_repo(tmp / "repo")
        fx = repo / "tests" / "fixtures" / "x"
        fx.mkdir(parents=True)
        (repo / "src").mkdir()
        (fx / "pins.json").write_text(f'{{"midi_sha256": "{H1}"}}\n', encoding="utf-8")
        (repo / "src" / "a.cpp").write_text("int a() { return 1; }\n", encoding="utf-8")
        (repo / "tests" / "check.cpp").write_text(f'const char* kPin = "{H1}";\n', encoding="utf-8")
        g.commit_all(repo, "base")

        def pin(value, extra=""):
            (fx / "pins.json").write_text(f'{{"midi_sha256": "{value}"{extra}}}\n', encoding="utf-8")

        # 1. no cause
        pin(H2)
        bad = g.commit_all(repo, "refresh goldens")
        rc, out, err = check_one(repo, bad)
        g.check(rc == 1, f"cause-less re-pin must exit 1: {rc} {out} {err}")
        g.check(bad[:12] in out and "tests/fixtures/x/pins.json" in out, f"violation must name commit and file: {out}")
        # 2. product change in the same commit
        pin(H1)
        (repo / "src" / "a.cpp").write_text("int a() { return 2; }\n", encoding="utf-8")
        sha = g.commit_all(repo, "change engine output")
        rc, out, _ = check_one(repo, sha)
        g.check(rc == 0, f"fixture + product change must be accepted: {out}")
        # 3. trailer forms
        pin(H2)
        sha = g.commit_all(repo, "re-pin pins\n\nRe-pin-cause: MG-651")
        rc, out, _ = check_one(repo, sha)
        g.check(rc == 0, f"Re-pin-cause: MG-651 must be accepted: {out}")
        pin(H1)
        sha = g.commit_all(repo, f"re-pin pins\n\nRe-pin-cause: {bad[:10]}")
        rc, out, _ = check_one(repo, sha)
        g.check(rc == 0, f"Re-pin-cause: <sha> must be accepted: {out}")
        pin(H2)
        sha = g.commit_all(repo, "re-pin pins\n\nRe-pin-cause:")
        rc, out, _ = check_one(repo, sha)
        g.check(rc == 1 and "malformed" in out, f"an empty Re-pin-cause must be rejected: {rc} {out}")
        pin(H1)
        sha = g.commit_all(repo, "Re-pin-cause: MG-651 plus other words")
        rc, out, _ = check_one(repo, sha)
        g.check(rc == 1, f"a cause value with extra words is malformed: {out}")
        pin(H2)
        sha = g.commit_all(repo, "subject mentions Re-pin-cause: MG-651 mid-line")
        rc, out, _ = check_one(repo, sha)
        g.check(rc == 1, f"a cause mentioned mid-line must not count: {out}")
        # 4. reason entry added to the fixture
        pin(H1, f', "previous_midi_sha256": "{H2}", "reason": "planted engine change"')
        sha = g.commit_all(repo, "re-pin with a reason entry")
        rc, out, _ = check_one(repo, sha)
        g.check(rc == 0, f"an added reason entry must be accepted: {out}")
        pin(H2, ', "note": "the reason is unknown"')
        sha = g.commit_all(repo, "re-pin with prose only")
        rc, out, _ = check_one(repo, sha)
        g.check(rc == 1, f"prose mentioning the word reason is not a reason entry: {out}")
        # 5. non-events: added file, deleted file, merge commit
        (fx / "new.json").write_text(f'{{"sha": "{H2}"}}\n', encoding="utf-8")
        sha = g.commit_all(repo, "add a fixture")
        rc, out, _ = check_one(repo, sha)
        g.check(rc == 0 and "0 re-pin event" in out, f"an added fixture is not an event: {out}")
        (fx / "new.json").unlink()
        sha = g.commit_all(repo, "delete a fixture")
        rc, out, _ = check_one(repo, sha)
        g.check(rc == 0 and "0 re-pin event" in out, f"a deleted fixture is not an event: {out}")
        base = g.git(repo, "rev-parse", "HEAD")
        g.git(repo, "checkout", "-q", "-b", "side")
        pin(H2, ', "reason": "side branch"')
        g.commit_all(repo, "side re-pin with reason")
        g.git(repo, "checkout", "-q", "main")
        (repo / "README").write_text("x\n", encoding="utf-8")
        g.commit_all(repo, "main work")
        g.git(repo, "merge", "-q", "--no-ff", "-m", "merge side", "side")
        rc, out, _ = g.run([sys.executable, "-I", SCRIPT, "--repo", repo, "--range", f"{base}..HEAD", "--json"])
        g.check(rc == 0 and '"violations": 0' in out, f"merge commits are not events: {out}")
        # hex-only test-source change is an event
        (repo / "tests" / "check.cpp").write_text(f'const char* kPin = "{H2}";\n', encoding="utf-8")
        sha = g.commit_all(repo, "move pin")
        rc, out, _ = check_one(repo, sha)
        g.check(rc == 1 and "tests/check.cpp" in out, f"a hex-only test source change needs a cause: {out}")
        # usage errors
        rc, out, _ = g.run([sys.executable, "-I", SCRIPT, "--repo", repo, "--range", "nosuch..HEAD"])
        g.check(rc == 2, f"a bad range is a usage error (2): {rc} {out}")
    finally:
        g.rmtree(tmp)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--cmake", default="cmake")
    ap.parse_args()
    return g.main_wrapper(NAME, body)


if __name__ == "__main__":
    sys.exit(main())
