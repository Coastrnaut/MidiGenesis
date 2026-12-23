# Quickstart: MG-4283

1. Configure again (tests are new), then build the preset `agent-ninja-release`.
2. After the merge make the recorded tool list anew: `cmake/goldens_update.cmake`, class `mcp`. Only the lines of the ten tools of texts 11 to 17
   may change in `tests/fixtures/mcp/interop/tools.catalog.txt` because of this feature.
3. Run `ctest --preset agent-ninja-release -R "mg4283|cli\.exit_codes|cli\.help_output|cli\.chart_sound_programs|test_resilience|test_transcripts_message|core\.r6_exit_table_unified|ac02_mgl_usage_equals_readme|core\.workspace_archive_import_standalone|mcp_session_song|mcp\.stdio|factory_run|factory_cli_route|ws_host_messages|test_mcp_registry"`.
4. Planted fault: apply `C:/GIT/MidiGenesis-tmp/spec-handover/planted-4283-old-texts.patch` (it brings the old texts back), build again. Each check of
   step 3 that names a text must fail. Then take the patch back.
5. The texts: [contracts/texts.md](contracts/texts.md).
