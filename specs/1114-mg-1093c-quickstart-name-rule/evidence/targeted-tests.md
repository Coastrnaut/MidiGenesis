# Evidence: MG-1093c targeted tests (T006)

Slot-2 Release build (agent-ninja-release, full, through the build token), round8/r8-small-fixes at 24394eeb4
(implementation in the commit "MG-1093c T003, T005"), 2026-12-10; tests through the test token.

Test first: with the T002/T004 cases and the old list, `composer_quickstart_check` failed at
`proposeFolderName("COM0") == "COM0 song"`; after T003/T005 it passes.

| Test | Result |
|------|--------|
| core.composer_quickstart (new proposal and location cases) | Passed |
| core.composer_* (7 tests: quickstart, templates, workbench_standalone, brief, access, history, plan_card) | Passed |
| test_quick_start_wizard (studio wizard, offscreen) | Passed |
| core.r8_reliability_paths_* (contain, links, root, device_names, unicode, unicode_cut, round_trip) | Passed |
| cli.r6_audit_export (with the .gitattributes chore on this branch) | Passed |
| core.redaction_parity, governance.r8_source_paths, governance.r8_source_paths_selftest | Passed |

## Governance and docs

`ctest -R "^(governance|docs)\."`: 420 tests, 409 passed, 2 skipped (corpus census, stored-corpus critique: no corpus in
the slot), 9 failed, all in the lead's known-failure list (r6_cli_reference_complete, r6_evidence_build_record,
r6_studio_client_catalog, r8_dispositions, r8_loc_census, r8_repo_check_subcommands, r8_module_edges,
r6_studio_catalog_docs, r6_studio_cli_reference). r8_loc_census reports 24 unclassified paths, all under resources/;
none names a file of this feature. governance.r8_source_paths, failing on the MG-1093b base, now passes (chore on this
branch: the redaction oracle cites src/ai/provider/claude_connect.cpp).
