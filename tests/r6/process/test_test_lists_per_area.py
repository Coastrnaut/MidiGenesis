"""MG-652 governance.r6_test_lists_per_area: tests are registered in per-area lists tests/<area>/CMakeLists.txt that the
top-level tests/CMakeLists.txt only includes; the split lost no test name.

Optional arguments (given by CTest): --ctest PATH --build-dir DIR --config CFG --options "QT=ON". With them, every
name of tests/r6/process/test-names-before-split.txt must still be listed by `ctest -N` when the options equal those the
snapshot was recorded with (the Release configuration of the windows-msvc preset)."""
import json
import re
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import planted as P  # noqa: E402
sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "tests" / "r6" / "runner"))
from tmpclean import cleanup_temp  # noqa: E402  (chore C11: temp folders removed, read-only files too)

TESTS = P.ROOT / "tests"
SNAPSHOT = Path(__file__).resolve().parent / "test-names-before-split.txt"
ARGS = {}
ADD_TEST = re.compile(r"^\s*add_test\s*\(", re.I)
INCLUDE = re.compile(r'^\s*include\s*\(\s*"?\$\{CMAKE_CURRENT_SOURCE_DIR\}/([^")\s]+)"?\s*\)', re.I)


def code_lines(text: str) -> list[str]:
    return [ln.split("#", 1)[0] for ln in text.splitlines()]


def problems(tests_dir: Path) -> list[str]:
    """Layout problems of a tests/ directory (top-level list includes only; per-area lists included and present)."""
    top = tests_dir / "CMakeLists.txt"
    lines = code_lines(top.read_text(encoding="utf-8"))
    out = [f"add_test in top-level {top.name} line {i}" for i, ln in enumerate(lines, 1) if ADD_TEST.match(ln)]
    included = {m.group(1) for ln in lines for m in [INCLUDE.match(ln)] if m}
    for rel in sorted(included):
        if not (tests_dir / rel).is_file():
            out.append(f"included list missing: tests/{rel}")
    for area in sorted(tests_dir.glob("*/CMakeLists.txt")):
        rel = area.relative_to(tests_dir).as_posix()
        if rel not in included:
            out.append(f"per-area list not included: tests/{rel}")
    return out


class Layout(unittest.TestCase):
    def test_repository_layout(self):
        self.assertEqual(problems(TESTS), [])

    def test_per_area_lists_exist(self):
        self.assertGreaterEqual(len(list(TESTS.glob("*/CMakeLists.txt"))), 5)

    def test_planted_regressions_fail(self):
        tmp = Path(tempfile.mkdtemp(prefix="mg652-lists-"))
        try:
            (tmp / "unit").mkdir()
            (tmp / "unit" / "CMakeLists.txt").write_text("add_test(NAME unit.a COMMAND x)\n", encoding="utf-8")
            (tmp / "orphan").mkdir()
            (tmp / "orphan" / "CMakeLists.txt").write_text("add_test(NAME orphan.a COMMAND x)\n", encoding="utf-8")
            (tmp / "CMakeLists.txt").write_text(
                'include("${CMAKE_CURRENT_SOURCE_DIR}/unit/CMakeLists.txt")\n'
                'include("${CMAKE_CURRENT_SOURCE_DIR}/gone/CMakeLists.txt")\n'
                "# add_test(NAME commented.out COMMAND x)\n"
                "  add_test(NAME back.in.top COMMAND x)\n", encoding="utf-8")
            got = problems(tmp)
            self.assertIn("add_test in top-level CMakeLists.txt line 4", got)
            self.assertIn("included list missing: tests/gone/CMakeLists.txt", got)
            self.assertIn("per-area list not included: tests/orphan/CMakeLists.txt", got)
            self.assertEqual(len(got), 3)
        finally:
            cleanup_temp(tmp)


class Names(unittest.TestCase):
    def test_snapshot_names_still_registered(self):
        self.assertTrue(SNAPSHOT.is_file(), "snapshot of the pre-split test names is missing")
        lines = SNAPSHOT.read_text(encoding="utf-8").splitlines()
        header = lines[0]
        names = [ln for ln in lines[1:] if ln.strip()]
        self.assertGreater(len(names), 1000)
        self.assertEqual(len(names), len(set(names)))
        if not ARGS.get("build_dir"):
            self.skipTest("no build directory given (run through CTest)")
        if header != f"# options: {ARGS.get('options', '')}":
            self.skipTest(f"build options differ from the snapshot ({header})")
        r = subprocess.run([ARGS["ctest"], "--test-dir", ARGS["build_dir"], "-C", ARGS["config"], "-N",
                            "--show-only=json-v1"], capture_output=True, text=True)
        self.assertEqual(r.returncode, 0, r.stderr)
        listed = {t["name"] for t in json.loads(r.stdout)["tests"]}
        # build.parallel_compile checks the Visual Studio project file, so only VS-generator trees register it.
        generator_only = {"build.parallel_compile"}
        # Off Windows, names registered only inside if(WIN32) blocks are listed in tests/windows_only.cmake, whose
        # registry rows carry present 0 there; those are not lost names. Windows keeps the full comparison.
        windows_only_absent = set()
        registry = Path(ARGS["build_dir"]) / "windows_only" / "registry.tsv"
        if sys.platform != "win32" and registry.is_file():
            for row in registry.read_text(encoding="utf-8").splitlines():
                cols = row.split("\t")
                if len(cols) == 3 and cols[2] == "0":
                    windows_only_absent.add(cols[0])
        missing = sorted(set(names) - listed - generator_only - windows_only_absent)
        self.assertEqual(missing, [], f"{len(missing)} test(s) of the snapshot are no longer registered")


if __name__ == "__main__":
    argv = [sys.argv[0]]
    it = iter(sys.argv[1:])
    for a in it:
        if a in ("--ctest", "--build-dir", "--config", "--options"):
            ARGS[a[2:].replace("-", "_")] = next(it)
        else:
            argv.append(a)
    unittest.main(argv=argv)
