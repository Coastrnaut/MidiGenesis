# Quickstart: MG-4283

1. Configure again (tests are new), then build the preset `agent-ninja-release`.
2. Run `ctest --preset agent-ninja-release -R "mg4283|cli\.exit_codes|cli\.help_output|cli\.chart_sound_programs|test_resilience|test_transcripts_message|core\.r6_exit_table_unified|ac02_mgl_usage_equals_readme|core\.workspace_archive_import_standalone|mcp_session_song|mcp\.stdio"`. The `mcp.stdio` tests
   show that no tool description and no guide for an AI changed.
3. Planted fault: apply `C:/GIT/MidiGenesis-tmp/spec-handover/planted-4283-old-texts.patch` (it brings the ten old texts back), build again. Each check of
   step 2 that names a text must fail. Then take the patch back.
4. The texts: [contracts/texts.md](contracts/texts.md).
