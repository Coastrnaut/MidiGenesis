# Quickstart: MG-968

1. `git merge main`; build Release (build token); snapshot main's properties for the seven names.
2. Per file in plan order: assertion map, new test, mutation cases (planted dumps via `--dump-file`, run-time mutated
   journey records, the buffering stand-in, a failing MCP step); mutation run with the .py present; props compare; one
   commit with new + evidence + deletion + pending-list line.
3. Regenerate the adversarial fixture with the old and new generators into a work folder; both equal the committed file.
4. Run: `ctest --preset agent-ninja-release -R "^(core\.pianoroll_drums_oracle|core\.pianoroll_keyboard_oracle|workspace\.round5_cli_journey|docs\.round5_journey_oracles|docs\.round5_journey_oracles_negative|mcp\.end_to_end|mcp\.stdio_interactive|mcp\.adversarial_fixture_fresh|governance\.r7_test_oracle_allowlist|governance\.r7_tests_no_holdout_names|governance\.r6_no_python_tooling)$"` - all pass.

Implemented (T015, 2026-12-07): new tests landed with their registrations first; each .py was deleted in its own later
commit after its mutation run passed with the .py present (evidence/<stem>.mutation-log.txt). Two callers outside the
tests/ registrations also ran deleted harnesses and now run the converted programs: `mg_repo_check
journey-record-hygiene` (process journey through `mg_core_tests round5_cli_journey`, needs only --ws) and `mg_repo_check
offline-probe smoke` (new required `--core-tests`, MCP step `mg_core_tests mcp_end_to_end`; release.offline_smoke and
cmake/release_regression.cmake pass it). round5_cli_journey's base-4 case compares with `--ignore-eol` (CRLF checkout).
