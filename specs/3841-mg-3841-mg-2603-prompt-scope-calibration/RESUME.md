# RESUME (MG-3841, slot 1, feat/g-splits-2)

Done: specify..analyze; code (preset_alias scope, aliases --scope/--profiles/--page/--check-page), tests registered,
dropped-list rows. MG-3850 and MG-3851 code also committed (their specs complete through analyze).
Next: build (midigenesis mg_core_tests midigenesis_ws mg_qt_tests mg_repo_check); paste `midigenesis aliases --page`
into docs/guides/engines.md "### Alias table"; run ctest -R "^(cli\.aliases|core\.profile_calibration_examples)";
interface index regen + check; test-honesty check; speckit-implement (tick T001-T016), converge; delete this file.
Then MG-3850/3851 tests: ctest -R "^(core\.archive_|core\.workspace_archive|test_workspace_archive|cli\.ws_export_compact)".
Known failures: none yet.
