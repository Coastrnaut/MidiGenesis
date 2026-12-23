# Quickstart: MG-4283

1. Configure again (tests are new), then build the preset `agent-ninja-release`.
2. After the merge make the recorded tool list anew: `cmake/goldens_update.cmake`, class `mcp`. Only the lines of the nine tools of texts 11 to 17
   may change in `tests/fixtures/mcp/interop/tools.catalog.txt` because of this feature. Then the list of the tool check:
   `mg_core_tests r6_toolsafety_audit_check census tests/cli/studio/toolsafety/census.golden.json --write`; the same nine `description_sha256`
   may change there. Neither file is edited by hand. `tests/fixtures/mcp/role-tool-texts.tsv` is not made anew: it holds the texts that must stay.
3. Run `ctest --preset agent-ninja-release -R "mg4283|cli\.exit_codes|cli\.help_output|cli\.chart_sound_programs|test_resilience|test_transcripts_message|core\.r6_exit_table_unified|ac02_mgl_usage_equals_readme|core\.workspace_archive_import_standalone|mcp_session_song|mcp\.stdio|factory_run|factory_cli_route|ws_host_messages|test_mcp_registry|test_mcp_role_tools|core\.role_tools|r6_tool"`.
4. Planted fault: apply `C:/GIT/MidiGenesis-tmp/spec-handover/planted-4283-old-texts.patch` (it brings the old texts back), build again. Each check of
   step 3 that names a text must fail. Then take the patch back.
   A second one alone: `C:/GIT/MidiGenesis-tmp/spec-handover/planted-4283-role-texts-change.patch` sends the new texts to the studio's roles.
   `mcp.mg4283.role_texts` must fail and name `chart.from_score` and `song.history`.
5. The texts: [contracts/texts.md](contracts/texts.md).
