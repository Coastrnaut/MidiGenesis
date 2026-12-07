# Quickstart: MG-968

1. `git merge main`; build Release (build token); snapshot main's properties for the seven names.
2. Per file in plan order: assertion map, new test, mutation cases (planted dumps via `--dump-file`, run-time mutated
   journey records, the buffering stand-in, a failing MCP step); mutation run with the .py present; props compare; one
   commit with new + evidence + deletion + pending-list line.
3. Regenerate the adversarial fixture with the old and new generators into a work folder; both equal the committed file.
4. Run: `ctest --preset agent-ninja-release -R "^(core\.pianoroll_drums_oracle|core\.pianoroll_keyboard_oracle|workspace\.round5_cli_journey|docs\.round5_journey_oracles|docs\.round5_journey_oracles_negative|mcp\.end_to_end|mcp\.stdio_interactive|mcp\.adversarial_fixture_fresh|governance\.r7_test_oracle_allowlist|governance\.r7_tests_no_holdout_names|governance\.r6_no_python_tooling)$"` - all pass.
