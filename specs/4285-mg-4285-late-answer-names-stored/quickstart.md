# Quickstart: MG-4285

1. Configure again (a test program is new), then build `mg_core_tests` and `test_mcp_fuzz` with the preset `agent-ninja-release`.
2. Run `ctest --preset agent-ninja-release -R "mg4285|test_mcp_fuzz|test_mcp_evolution|mcp\.melody_harmonize"`.
3. Planted fault: apply `C:/GIT/MidiGenesis-tmp/spec-handover/planted-4285-late-answer-dropped.patch`, build again. `mcp.mg4285.late_answers` must fail.
   Then take the patch back.
4. The answers: [contracts/late-answers.md](contracts/late-answers.md).
