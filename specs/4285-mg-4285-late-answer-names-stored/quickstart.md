# Quickstart: MG-4285

1. Configure again (a test program is new), then build `mg_core_tests` and `test_mcp_fuzz` with the preset `agent-ninja-release`.
2. Run `ctest --preset agent-ninja-release -R "mg4285|test_mcp_fuzz|test_mcp_evolution|test_mcp_inspection|test_mcp_registry|mcp\.melody_harmonize|mcp\.r6_promote_merge|mg2443"`.
3. Planted faults, each alone: apply the patch, build again, see the named test fail, take the patch back.
   - `C:/GIT/MidiGenesis-tmp/spec-handover/planted-4285-late-answer-dropped.patch`: `mcp.mg4285.late_answers` and `mcp.mg4285.stored_merge`
   - `C:/GIT/MidiGenesis-tmp/spec-handover/planted-4285-stored-not-named-r2.patch`: `mcp.mg4285.stored_merge`, `mcp.mg4285.lost_answers` and `mcp.mg4285.kept_patch`
   - `C:/GIT/MidiGenesis-tmp/spec-handover/planted-4285-kept-patch-not-counted.patch` and `planted-4285-refused-verdict-not-named.patch` beside it: `mcp.mg4285.kept_patch`
4. The answers: [contracts/late-answers.md](contracts/late-answers.md).
