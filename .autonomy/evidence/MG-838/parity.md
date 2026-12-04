# MG-838 (R6-262) parity record: mg_ledger record, set, extend, wording and lint

Revision tested: 5887546efd3f5aec3719415ac1a999bd497c0ed1 (feat/mg-838-ledger-cpp-part2 with main merged at d526a434f). ledger.py stays live; the cutover
is R6-264 (parity before deletion). All differential cases run on scratch copies of the ledger; the live
.autonomy/ledger.json SHA-256 is f08cdf6453fd8529c0a3a457b24db06eb9b58421011a942ce194f30783a9cc87 before and after
every run below (unchanged).

| ledger.py command | mg_ledger command | Test | Cases | Result |
|---|---|---|---|---|
| record (cmd_record, fill_started) | record | governance.r6_ledger_cpp_record_diff | 9 (01-09) | all SAME |
| extend rounds 4/5/6 (cmd_extend, plan_extend, build_manifest) | extend | governance.r6_ledger_cpp_record_diff | 11 (10-20) | all SAME |
| set (cmd_set, no-reopen rule, owner override) | set | governance.r6_ledger_cpp_set_diff | 9 (01-09) | all SAME |
| wording (cmd_wording) | wording | governance.r6_ledger_cpp_set_diff | 6 (10-15) | all SAME |
| lint (cmd_lint, lint_transitions, premerge_check.frozen_findings) | lint | governance.r6_ledger_cpp_lint_diff | 8 (01-08) | all SAME |
| usage errors of the five commands (argparse exit 2) | same | governance.r6_ledger_cpp_negative | 14 checks (7 per tool) | pass |

SAME means equal exit code, equal stdout line for line, and equal SHA-256 of every written file (ledger copy and,
for extend --write-manifest, the manifest). Per-case reports: ledger-diff.md (43 SAME, 0 DIFFERENT).

## ctest -N name diff

ctest-names-before.txt (1303 names, before this feature) against ctest-names-after.txt (1311 names, after merging
main): no name removed or renamed. Added: the three MG-838 tests governance.r6_ledger_cpp_record_diff,
governance.r6_ledger_cpp_set_diff, governance.r6_ledger_cpp_lint_diff, plus five names that arrived with main
(MG-831: core.r6_mgl_pickup_sounds, docs.r6_model_reference_pickup, unit.r6_mcp_validate_matches_cli; MG-841:
governance.r6_gate_workflow_manifest_equal, governance.r6_gate_workflow_resume). Full diff: ctest-names.diff.

## Run records

| Run | Command | Exit | Log | Log SHA-256 |
|---|---|---|---|---|
| test-first (before the commands) | ctest -R the three tests | 8 | test-first-failing.log | 26d4b12791e9f3e225404c4b458188497f6f8932321a389733f4a4dc46e3b50f |
| Release build | cmake --build --preset windows-msvc-release -j 8 (below normal) | 0 | build-release.log | c8e0b4617beb3738e3880c6a7c0b8f061ba98962597148bb14700928d23b9066 |
| count check | ctest --preset windows-msvc-release -N -R "^(...record_diff\|...set_diff\|...lint_diff)" | 0 | count-check.txt (Total Tests: 3) | e5c1b9925a6f665bed3cf460f8755368cdcccde4fe195099d6c1a5557a02f840 |
| named tests | R6RX form of P5, -j 8 below normal | 0 | named-tests.log (3/3) | 5ed47e01f3dbdad7b70754f41758913a17a29378a6cd857cdc6904ce81d85882 |
| ledger_cpp suite | ctest -R "^governance\.r6_ledger_cpp_" -j 8 | 0 | ledger-cpp-all.log (6/6) | 43f83fef26a51431c663240919da9c2cec1cc3c4e9ffce5d828c9df46304f4df |
| full Release | ctest --preset windows-msvc-release -j 8 (below normal) | 0 | full-release-ctest.log (1311/1311) | e4cf99a0c27287a57c4a56af54a2f02ec71694bcc5817a5f84a39a0bc7c69571 |
| core-release | skipped (B6, gate covers) | - | - | - |

## Notes

- MG-836's tools/repo_check has text, SHA-256 and process helpers that overlap tools/ledger's; not consolidated
  here (lead instruction), left to a later feature (plan A6).
- Known approximations (stderr wording only, exit and stdout equal): plan Known issues K1, K2, K6, K7.
