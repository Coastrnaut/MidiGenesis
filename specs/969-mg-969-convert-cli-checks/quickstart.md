# Quickstart: MG-969

1. `git merge main`; record fixture sha256 pins; build Release (build token); snapshot main's properties for the 13
   names and the three metre generate tests.
2. Per file in plan order: assertion map, new program, registration, mutation cases (planted outputs through the `mg_cli_mutant` stand-in
   (research R8), work-folder copies, in-memory golden removal, inverted conditions); mutation run with the .py present;
   props compare; one commit with new + evidence + deletion + pending-list line + honesty-reasons edit.
3. Removal of mg_unittest_parallel.py: write the removal proof, reword the two comments, delete, drop its pending line.
4. Run: `ctest --preset agent-ninja-release -R "^(cli\.adherence|workspace\.album_cli|cli\.analyze_all_metrics|workspace\.cli_option_.*|cli\.option_needs_value|cli\.unknown_option|workspace\.ws_compose_cli|cli\.r6_export_report|cli\.r6_export_report_every_path|cli\.r6_version_json|cli\.r6_journeys|cli\.generate_profile_metre_.*|governance\.r7_test_oracle_allowlist|governance\.r7_tests_no_holdout_names|governance\.r6_no_python_tooling|governance\.r6_test_honesty)$"` - all pass.

Implemented (T019, 2026-12-07): same order as MG-967/968 (registration first, each .py deleted in its own commit after
its mutation run passed with the .py present). cli.analyze_all_metrics keeps main's properties (no TIMEOUT added).
The note to research about docs/lab/eng-support/tools/rp172_run.py and rp172_trace.py naming the removed
mg_unittest_parallel.py goes through the lead in the group hand-back (research-owned files, not edited here).
