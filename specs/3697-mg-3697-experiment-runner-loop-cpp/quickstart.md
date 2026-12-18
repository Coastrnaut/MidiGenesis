# Quickstart: verify MG-3697

Prerequisites: MG-3696 merged; slot build through the build token.

1. Record the old loop once, at the base revision, before the swap:
   `python -I -B scripts/experiments/review/tests/runner_equiv_test.py --record` writes runner_equiv.expected.json
   and names the base revision.
2. Build: `cmake --build --preset agent-ninja-release` (through the build token).
3. Replay: `ctest --preset agent-ninja-release -R "core\.experiment_(runner|rows)_equiv"`. Expected: every scripted
   run is byte-identical, files and report.
4. Unchanged tests: `ctest ... -R "experiment|review|arm|cli\.experiment"`. Expected: all pass, and no test file or
   entry_points.expected.json is changed.
5. Dev run by hand, before and after the swap on the same binaries: the planted funk-002 plan with
   `--workspace <tmp>`. Compare result.json, checkpoints, coverage.json and stdout with the FR-007 fields masked, and
   record both digests in tasks.md.
6. Line count: `run()` and its action driver are together at most 160 lines, and experiment.py is at least 150 lines shorter (SC-004).
