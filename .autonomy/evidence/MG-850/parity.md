# MG-850 (R6-274) parity: Python originals vs mg_repo_check subcommands

Run on branch feat/mg-850-checks-round3-5-research before the switch-over commit, Release build of mg_repo_check.
Runner: `python -I out/mg850-parity/run.py <slot>` (not committed; planted roots under the slot's out/mg850-parity/,
written by each subcommand's `--plant DIR`). Each case runs the Python original and the subcommand on the same files.
Verdict = exit code, number of defect lines and the first 16 hex digits of the sha256 of the sorted defect lines
(summary lines excluded). Self-test cases compare the exit code and the summary line of the former harness with the
`--self-test` of the subcommand. `<slot>` stands for the slot checkout path.

Result: 150 cases, 0 verdict differences.

Source register reader (helpers/source_register.h vs scripts/source_register.py `load_register`, legacy JSON text with
indent 2): sha256 old 904caec29f52a1b757cc564659c462498334c5d286ecb4f1827ccdd54d890582, new 904caec29f52a1b757cc564659c462498334c5d286ecb4f1827ccdd54d890582 (identical).

## round3-research

| case | old exit | old defects | old digest | new exit | new defects | new digest | same |
|---|---|---|---|---|---|---|---|
| current-tree | 0 | 0 | e3b0c44298fc1c14 | 0 | 0 | e3b0c44298fc1c14 | yes |
| clean_copy | 0 | 0 | e3b0c44298fc1c14 | 0 | 0 | e3b0c44298fc1c14 | yes |
| mg304_blank_cell | 1 | 2 | f346637415ba1b6e | 1 | 2 | f346637415ba1b6e | yes |
| mg304_feature_out_of_range | 1 | 2 | d2abf826a784d7a9 | 1 | 2 | d2abf826a784d7a9 | yes |
| mg304_missing_guideline_row | 1 | 2 | 82e38533185e2e6d | 1 | 2 | 82e38533185e2e6d | yes |
| mg304_missing_required_source_in_row | 1 | 2 | e84e6313fe9597e8 | 1 | 2 | e84e6313fe9597e8 | yes |
| mg304_not_applicable | 1 | 2 | 92a2bc9551aa78aa | 1 | 2 | 92a2bc9551aa78aa | yes |
| mg304_partial_without_path | 1 | 10 | e3f8e4f1cce344d4 | 1 | 10 | e3f8e4f1cce344d4 | yes |
| mg304_test_prefix | 1 | 2 | d975298bdcf04a6d | 1 | 2 | d975298bdcf04a6d | yes |
| mg304_wrong_phase | 1 | 2 | 68be962b8e2bb78e | 1 | 2 | 68be962b8e2bb78e | yes |
| mg305_bad_severity | 1 | 2 | 69e09ffbcd92a642 | 1 | 2 | 69e09ffbcd92a642 | yes |
| mg305_coverage_inconsistent | 1 | 2 | e91da6c6fe9d46b2 | 1 | 2 | e91da6c6fe9d46b2 | yes |
| mg305_line_out_of_range | 1 | 2 | 9bbe785869cb3c0c | 1 | 2 | 9bbe785869cb3c0c | yes |
| mg305_missing_coverage_row | 1 | 2 | cde7a5ce66a2235b | 1 | 2 | cde7a5ce66a2235b | yes |
| mg305_missing_file | 1 | 2 | d73be1b5b2a12a61 | 1 | 2 | d73be1b5b2a12a61 | yes |
| mg305_missing_steps | 1 | 2 | 8157a34e265b935a | 1 | 2 | 8157a34e265b935a | yes |
| mg305_severity_order | 1 | 16 | 3c3b06c04c7fbb0e | 1 | 16 | 3c3b06c04c7fbb0e | yes |
| mg305_unknown_identifier | 1 | 2 | c9bebc43322a7ebc | 1 | 2 | c9bebc43322a7ebc | yes |
| mg306_bad_alternative_decision | 1 | 2 | 6655d58f8d665df7 | 1 | 2 | 6655d58f8d665df7 | yes |
| mg306_empty_decision | 1 | 2 | 72c3372dca16d596 | 1 | 2 | 72c3372dca16d596 | yes |
| mg306_no_copy_statement_missing | 1 | 2 | 1b6969893fac05e2 | 1 | 2 | 1b6969893fac05e2 | yes |
| mg306_too_few_conventions | 1 | 2 | 76044baec879ff1c | 1 | 2 | 76044baec879ff1c | yes |
| mg306_unverified_not_marked | 1 | 13 | 35502a3a4c3756ae | 1 | 13 | 35502a3a4c3756ae | yes |
| mg307_empty_limits | 1 | 2 | 42a3472bb4cfad8f | 1 | 2 | 42a3472bb4cfad8f | yes |
| mg307_single_study_theme | 1 | 2 | 42326e38b8515fdb | 1 | 2 | 42326e38b8515fdb | yes |
| mg307_too_few_studies | 1 | 5 | 14abd147e3b558d3 | 1 | 5 | 14abd147e3b558d3 | yes |
| mg307_verification_mismatch | 1 | 2 | 2fc294ab8f6a3fb1 | 1 | 2 | 2fc294ab8f6a3fb1 | yes |
| mg308_missing_criterion | 1 | 2 | 7d95964def5be60c | 1 | 2 | 7d95964def5be60c | yes |
| mg308_unlabelled_test | 1 | 2 | 3848ce7e77b42f3e | 1 | 2 | 3848ce7e77b42f3e | yes |
| mg308_wrong_ratio | 1 | 2 | 031ea60fc99318cd | 1 | 2 | 031ea60fc99318cd | yes |
| mg308_wrong_result | 1 | 2 | 66ae2be97c3064ee | 1 | 2 | 66ae2be97c3064ee | yes |
| missing_evidence_marker | 1 | 2 | 0c5475f1e04c8209 | 1 | 2 | 0c5475f1e04c8209 | yes |
| missing_note_exit_2 | 2 | 1 | d2de7715713d3feb | 2 | 1 | d2de7715713d3feb | yes |
| missing_section | 1 | 2 | 716d3913d920a335 | 1 | 2 | 716d3913d920a335 | yes |
| observed_evidence_wording | 1 | 3 | 00648051dca90ff9 | 1 | 3 | 00648051dca90ff9 | yes |
| source_missing_round3_field | 1 | 2 | 87730c90d51df8ee | 1 | 2 | 87730c90d51df8ee | yes |
| source_not_informing_feature | 1 | 2 | 634c6744ac41e4bd | 1 | 2 | 634c6744ac41e4bd | yes |
| unknown_source | 1 | 2 | e1e112a49ee36a24 | 1 | 2 | e1e112a49ee36a24 | yes |
| self-test | 0 | 0 | e3b0c44298fc1c14 | 0 | 0 | e3b0c44298fc1c14 | yes |

## round4-research

| case | old exit | old defects | old digest | new exit | new defects | new digest | same |
|---|---|---|---|---|---|---|---|
| current-tree | 0 | 0 | e3b0c44298fc1c14 | 0 | 0 | e3b0c44298fc1c14 | yes |
| bad_decision_id | 1 | 1 | 7fdbd9cd241b8979 | 1 | 1 | 7fdbd9cd241b8979 | yes |
| bad_owner-decision_column | 1 | 1 | 9daadcb8528153c3 | 1 | 1 | 9daadcb8528153c3 | yes |
| cited_source_removed_from_register | 1 | 1 | 1cafd8b33008d753 | 1 | 1 | 1cafd8b33008d753 | yes |
| clean_copy | 0 | 0 | e3b0c44298fc1c14 | 0 | 0 | e3b0c44298fc1c14 | yes |
| drop_limits_heading | 1 | 2 | 0b48bf827182e30f | 1 | 2 | 0b48bf827182e30f | yes |
| drop_topic_section | 1 | 1 | 6ef1b6ddd7582104 | 1 | 1 | 6ef1b6ddd7582104 | yes |
| duplicate_decision_id | 1 | 1 | 5c07f81cee6bfac7 | 1 | 1 | 5c07f81cee6bfac7 | yes |
| empty_verification | 1 | 1 | 27d4c83c530b8d70 | 1 | 1 | 27d4c83c530b8d70 | yes |
| fabricated_participants | 1 | 1 | 64aa4d6108f3629a | 1 | 1 | 64aa4d6108f3629a | yes |
| key-shaped_string | 1 | 1 | da9690de6cc40b76 | 1 | 1 | da9690de6cc40b76 | yes |
| missing_no-user-research_statement | 1 | 1 | 01b6012056aa5df8 | 1 | 1 | 01b6012056aa5df8 | yes |
| missing_note | 2 | 0 | e3b0c44298fc1c14 | 2 | 0 | e3b0c44298fc1c14 | yes |
| new_source_lacks_feature_in_informs | 1 | 1 | 1a389cde276dad4e | 1 | 1 | 1a389cde276dad4e | yes |
| new_source_lacks_owner_in_informs | 1 | 1 | 4cbec45bb382fd69 | 1 | 1 | 4cbec45bb382fd69 | yes |
| new_source_not_cited | 1 | 1 | 379c6cae02ce9ab0 | 1 | 1 | 379c6cae02ce9ab0 | yes |
| no_owner | 1 | 1 | 134ccbd0ea1a2605 | 1 | 1 | 134ccbd0ea1a2605 | yes |
| owner_outside_round_4 | 1 | 1 | b607e791e706ab21 | 1 | 1 | b607e791e706ab21 | yes |
| row_without_source | 1 | 2 | b9990c4d79a22951 | 1 | 2 | b9990c4d79a22951 | yes |
| too_few_limits | 1 | 1 | dac22a0ec242bcd8 | 1 | 1 | dac22a0ec242bcd8 | yes |
| uncovered_owner_decision | 1 | 1 | 75d60ef29145da42 | 1 | 1 | 75d60ef29145da42 | yes |
| uncovered_topic | 1 | 1 | cb647a204f3f4ad9 | 1 | 1 | cb647a204f3f4ad9 | yes |
| unknown_topic | 1 | 1 | 38c314ef76f19e3b | 1 | 1 | 38c314ef76f19e3b | yes |
| unknown_verification_kind | 1 | 1 | 27d4c83c530b8d70 | 1 | 1 | 27d4c83c530b8d70 | yes |
| unregistered_source | 1 | 2 | d0716db2b83c423e | 1 | 2 | d0716db2b83c423e | yes |
| user-profile_path | 1 | 1 | ec460d727c8821c3 | 1 | 1 | ec460d727c8821c3 | yes |
| self-test | 0 | 0 | e3b0c44298fc1c14 | 0 | 0 | e3b0c44298fc1c14 | yes |

## round5-research

| case | old exit | old defects | old digest | new exit | new defects | new digest | same |
|---|---|---|---|---|---|---|---|
| current-tree | 0 | 0 | e3b0c44298fc1c14 | 0 | 0 | e3b0c44298fc1c14 | yes |
| clean_copy | 0 | 0 | e3b0c44298fc1c14 | 0 | 0 | e3b0c44298fc1c14 | yes |
| drop_mg-620_row | 1 | 2 | 3a297fa97b9a8e0c | 1 | 2 | 3a297fa97b9a8e0c | yes |
| duplicate_mg-612_row | 1 | 2 | 089eb1bf39176af1 | 1 | 2 | 089eb1bf39176af1 | yes |
| empty_limit | 1 | 2 | 8849045a88614b94 | 1 | 2 | 8849045a88614b94 | yes |
| empty_test | 1 | 2 | 500f65324b667781 | 1 | 2 | 500f65324b667781 | yes |
| feature_map_missing | 1 | 2 | c9c349d068af23aa | 1 | 2 | c9c349d068af23aa | yes |
| informs_mismatch | 1 | 2 | 5a3382b0ad3c8958 | 1 | 2 | 5a3382b0ad3c8958 | yes |
| key_string | 1 | 2 | 63b190a17ce255bb | 1 | 2 | 63b190a17ce255bb | yes |
| limits_removed | 1 | 2 | 81c0d9106c3220bb | 1 | 2 | 81c0d9106c3220bb | yes |
| listening_claim | 1 | 2 | e5e6cbc83b6393ef | 1 | 2 | e5e6cbc83b6393ef | yes |
| missing_path | 1 | 3 | 168289e93e313129 | 1 | 3 | 168289e93e313129 | yes |
| no-listening_section_dropped | 1 | 2 | 30f4d3bbe01b9435 | 1 | 2 | 30f4d3bbe01b9435 | yes |
| no_evidence | 1 | 3 | f6ded60591a1f940 | 1 | 3 | f6ded60591a1f940 | yes |
| non-round-5_feature | 1 | 2 | 6f774b932243fa89 | 1 | 2 | 6f774b932243fa89 | yes |
| participants_claim | 1 | 2 | 3274d6f661b49962 | 1 | 2 | 3274d6f661b49962 | yes |
| plan_path_only | 1 | 2 | b04b540a84c08ae2 | 1 | 2 | b04b540a84c08ae2 | yes |
| profile_path | 1 | 2 | cbcfa3c65a303861 | 1 | 2 | cbcfa3c65a303861 | yes |
| stale_lab_path | 1 | 2 | 7ca67086f432290d | 1 | 2 | 7ca67086f432290d | yes |
| too_few_new_sources | 1 | 47 | 1153496edeecf26c | 1 | 47 | 1153496edeecf26c | yes |
| uncited_new_source | 1 | 2 | 91a4dbcf1b226781 | 1 | 2 | 91a4dbcf1b226781 | yes |
| unregistered_source | 1 | 6 | a1a75578e8965322 | 1 | 6 | a1a75578e8965322 | yes |
| self-test | 0 | 0 | e3b0c44298fc1c14 | 0 | 0 | e3b0c44298fc1c14 | yes |

## round3-guides

| case | old exit | old defects | old digest | new exit | new defects | new digest | same |
|---|---|---|---|---|---|---|---|
| current-tree MG-572 (ctest) | 0 | 0 | e3b0c44298fc1c14 | 0 | 0 | e3b0c44298fc1c14 | yes |
| current-tree MG-572 (static) | 1 | 17 | 798e6131f6968526 | 1 | 17 | 798e6131f6968526 | yes |
| current-tree MG-573 (ctest) | 0 | 0 | e3b0c44298fc1c14 | 0 | 0 | e3b0c44298fc1c14 | yes |
| current-tree MG-573 (static) | 1 | 37 | 8757af2ff071d821 | 1 | 37 | 8757af2ff071d821 | yes |
| current-tree MG-574 (ctest) | 0 | 0 | e3b0c44298fc1c14 | 0 | 0 | e3b0c44298fc1c14 | yes |
| current-tree MG-574 (static) | 1 | 108 | c886aa1fbfdf5abd | 1 | 108 | c886aa1fbfdf5abd | yes |
| current-tree MG-604 (ctest) | 0 | 0 | e3b0c44298fc1c14 | 0 | 0 | e3b0c44298fc1c14 | yes |
| current-tree MG-604 (static) | 1 | 45 | cc195ff386e18677 | 1 | 45 | cc195ff386e18677 | yes |
| mg-572_clean_copy | 0 | 0 | e3b0c44298fc1c14 | 0 | 0 | e3b0c44298fc1c14 | yes |
| mg-572_menu_path_not_in_bold | 1 | 1 | ee178999b7217b06 | 1 | 1 | ee178999b7217b06 | yes |
| mg-572_migration_row_removed | 1 | 1 | a9a27c736646c7d3 | 1 | 1 | a9a27c736646c7d3 | yes |
| mg-572_missing_anchor | 1 | 1 | 7030b862da0f3751 | 1 | 1 | 7030b862da0f3751 | yes |
| mg-572_missing_link_target | 1 | 1 | d10eecc80c4893ab | 1 | 1 | d10eecc80c4893ab | yes |
| mg-572_new_migration_not_documented | 1 | 2 | bc1896d44e1b32be | 1 | 2 | bc1896d44e1b32be | yes |
| mg-572_undocumented_key | 1 | 1 | b2f72baed6818918 | 1 | 1 | b2f72baed6818918 | yes |
| mg-572_unknown_menu_path | 1 | 1 | 4c34dd20aec8d6a6 | 1 | 1 | 4c34dd20aec8d6a6 | yes |
| mg-572_unregistered_test | 1 | 1 | 8bd049a62a9112fb | 1 | 1 | 8bd049a62a9112fb | yes |
| mg-572_wrong_current_version | 1 | 1 | c87fa864bb2b541f | 1 | 1 | c87fa864bb2b541f | yes |
| mg-572_wrong_file_name | 1 | 1 | db88c585ca0bd506 | 1 | 1 | db88c585ca0bd506 | yes |
| mg-572_wrong_key_after_a_command | 1 | 2 | c0bdeb8f8afa4176 | 1 | 2 | c0bdeb8f8afa4176 | yes |
| mg-572_wrong_table_name | 1 | 2 | 778501be570d5f1a | 1 | 2 | 778501be570d5f1a | yes |
| mg-573_clean_copy | 0 | 0 | e3b0c44298fc1c14 | 0 | 0 | e3b0c44298fc1c14 | yes |
| mg-573_drawn__non-native__image | 1 | 1 | 3ea6fc55a0142a6f | 1 | 1 | 3ea6fc55a0142a6f | yes |
| mg-573_menu_path_not_in_bold | 1 | 1 | 2081c7f8665ea8ac | 1 | 1 | 2081c7f8665ea8ac | yes |
| mg-573_missing_anchor | 1 | 1 | 08c484cfed1234fb | 1 | 1 | 08c484cfed1234fb | yes |
| mg-573_missing_link_target | 1 | 1 | fdb7f2014f124667 | 1 | 1 | fdb7f2014f124667 | yes |
| mg-573_missing_screenshot | 1 | 2 | c8e45035f77dca29 | 1 | 2 | c8e45035f77dca29 | yes |
| mg-573_obsolete_menu_name | 1 | 1 | c372f8f9714e61d7 | 1 | 1 | c372f8f9714e61d7 | yes |
| mg-573_undocumented_key | 1 | 1 | 0c1d58e180f5b773 | 1 | 1 | 0c1d58e180f5b773 | yes |
| mg-573_unknown_menu_path | 1 | 1 | 86eae0264bb8a5db | 1 | 1 | 86eae0264bb8a5db | yes |
| mg-573_unregistered_test | 1 | 1 | 3bf28cd0a2b3007e | 1 | 1 | 3bf28cd0a2b3007e | yes |
| mg-573_wrong_key_after_a_command | 1 | 2 | 4d1401f6cdab11d8 | 1 | 2 | 4d1401f6cdab11d8 | yes |
| mg-574_clean_copy | 0 | 0 | e3b0c44298fc1c14 | 0 | 0 | e3b0c44298fc1c14 | yes |
| mg-574_menu_path_not_in_bold | 1 | 1 | 4c12fb3015230542 | 1 | 1 | 4c12fb3015230542 | yes |
| mg-574_missing_anchor | 1 | 1 | e36e1f240ea08acd | 1 | 1 | e36e1f240ea08acd | yes |
| mg-574_missing_link_target | 1 | 1 | 649b87c8df17f556 | 1 | 1 | 649b87c8df17f556 | yes |
| mg-574_undocumented_key | 1 | 1 | 25ad98b2e7006bff | 1 | 1 | 25ad98b2e7006bff | yes |
| mg-574_unknown_menu_path | 1 | 1 | 0786419ad22dce03 | 1 | 1 | 0786419ad22dce03 | yes |
| mg-574_unregistered_test | 1 | 1 | 57d7d84abf451dcf | 1 | 1 | 57d7d84abf451dcf | yes |
| mg-574_workflow_without_a_test | 1 | 1 | 7b4ff473f5a29d68 | 1 | 1 | 7b4ff473f5a29d68 | yes |
| mg-574_wrong_key_after_a_command | 1 | 2 | 58e08a937c8d4d2e | 1 | 2 | 58e08a937c8d4d2e | yes |
| mg-604_ai-first_step_duplicated | 1 | 2 | 2934f8e9e0a1b472 | 1 | 2 | 2934f8e9e0a1b472 | yes |
| mg-604_ai-first_step_missing | 1 | 7 | ac44bc5fb06f4f05 | 1 | 7 | ac44bc5fb06f4f05 | yes |
| mg-604_ai-first_step_without_its_subject | 1 | 1 | dc1ff24d95ea06dd | 1 | 1 | dc1ff24d95ea06dd | yes |
| mg-604_ai-first_steps_out_of_order | 1 | 2 | a8d5ef84626db53d | 1 | 2 | a8d5ef84626db53d | yes |
| mg-604_billing_wording_missing | 1 | 1 | 0eef84ece597cd57 | 1 | 1 | 0eef84ece597cd57 | yes |
| mg-604_clean_copy | 0 | 0 | e3b0c44298fc1c14 | 0 | 0 | e3b0c44298fc1c14 | yes |
| mg-604_consent_wording_missing | 1 | 1 | 09a6c6e73ee18ad2 | 1 | 1 | 09a6c6e73ee18ad2 | yes |
| mg-604_drawn__non-native__image | 1 | 1 | 3ea6fc55a0142a6f | 1 | 1 | 3ea6fc55a0142a6f | yes |
| mg-604_menu_path_not_in_bold | 1 | 1 | 2081c7f8665ea8ac | 1 | 1 | 2081c7f8665ea8ac | yes |
| mg-604_missing_anchor | 1 | 1 | 08c484cfed1234fb | 1 | 1 | 08c484cfed1234fb | yes |
| mg-604_missing_link_target | 1 | 1 | fdb7f2014f124667 | 1 | 1 | fdb7f2014f124667 | yes |
| mg-604_obsolete_first-run_path | 1 | 1 | 102c89dad1d21564 | 1 | 1 | 102c89dad1d21564 | yes |
| mg-604_offline_section_missing | 1 | 1 | d3f94907c4976f36 | 1 | 1 | d3f94907c4976f36 | yes |
| mg-604_retired_menu__view___panels_ | 1 | 1 | 18a5c401e1264273 | 1 | 1 | 18a5c401e1264273 | yes |
| mg-604_step_without_a_test | 1 | 1 | 7b6e40d1db940a8f | 1 | 1 | 7b6e40d1db940a8f | yes |
| mg-604_undocumented_key | 1 | 1 | 0c1d58e180f5b773 | 1 | 1 | 0c1d58e180f5b773 | yes |
| mg-604_unknown_menu_path | 1 | 1 | b686e45a7aa90b20 | 1 | 1 | b686e45a7aa90b20 | yes |
| mg-604_unregistered_test | 1 | 1 | 3bf28cd0a2b3007e | 1 | 1 | 3bf28cd0a2b3007e | yes |
| mg-604_wrong_key_after_a_command | 1 | 2 | 4d1401f6cdab11d8 | 1 | 2 | 4d1401f6cdab11d8 | yes |
| self-test | 0 | 0 | e3b0c44298fc1c14 | 0 | 0 | e3b0c44298fc1c14 | yes |

## Full output lines per case

```text
## round3-research / current-tree
old {'exit': 0, 'defects': 0, 'defects_digest': 'e3b0c44298fc1c14'}
new {'exit': 0, 'defects': 0, 'defects_digest': 'e3b0c44298fc1c14'}
  old| round3 research MG-304: OK (18/18 guidelines traced, 3 sources cited)
  old| round3 research MG-305: OK (17 findings, 18/18 heuristics assessed, 5 sources cited)
  old| round3 research MG-306: OK (10 conventions, 5 verified DAWs, 6 alternatives, 6 sources cited)
  old| round3 research MG-307: OK (7 primary studies, 3 full text, 5 themes, 7 sources cited)
  old| round3 research MG-308: OK (23 checklist items, 17/17 required criteria, 13 contrast rows recomputed, 10 sources cited)
  new| round3 research MG-304: OK (18/18 guidelines traced, 3 sources cited)
  new| round3 research MG-305: OK (17 findings, 18/18 heuristics assessed, 5 sources cited)
  new| round3 research MG-306: OK (10 conventions, 5 verified DAWs, 6 alternatives, 6 sources cited)
  new| round3 research MG-307: OK (7 primary studies, 3 full text, 5 themes, 7 sources cited)
  new| round3 research MG-308: OK (23 checklist items, 17/17 required criteria, 13 contrast rows recomputed, 10 sources cited)
## round3-research / clean_copy
old {'exit': 0, 'defects': 0, 'defects_digest': 'e3b0c44298fc1c14'}
new {'exit': 0, 'defects': 0, 'defects_digest': 'e3b0c44298fc1c14'}
  old| round3 research MG-304: OK (18/18 guidelines traced, 3 sources cited)
  old| round3 research MG-305: OK (17 findings, 18/18 heuristics assessed, 5 sources cited)
  old| round3 research MG-306: OK (10 conventions, 5 verified DAWs, 6 alternatives, 6 sources cited)
  old| round3 research MG-307: OK (7 primary studies, 3 full text, 5 themes, 7 sources cited)
  old| round3 research MG-308: OK (23 checklist items, 17/17 required criteria, 13 contrast rows recomputed, 10 sources cited)
  new| round3 research MG-304: OK (18/18 guidelines traced, 3 sources cited)
  new| round3 research MG-305: OK (17 findings, 18/18 heuristics assessed, 5 sources cited)
  new| round3 research MG-306: OK (10 conventions, 5 verified DAWs, 6 alternatives, 6 sources cited)
  new| round3 research MG-307: OK (7 primary studies, 3 full text, 5 themes, 7 sources cited)
  new| round3 research MG-308: OK (23 checklist items, 17/17 required criteria, 13 contrast rows recomputed, 10 sources cited)
## round3-research / mg304_blank_cell
old {'exit': 1, 'defects': 2, 'defects_digest': 'f346637415ba1b6e'}
new {'exit': 1, 'defects': 2, 'defects_digest': 'f346637415ba1b6e'}
  old| ERROR MG-304 row G4: column 'Requirement' empty
  old| FAIL: 1 violation(s)
  new| ERROR MG-304 row G4: column 'Requirement' empty
  new| FAIL: 1 violation(s)
## round3-research / mg304_feature_out_of_range
old {'exit': 1, 'defects': 2, 'defects_digest': 'd2abf826a784d7a9'}
new {'exit': 1, 'defects': 2, 'defects_digest': 'd2abf826a784d7a9'}
  old| ERROR MG-304 row G1 Features: feature MG-999 outside MG-302..MG-581
  old| FAIL: 1 violation(s)
  new| ERROR MG-304 row G1 Features: feature MG-999 outside MG-302..MG-581
  new| FAIL: 1 violation(s)
## round3-research / mg304_missing_guideline_row
old {'exit': 1, 'defects': 2, 'defects_digest': '82e38533185e2e6d'}
new {'exit': 1, 'defects': 2, 'defects_digest': '82e38533185e2e6d'}
  old| ERROR MG-304 row G9: guideline missing from traceability matrix
  old| FAIL: 1 violation(s)
  new| ERROR MG-304 row G9: guideline missing from traceability matrix
  new| FAIL: 1 violation(s)
## round3-research / mg304_missing_required_source_in_row
old {'exit': 1, 'defects': 2, 'defects_digest': 'e84e6313fe9597e8'}
new {'exit': 1, 'defects': 2, 'defects_digest': 'e84e6313fe9597e8'}
  old| ERROR MG-304 row G18: Sources must cite S311
  old| FAIL: 1 violation(s)
  new| ERROR MG-304 row G18: Sources must cite S311
  new| FAIL: 1 violation(s)
## round3-research / mg304_not_applicable
old {'exit': 1, 'defects': 2, 'defects_digest': '92a2bc9551aa78aa'}
new {'exit': 1, 'defects': 2, 'defects_digest': '92a2bc9551aa78aa'}
  old| ERROR MG-304 row G5: 'not applicable' is not allowed; state an adaptation or non-goal
  old| FAIL: 1 violation(s)
  new| ERROR MG-304 row G5: 'not applicable' is not allowed; state an adaptation or non-goal
  new| FAIL: 1 violation(s)
## round3-research / mg304_partial_without_path
old {'exit': 1, 'defects': 10, 'defects_digest': 'e3f8e4f1cce344d4'}
new {'exit': 1, 'defects': 10, 'defects_digest': 'e3f8e4f1cce344d4'}
  old| ERROR MG-304 row G1: 'partially present (baseline)' needs an existing repository path in backticks
  old| ERROR MG-304 row G2: 'partially present (baseline)' needs an existing repository path in backticks
  old| ERROR MG-304 row G8: 'partially present (baseline)' needs an existing repository path in backticks
  old| ERROR MG-304 row G9: 'partially present (baseline)' needs an existing repository path in backticks
  old| ERROR MG-304 row G10: 'partially present (baseline)' needs an existing repository path in backticks
  old| ERROR MG-304 row G11: 'partially present (baseline)' needs an existing repository path in backticks
  old| ERROR MG-304 row G14: 'partially present (baseline)' needs an existing repository path in backticks
  old| ERROR MG-304 row G16: 'partially present (baseline)' needs an existing repository path in backticks
  old| ERROR MG-304 row G17: 'partially present (baseline)' needs an existing repository path in backticks
  old| FAIL: 9 violation(s)
  new| ERROR MG-304 row G1: 'partially present (baseline)' needs an existing repository path in backticks
  new| ERROR MG-304 row G2: 'partially present (baseline)' needs an existing repository path in backticks
  new| ERROR MG-304 row G8: 'partially present (baseline)' needs an existing repository path in backticks
  new| ERROR MG-304 row G9: 'partially present (baseline)' needs an existing repository path in backticks
  new| ERROR MG-304 row G10: 'partially present (baseline)' needs an existing repository path in backticks
  new| ERROR MG-304 row G11: 'partially present (baseline)' needs an existing repository path in backticks
  new| ERROR MG-304 row G14: 'partially present (baseline)' needs an existing repository path in backticks
  new| ERROR MG-304 row G16: 'partially present (baseline)' needs an existing repository path in backticks
  new| ERROR MG-304 row G17: 'partially present (baseline)' needs an existing repository path in backticks
  new| FAIL: 9 violation(s)
## round3-research / mg304_test_prefix
old {'exit': 1, 'defects': 2, 'defects_digest': 'd975298bdcf04a6d'}
new {'exit': 1, 'defects': 2, 'defects_digest': 'd975298bdcf04a6d'}
  old| ERROR MG-304 row G2: Test must start with 'Automated:' or 'Owner walkthrough:'
  old| FAIL: 1 violation(s)
  new| ERROR MG-304 row G2: Test must start with 'Automated:' or 'Owner walkthrough:'
  new| FAIL: 1 violation(s)
## round3-research / mg304_wrong_phase
old {'exit': 1, 'defects': 2, 'defects_digest': '68be962b8e2bb78e'}
new {'exit': 1, 'defects': 2, 'defects_digest': '68be962b8e2bb78e'}
  old| ERROR MG-304 row G7: phase 'Over time' != 'When wrong'
  old| FAIL: 1 violation(s)
  new| ERROR MG-304 row G7: phase 'Over time' != 'When wrong'
  new| FAIL: 1 violation(s)
## round3-research / mg305_bad_severity
old {'exit': 1, 'defects': 2, 'defects_digest': '69e09ffbcd92a642'}
new {'exit': 1, 'defects': 2, 'defects_digest': '69e09ffbcd92a642'}
  old| ERROR MG-305 F01: severity '5' must be 1-4
  old| FAIL: 1 violation(s)
  new| ERROR MG-305 F01: severity '5' must be 1-4
  new| FAIL: 1 violation(s)
## round3-research / mg305_coverage_inconsistent
old {'exit': 1, 'defects': 2, 'defects_digest': 'e91da6c6fe9d46b2'}
new {'exit': 1, 'defects': 2, 'defects_digest': 'e91da6c6fe9d46b2'}
  old| ERROR MG-305 coverage row H1: findings ['F03', 'F04', 'F13', 'F14', 'F15', 'F17'] != findings naming it ['F02', 'F03', 'F04', 'F13', 'F14', 'F15', 'F17']
  old| FAIL: 1 violation(s)
  new| ERROR MG-305 coverage row H1: findings ['F03', 'F04', 'F13', 'F14', 'F15', 'F17'] != findings naming it ['F02', 'F03', 'F04', 'F13', 'F14', 'F15', 'F17']
  new| FAIL: 1 violation(s)
## round3-research / mg305_line_out_of_range
old {'exit': 1, 'defects': 2, 'defects_digest': '9bbe785869cb3c0c'}
new {'exit': 1, 'defects': 2, 'defects_digest': '9bbe785869cb3c0c'}
  old| ERROR MG-305 F03: evidence line 99999 beyond src/gui/editors.cpp (407 lines)
  old| FAIL: 1 violation(s)
  new| ERROR MG-305 F03: evidence line 99999 beyond src/gui/editors.cpp (407 lines)
  new| FAIL: 1 violation(s)
## round3-research / mg305_missing_coverage_row
old {'exit': 1, 'defects': 2, 'defects_digest': 'cde7a5ce66a2235b'}
new {'exit': 1, 'defects': 2, 'defects_digest': 'cde7a5ce66a2235b'}
  old| ERROR MG-305 coverage row H6 missing
  old| FAIL: 1 violation(s)
  new| ERROR MG-305 coverage row H6 missing
  new| FAIL: 1 violation(s)
## round3-research / mg305_missing_file
old {'exit': 1, 'defects': 2, 'defects_digest': 'd73be1b5b2a12a61'}
new {'exit': 1, 'defects': 2, 'defects_digest': 'd73be1b5b2a12a61'}
  old| ERROR MG-305 F02: evidence file src/gui/nope.cpp does not exist
  old| FAIL: 1 violation(s)
  new| ERROR MG-305 F02: evidence file src/gui/nope.cpp does not exist
  new| FAIL: 1 violation(s)
## round3-research / mg305_missing_steps
old {'exit': 1, 'defects': 2, 'defects_digest': '8157a34e265b935a'}
new {'exit': 1, 'defects': 2, 'defects_digest': '8157a34e265b935a'}
  old| ERROR MG-305 F01: reproduction steps need numbered steps '1.' and '2.'
  old| FAIL: 1 violation(s)
  new| ERROR MG-305 F01: reproduction steps need numbered steps '1.' and '2.'
  new| FAIL: 1 violation(s)
## round3-research / mg305_severity_order
old {'exit': 1, 'defects': 16, 'defects_digest': '3c3b06c04c7fbb0e'}
new {'exit': 1, 'defects': 16, 'defects_digest': '3c3b06c04c7fbb0e'}
  old| ERROR MG-305 F01: findings not sorted by severity (highest first)
  old| ERROR MG-305 F02: findings not sorted by severity (highest first)
  old| ERROR MG-305 F03: findings not sorted by severity (highest first)
  old| ERROR MG-305 F04: findings not sorted by severity (highest first)
  old| ERROR MG-305 F05: findings not sorted by severity (highest first)
  old| ERROR MG-305 F06: findings not sorted by severity (highest first)
  old| ERROR MG-305 F07: findings not sorted by severity (highest first)
  old| ERROR MG-305 F08: findings not sorted by severity (highest first)
  old| ERROR MG-305 F09: findings not sorted by severity (highest first)
  old| ERROR MG-305 F10: findings not sorted by severity (highest first)
  old| ERROR MG-305 F11: findings not sorted by severity (highest first)
  old| ERROR MG-305 F12: findings not sorted by severity (highest first)
  old| ERROR MG-305 F13: findings not sorted by severity (highest first)
  old| ERROR MG-305 F14: findings not sorted by severity (highest first)
  old| ERROR MG-305 F15: findings not sorted by severity (highest first)
  old| FAIL: 15 violation(s)
  new| ERROR MG-305 F01: findings not sorted by severity (highest first)
  new| ERROR MG-305 F02: findings not sorted by severity (highest first)
  new| ERROR MG-305 F03: findings not sorted by severity (highest first)
  new| ERROR MG-305 F04: findings not sorted by severity (highest first)
  new| ERROR MG-305 F05: findings not sorted by severity (highest first)
  new| ERROR MG-305 F06: findings not sorted by severity (highest first)
  new| ERROR MG-305 F07: findings not sorted by severity (highest first)
  new| ERROR MG-305 F08: findings not sorted by severity (highest first)
  new| ERROR MG-305 F09: findings not sorted by severity (highest first)
  new| ERROR MG-305 F10: findings not sorted by severity (highest first)
  new| ERROR MG-305 F11: findings not sorted by severity (highest first)
  new| ERROR MG-305 F12: findings not sorted by severity (highest first)
  new| ERROR MG-305 F13: findings not sorted by severity (highest first)
  new| ERROR MG-305 F14: findings not sorted by severity (highest first)
  new| ERROR MG-305 F15: findings not sorted by severity (highest first)
  new| FAIL: 15 violation(s)
## round3-research / mg305_unknown_identifier
old {'exit': 1, 'defects': 2, 'defects_digest': 'c9bebc43322a7ebc'}
new {'exit': 1, 'defects': 2, 'defects_digest': 'c9bebc43322a7ebc'}
  old| ERROR MG-305 F01: identifier 'actionDoesNotExist' not found in the cited files
  old| FAIL: 1 violation(s)
  new| ERROR MG-305 F01: identifier 'actionDoesNotExist' not found in the cited files
  new| FAIL: 1 violation(s)
## round3-research / mg306_bad_alternative_decision
old {'exit': 1, 'defects': 2, 'defects_digest': '6655d58f8d665df7'}
new {'exit': 1, 'defects': 2, 'defects_digest': '6655d58f8d665df7'}
  old| ERROR MG-306 A1: decision 'maybe' not in ('adopt', 'adopt as option', 'reject', 'defer')
  old| FAIL: 1 violation(s)
  new| ERROR MG-306 A1: decision 'maybe' not in ('adopt', 'adopt as option', 'reject', 'defer')
  new| FAIL: 1 violation(s)
## round3-research / mg306_empty_decision
old {'exit': 1, 'defects': 2, 'defects_digest': '72c3372dca16d596'}
new {'exit': 1, 'defects': 2, 'defects_digest': '72c3372dca16d596'}
  old| ERROR MG-306 row Edit scope control: column 'MidiGenesis decision' empty
  old| FAIL: 1 violation(s)
  new| ERROR MG-306 row Edit scope control: column 'MidiGenesis decision' empty
  new| FAIL: 1 violation(s)
## round3-research / mg306_no_copy_statement_missing
old {'exit': 1, 'defects': 2, 'defects_digest': '1b6969893fac05e2'}
new {'exit': 1, 'defects': 2, 'defects_digest': '1b6969893fac05e2'}
  old| ERROR MG-306 Assets and copying section lacks the no-copy statement
  old| FAIL: 1 violation(s)
  new| ERROR MG-306 Assets and copying section lacks the no-copy statement
  new| FAIL: 1 violation(s)
## round3-research / mg306_too_few_conventions
old {'exit': 1, 'defects': 2, 'defects_digest': '76044baec879ff1c'}
new {'exit': 1, 'defects': 2, 'defects_digest': '76044baec879ff1c'}
  old| ERROR MG-306 ## Convention comparison: 7 conventions; at least 8 conventions required
  old| FAIL: 1 violation(s)
  new| ERROR MG-306 ## Convention comparison: 7 conventions; at least 8 conventions required
  new| FAIL: 1 violation(s)
## round3-research / mg306_unverified_not_marked
old {'exit': 1, 'defects': 13, 'defects_digest': '35502a3a4c3756ae'}
new {'exit': 1, 'defects': 13, 'defects_digest': '35502a3a4c3756ae'}
  old| ERROR MG-306 S322 is a bibliographic-record source; mark the line 'unverified': '| S322 | Logic Pro | User Guide (Logic Pro for Mac 13.0), Us'
  old| ERROR MG-306 S322 is a bibliographic-record source; mark the line 'unverified': '| Active or target layer | One active clip among up to eight'
  old| ERROR MG-306 S322 is a bibliographic-record source; mark the line 'unverified': '| Context display | Inactive clips' notes greyed when Focus '
  old| ERROR MG-306 S322 is a bibliographic-record source; mark the line 'unverified': '| Edit scope control | Focus Mode toggle (button or N, hold '
  old| ERROR MG-306 S322 is a bibliographic-record source; mark the line 'unverified': '| Switching the active layer | Click a clip's notes or loop '
  old| ERROR MG-306 S322 is a bibliographic-record source; mark the line 'unverified': '| Locks | not documented in pages read | not documented in p'
  old| ERROR MG-306 S322 is a bibliographic-record source; mark the line 'unverified': '| Insertion target for new notes | Active clip | Active part'
  old| ERROR MG-306 S322 is a bibliographic-record source; mark the line 'unverified': '| View history versus undo | not documented in pages read | '
  old| ERROR MG-306 S322 is a bibliographic-record source; mark the line 'unverified': '| Audition while editing | Preview switch plays a note when '
  old| ERROR MG-306 S322 is a bibliographic-record source; mark the line 'unverified': '| Shared or linked copies | not documented in pages read | E'
  old| ERROR MG-306 S322 is a bibliographic-record source; mark the line 'unverified': '| Project alternatives and backups | not documented in pages'
  old| ERROR MG-306 S322 is a bibliographic-record source; mark the line 'unverified': '- Logic Pro (S322) was read by the lead in a browser, not by'
  old| FAIL: 12 violation(s)
  new| ERROR MG-306 S322 is a bibliographic-record source; mark the line 'unverified': '| S322 | Logic Pro | User Guide (Logic Pro for Mac 13.0), Us'
  new| ERROR MG-306 S322 is a bibliographic-record source; mark the line 'unverified': '| Active or target layer | One active clip among up to eight'
  new| ERROR MG-306 S322 is a bibliographic-record source; mark the line 'unverified': '| Context display | Inactive clips' notes greyed when Focus '
  new| ERROR MG-306 S322 is a bibliographic-record source; mark the line 'unverified': '| Edit scope control | Focus Mode toggle (button or N, hold '
  new| ERROR MG-306 S322 is a bibliographic-record source; mark the line 'unverified': '| Switching the active layer | Click a clip's notes or loop '
  new| ERROR MG-306 S322 is a bibliographic-record source; mark the line 'unverified': '| Locks | not documented in pages read | not documented in p'
  new| ERROR MG-306 S322 is a bibliographic-record source; mark the line 'unverified': '| Insertion target for new notes | Active clip | Active part'
  new| ERROR MG-306 S322 is a bibliographic-record source; mark the line 'unverified': '| View history versus undo | not documented in pages read | '
  new| ERROR MG-306 S322 is a bibliographic-record source; mark the line 'unverified': '| Audition while editing | Preview switch plays a note when '
  new| ERROR MG-306 S322 is a bibliographic-record source; mark the line 'unverified': '| Shared or linked copies | not documented in pages read | E'
  new| ERROR MG-306 S322 is a bibliographic-record source; mark the line 'unverified': '| Project alternatives and backups | not documented in pages'
  new| ERROR MG-306 S322 is a bibliographic-record source; mark the line 'unverified': '- Logic Pro (S322) was read by the lead in a browser, not by'
  new| FAIL: 12 violation(s)
## round3-research / mg307_empty_limits
old {'exit': 1, 'defects': 2, 'defects_digest': '42a3472bb4cfad8f'}
new {'exit': 1, 'defects': 2, 'defects_digest': '42a3472bb4cfad8f'}
  old| ERROR MG-307 row S328: column 'Limits' empty
  old| FAIL: 1 violation(s)
  new| ERROR MG-307 row S328: column 'Limits' empty
  new| FAIL: 1 violation(s)
## round3-research / mg307_single_study_theme
old {'exit': 1, 'defects': 2, 'defects_digest': '42326e38b8515fdb'}
new {'exit': 1, 'defects': 2, 'defects_digest': '42326e38b8515fdb'}
  old| ERROR MG-307 theme 'Agency and control through scoped steering' needs at least 2 studies from the study table
  old| FAIL: 1 violation(s)
  new| ERROR MG-307 theme 'Agency and control through scoped steering' needs at least 2 studies from the study table
  new| FAIL: 1 violation(s)
## round3-research / mg307_too_few_studies
old {'exit': 1, 'defects': 5, 'defects_digest': '14abd147e3b558d3'}
new {'exit': 1, 'defects': 5, 'defects_digest': '14abd147e3b558d3'}
  old| ERROR MG-307 ## Studies: 4 studies; at least 5 primary studies required
  old| ERROR MG-307 ## Studies: 1 full-text studies; at least 2 required
  old| ERROR MG-307 theme 'Audition and comparison' needs at least 2 studies from the study table
  old| ERROR MG-307 theme 'Ownership, delegation and provenance' needs at least 2 studies from the study table
  old| FAIL: 4 violation(s)
  new| ERROR MG-307 ## Studies: 4 studies; at least 5 primary studies required
  new| ERROR MG-307 ## Studies: 1 full-text studies; at least 2 required
  new| ERROR MG-307 theme 'Audition and comparison' needs at least 2 studies from the study table
  new| ERROR MG-307 theme 'Ownership, delegation and provenance' needs at least 2 studies from the study table
  new| FAIL: 4 violation(s)
## round3-research / mg307_verification_mismatch
old {'exit': 1, 'defects': 2, 'defects_digest': '2fc294ab8f6a3fb1'}
new {'exit': 1, 'defects': 2, 'defects_digest': '2fc294ab8f6a3fb1'}
  old| ERROR MG-307 S327: verification 'full text' != register 'abstract'
  old| FAIL: 1 violation(s)
  new| ERROR MG-307 S327: verification 'full text' != register 'abstract'
  new| FAIL: 1 violation(s)
## round3-research / mg308_missing_criterion
old {'exit': 1, 'defects': 2, 'defects_digest': '7d95964def5be60c'}
new {'exit': 1, 'defects': 2, 'defects_digest': '7d95964def5be60c'}
  old| ERROR MG-308 ## Desktop checklist: WCAG criterion 2.5.7 not covered by any item
  old| FAIL: 1 violation(s)
  new| ERROR MG-308 ## Desktop checklist: WCAG criterion 2.5.7 not covered by any item
  new| FAIL: 1 violation(s)
## round3-research / mg308_unlabelled_test
old {'exit': 1, 'defects': 2, 'defects_digest': '3848ce7e77b42f3e'}
new {'exit': 1, 'defects': 2, 'defects_digest': '3848ce7e77b42f3e'}
  old| ERROR MG-308 A11Y-01: Test must start with 'Automated:' or 'Manual:'
  old| FAIL: 1 violation(s)
  new| ERROR MG-308 A11Y-01: Test must start with 'Automated:' or 'Manual:'
  new| FAIL: 1 violation(s)
## round3-research / mg308_wrong_ratio
old {'exit': 1, 'defects': 2, 'defects_digest': '031ea60fc99318cd'}
new {'exit': 1, 'defects': 2, 'defects_digest': '031ea60fc99318cd'}
  old| ERROR MG-308 C01: stated ratio 15.81 != computed 15.31
  old| FAIL: 1 violation(s)
  new| ERROR MG-308 C01: stated ratio 15.81 != computed 15.31
  new| FAIL: 1 violation(s)
## round3-research / mg308_wrong_result
old {'exit': 1, 'defects': 2, 'defects_digest': '66ae2be97c3064ee'}
new {'exit': 1, 'defects': 2, 'defects_digest': '66ae2be97c3064ee'}
  old| ERROR MG-308 C01: result 'below' != 'meets'
  old| FAIL: 1 violation(s)
  new| ERROR MG-308 C01: result 'below' != 'meets'
  new| FAIL: 1 violation(s)
## round3-research / missing_evidence_marker
old {'exit': 1, 'defects': 2, 'defects_digest': '0c5475f1e04c8209'}
new {'exit': 1, 'defects': 2, 'defects_digest': '0c5475f1e04c8209'}
  old| ERROR MG-304 Evidence status section lacks the marker sentence
  old| FAIL: 1 violation(s)
  new| ERROR MG-304 Evidence status section lacks the marker sentence
  new| FAIL: 1 violation(s)
## round3-research / missing_note_exit_2
old {'exit': 2, 'defects': 1, 'defects_digest': 'd2de7715713d3feb'}
new {'exit': 2, 'defects': 1, 'defects_digest': 'd2de7715713d3feb'}
  old| ERROR MG-304 cannot read docs/lab/engineering/rounds/round3/research/human-ai-guidelines.md: [Errno 2] No such file or directory: 'C:\\GIT\\MidiGenesis\\.claude\\worktrees\\slot-3\\out\\mg850-parity\\round3-research\\missing_note_exit_2\\docs\\lab\\engineering\\rounds\\round3\\research\\human-ai-guidelines.md'
  new| ERROR MG-304 cannot read docs/lab/engineering/rounds/round3/research/human-ai-guidelines.md: [Errno 2] No such file or directory: 'C:\\GIT\\MidiGenesis\\.claude\\worktrees\\slot-3\\out\\mg850-parity\\round3-research\\missing_note_exit_2\\docs\\lab\\engineering\\rounds\\round3\\research\\human-ai-guidelines.md'
## round3-research / missing_section
old {'exit': 1, 'defects': 2, 'defects_digest': '716d3913d920a335'}
new {'exit': 1, 'defects': 2, 'defects_digest': '716d3913d920a335'}
  old| ERROR MG-304 section '## Limitations' missing
  old| FAIL: 1 violation(s)
  new| ERROR MG-304 section '## Limitations' missing
  new| FAIL: 1 violation(s)
## round3-research / observed_evidence_wording
old {'exit': 1, 'defects': 3, 'defects_digest': '00648051dca90ff9'}
new {'exit': 1, 'defects': 3, 'defects_digest': '00648051dca90ff9'}
  old| ERROR MG-304 observed-user-evidence wording 'our users' is not allowed
  old| ERROR MG-304 observed-user-evidence wording 'users preferred' is not allowed
  old| FAIL: 2 violation(s)
  new| ERROR MG-304 observed-user-evidence wording 'our users' is not allowed
  new| ERROR MG-304 observed-user-evidence wording 'users preferred' is not allowed
  new| FAIL: 2 violation(s)
## round3-research / source_missing_round3_field
old {'exit': 1, 'defects': 2, 'defects_digest': '87730c90d51df8ee'}
new {'exit': 1, 'defects': 2, 'defects_digest': '87730c90d51df8ee'}
  old| ERROR MG-304 source S310 lacks Round 3 field 'method'
  old| FAIL: 1 violation(s)
  new| ERROR MG-304 source S310 lacks Round 3 field 'method'
  new| FAIL: 1 violation(s)
## round3-research / source_not_informing_feature
old {'exit': 1, 'defects': 2, 'defects_digest': '634c6744ac41e4bd'}
new {'exit': 1, 'defects': 2, 'defects_digest': '634c6744ac41e4bd'}
  old| ERROR MG-304 source S311 does not list MG-304 in informs
  old| FAIL: 1 violation(s)
  new| ERROR MG-304 source S311 does not list MG-304 in informs
  new| FAIL: 1 violation(s)
## round3-research / unknown_source
old {'exit': 1, 'defects': 2, 'defects_digest': 'e1e112a49ee36a24'}
new {'exit': 1, 'defects': 2, 'defects_digest': 'e1e112a49ee36a24'}
  old| ERROR MG-304 cites unknown source S349 (not in docs/lab/engineering/research/register)
  old| FAIL: 1 violation(s)
  new| ERROR MG-304 cites unknown source S349 (not in docs/lab/engineering/research/register)
  new| FAIL: 1 violation(s)
## round4-research / current-tree
old {'exit': 0, 'defects': 0, 'defects_digest': 'e3b0c44298fc1c14'}
new {'exit': 0, 'defects': 0, 'defects_digest': 'e3b0c44298fc1c14'}
  old| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 0 defects
  new| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 0 defects
## round4-research / bad_decision_id
old {'exit': 1, 'defects': 1, 'defects_digest': '7fdbd9cd241b8979'}
new {'exit': 1, 'defects': 1, 'defects_digest': '7fdbd9cd241b8979'}
  old| ERROR decision: bad id 'D-05'
  old| round4 research MG-583: 26 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
  new| ERROR decision: bad id 'D-05'
  new| round4 research MG-583: 26 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
## round4-research / bad_owner-decision_column
old {'exit': 1, 'defects': 1, 'defects_digest': '9daadcb8528153c3'}
new {'exit': 1, 'defects': 1, 'defects_digest': '9daadcb8528153c3'}
  old| ERROR decision: R4-D14 owner-decision column must name OD-R4-n or '-'
  old| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
  new| ERROR decision: R4-D14 owner-decision column must name OD-R4-n or '-'
  new| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
## round4-research / cited_source_removed_from_register
old {'exit': 1, 'defects': 1, 'defects_digest': '1cafd8b33008d753'}
new {'exit': 1, 'defects': 1, 'defects_digest': '1cafd8b33008d753'}
  old| ERROR source: S1004 cited but not in docs/lab/engineering/research/register
  old| round4 research MG-583: 27 decisions, 19 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
  new| ERROR source: S1004 cited but not in docs/lab/engineering/research/register
  new| round4 research MG-583: 27 decisions, 19 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
## round4-research / clean_copy
old {'exit': 0, 'defects': 0, 'defects_digest': 'e3b0c44298fc1c14'}
new {'exit': 0, 'defects': 0, 'defects_digest': 'e3b0c44298fc1c14'}
  old| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 0 defects
  new| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 0 defects
## round4-research / drop_limits_heading
old {'exit': 1, 'defects': 2, 'defects_digest': '0b48bf827182e30f'}
new {'exit': 1, 'defects': 2, 'defects_digest': '0b48bf827182e30f'}
  old| ERROR structure: heading '## Limits' missing
  old| ERROR limits: 0 bullet points in '## Limits', minimum 3
  old| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 2 defects
  new| ERROR structure: heading '## Limits' missing
  new| ERROR limits: 0 bullet points in '## Limits', minimum 3
  new| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 2 defects
## round4-research / drop_topic_section
old {'exit': 1, 'defects': 1, 'defects_digest': '6ef1b6ddd7582104'}
new {'exit': 1, 'defects': 1, 'defects_digest': '6ef1b6ddd7582104'}
  old| ERROR structure: heading '## T4 Command palette' missing
  old| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
  new| ERROR structure: heading '## T4 Command palette' missing
  new| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
## round4-research / duplicate_decision_id
old {'exit': 1, 'defects': 1, 'defects_digest': '5c07f81cee6bfac7'}
new {'exit': 1, 'defects': 1, 'defects_digest': '5c07f81cee6bfac7'}
  old| ERROR decision: duplicate R4-D05
  old| round4 research MG-583: 26 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
  new| ERROR decision: duplicate R4-D05
  new| round4 research MG-583: 26 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
## round4-research / empty_verification
old {'exit': 1, 'defects': 1, 'defects_digest': '27d4c83c530b8d70'}
new {'exit': 1, 'defects': 1, 'defects_digest': '27d4c83c530b8d70'}
  old| ERROR decision: R4-D02 verification must be one of test/checker/inspection/owner-review ':' artefact
  old| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
  new| ERROR decision: R4-D02 verification must be one of test/checker/inspection/owner-review ':' artefact
  new| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
## round4-research / fabricated_participants
old {'exit': 1, 'defects': 1, 'defects_digest': '64aa4d6108f3629a'}
new {'exit': 1, 'defects': 1, 'defects_digest': '64aa4d6108f3629a'}
  old| ERROR fabrication: note contains 'our participants'
  old| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
  new| ERROR fabrication: note contains 'our participants'
  new| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
## round4-research / key-shaped_string
old {'exit': 1, 'defects': 1, 'defects_digest': 'da9690de6cc40b76'}
new {'exit': 1, 'defects': 1, 'defects_digest': 'da9690de6cc40b76'}
  old| ERROR hygiene: key-shaped string in note
  old| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
  new| ERROR hygiene: key-shaped string in note
  new| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
## round4-research / missing_no-user-research_statement
old {'exit': 1, 'defects': 1, 'defects_digest': '01b6012056aa5df8'}
new {'exit': 1, 'defects': 1, 'defects_digest': '01b6012056aa5df8'}
  old| ERROR fabrication: '## No user research' must state that no user research was done
  old| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
  new| ERROR fabrication: '## No user research' must state that no user research was done
  new| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
## round4-research / missing_note
old {'exit': 2, 'defects': 0, 'defects_digest': 'e3b0c44298fc1c14'}
new {'exit': 2, 'defects': 0, 'defects_digest': 'e3b0c44298fc1c14'}
  old| ERROR input: [Errno 2] No such file or directory: 'C:\\GIT\\MidiGenesis\\.claude\\worktrees\\slot-3\\out\\mg850-parity\\round4-research\\missing_note\\docs\\lab\\engineering\\rounds\\round4\\research\\onboarding-and-ia.md'
  new| ERROR input: [Errno 2] No such file or directory: 'C:\\GIT\\MidiGenesis\\.claude\\worktrees\\slot-3\\out\\mg850-parity\\round4-research\\missing_note\\docs\\lab\\engineering\\rounds\\round4\\research\\onboarding-and-ia.md'
## round4-research / new_source_lacks_feature_in_informs
old {'exit': 1, 'defects': 1, 'defects_digest': '1a389cde276dad4e'}
new {'exit': 1, 'defects': 1, 'defects_digest': '1a389cde276dad4e'}
  old| ERROR range: S994 does not list MG-583 in informs
  old| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
  new| ERROR range: S994 does not list MG-583 in informs
  new| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
## round4-research / new_source_lacks_owner_in_informs
old {'exit': 1, 'defects': 1, 'defects_digest': '4cbec45bb382fd69'}
new {'exit': 1, 'defects': 1, 'defects_digest': '4cbec45bb382fd69'}
  old| ERROR range: S994 cited by a decision owned by MG-589 but its informs lacks MG-589
  old| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
  new| ERROR range: S994 cited by a decision owned by MG-589 but its informs lacks MG-589
  new| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
## round4-research / new_source_not_cited
old {'exit': 1, 'defects': 1, 'defects_digest': '379c6cae02ce9ab0'}
new {'exit': 1, 'defects': 1, 'defects_digest': '379c6cae02ce9ab0'}
  old| ERROR range: S995 informs MG-583 but no decision cites it
  old| round4 research MG-583: 27 decisions, 19 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
  new| ERROR range: S995 informs MG-583 but no decision cites it
  new| round4 research MG-583: 27 decisions, 19 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
## round4-research / no_owner
old {'exit': 1, 'defects': 1, 'defects_digest': '134ccbd0ea1a2605'}
new {'exit': 1, 'defects': 1, 'defects_digest': '134ccbd0ea1a2605'}
  old| ERROR decision: R4-D03 has no owning feature
  old| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
  new| ERROR decision: R4-D03 has no owning feature
  new| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
## round4-research / owner_outside_round_4
old {'exit': 1, 'defects': 1, 'defects_digest': 'b607e791e706ab21'}
new {'exit': 1, 'defects': 1, 'defects_digest': 'b607e791e706ab21'}
  old| ERROR decision: R4-D03 owner MG-401 outside MG-584..MG-610
  old| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
  new| ERROR decision: R4-D03 owner MG-401 outside MG-584..MG-610
  new| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
## round4-research / row_without_source
old {'exit': 1, 'defects': 2, 'defects_digest': 'b9990c4d79a22951'}
new {'exit': 1, 'defects': 2, 'defects_digest': 'b9990c4d79a22951'}
  old| ERROR decision: R4-D01 has no source
  old| ERROR range: S1001 informs MG-583 but no decision cites it
  old| round4 research MG-583: 27 decisions, 19 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 2 defects
  new| ERROR decision: R4-D01 has no source
  new| ERROR range: S1001 informs MG-583 but no decision cites it
  new| round4 research MG-583: 27 decisions, 19 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 2 defects
## round4-research / too_few_limits
old {'exit': 1, 'defects': 1, 'defects_digest': 'dac22a0ec242bcd8'}
new {'exit': 1, 'defects': 1, 'defects_digest': 'dac22a0ec242bcd8'}
  old| ERROR limits: 1 bullet points in '## Limits', minimum 3
  old| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
  new| ERROR limits: 1 bullet points in '## Limits', minimum 3
  new| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
## round4-research / uncovered_owner_decision
old {'exit': 1, 'defects': 1, 'defects_digest': '75d60ef29145da42'}
new {'exit': 1, 'defects': 1, 'defects_digest': '75d60ef29145da42'}
  old| ERROR owner-decision: no decision for OD-R4-3
  old| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 4/5 owner decisions, 1 defects
  new| ERROR owner-decision: no decision for OD-R4-3
  new| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 4/5 owner decisions, 1 defects
## round4-research / uncovered_topic
old {'exit': 1, 'defects': 1, 'defects_digest': 'cb647a204f3f4ad9'}
new {'exit': 1, 'defects': 1, 'defects_digest': 'cb647a204f3f4ad9'}
  old| ERROR topic: no decision for T6 (Guided empty states)
  old| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 6/7 topics, 5/5 owner decisions, 1 defects
  new| ERROR topic: no decision for T6 (Guided empty states)
  new| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 6/7 topics, 5/5 owner decisions, 1 defects
## round4-research / unknown_topic
old {'exit': 1, 'defects': 1, 'defects_digest': '38c314ef76f19e3b'}
new {'exit': 1, 'defects': 1, 'defects_digest': '38c314ef76f19e3b'}
  old| ERROR decision: R4-D14 unknown topic T9
  old| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
  new| ERROR decision: R4-D14 unknown topic T9
  new| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
## round4-research / unknown_verification_kind
old {'exit': 1, 'defects': 1, 'defects_digest': '27d4c83c530b8d70'}
new {'exit': 1, 'defects': 1, 'defects_digest': '27d4c83c530b8d70'}
  old| ERROR decision: R4-D02 verification must be one of test/checker/inspection/owner-review ':' artefact
  old| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
  new| ERROR decision: R4-D02 verification must be one of test/checker/inspection/owner-review ':' artefact
  new| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
## round4-research / unregistered_source
old {'exit': 1, 'defects': 2, 'defects_digest': 'd0716db2b83c423e'}
new {'exit': 1, 'defects': 2, 'defects_digest': 'd0716db2b83c423e'}
  old| ERROR source: S9999 cited but not in docs/lab/engineering/research/register
  old| ERROR range: S1001 informs MG-583 but no decision cites it
  old| round4 research MG-583: 27 decisions, 19 new sources cited, 40 sources cited, 7/7 topics, 5/5 owner decisions, 2 defects
  new| ERROR source: S9999 cited but not in docs/lab/engineering/research/register
  new| ERROR range: S1001 informs MG-583 but no decision cites it
  new| round4 research MG-583: 27 decisions, 19 new sources cited, 40 sources cited, 7/7 topics, 5/5 owner decisions, 2 defects
## round4-research / user-profile_path
old {'exit': 1, 'defects': 1, 'defects_digest': 'ec460d727c8821c3'}
new {'exit': 1, 'defects': 1, 'defects_digest': 'ec460d727c8821c3'}
  old| ERROR hygiene: user-profile path in note
  old| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
  new| ERROR hygiene: user-profile path in note
  new| round4 research MG-583: 27 decisions, 20 new sources cited, 39 sources cited, 7/7 topics, 5/5 owner decisions, 1 defects
## round5-research / current-tree
old {'exit': 0, 'defects': 0, 'defects_digest': 'e3b0c44298fc1c14'}
new {'exit': 0, 'defects': 0, 'defects_digest': 'e3b0c44298fc1c14'}
  old| round5 research MG-613: 32/32 features, 32 rows, 29 new sources cited, 44 sources cited, 15 lab documents, 0 defects
  new| round5 research MG-613: 32/32 features, 32 rows, 29 new sources cited, 44 sources cited, 15 lab documents, 0 defects
## round5-research / clean_copy
old {'exit': 0, 'defects': 0, 'defects_digest': 'e3b0c44298fc1c14'}
new {'exit': 0, 'defects': 0, 'defects_digest': 'e3b0c44298fc1c14'}
  old| round5 research MG-613: 32/32 features, 32 rows, 29 new sources cited, 44 sources cited, 15 lab documents, 0 defects
  new| round5 research MG-613: 32/32 features, 32 rows, 29 new sources cited, 44 sources cited, 15 lab documents, 0 defects
## round5-research / drop_mg-620_row
old {'exit': 1, 'defects': 2, 'defects_digest': '3a297fa97b9a8e0c'}
new {'exit': 1, 'defects': 2, 'defects_digest': '3a297fa97b9a8e0c'}
  old| ERROR coverage: MG-620 has no traceability row
  old| FAIL: 1 defect(s)
  new| ERROR coverage: MG-620 has no traceability row
  new| FAIL: 1 defect(s)
## round5-research / duplicate_mg-612_row
old {'exit': 1, 'defects': 2, 'defects_digest': '089eb1bf39176af1'}
new {'exit': 1, 'defects': 2, 'defects_digest': '089eb1bf39176af1'}
  old| ERROR coverage: MG-612 has 2 traceability rows
  old| FAIL: 1 defect(s)
  new| ERROR coverage: MG-612 has 2 traceability rows
  new| FAIL: 1 defect(s)
## round5-research / empty_limit
old {'exit': 1, 'defects': 2, 'defects_digest': '8849045a88614b94'}
new {'exit': 1, 'defects': 2, 'defects_digest': '8849045a88614b94'}
  old| ERROR row: MG-625 has an empty limit cell
  old| FAIL: 1 defect(s)
  new| ERROR row: MG-625 has an empty limit cell
  new| FAIL: 1 defect(s)
## round5-research / empty_test
old {'exit': 1, 'defects': 2, 'defects_digest': '500f65324b667781'}
new {'exit': 1, 'defects': 2, 'defects_digest': '500f65324b667781'}
  old| ERROR row: MG-630 has an empty test cell
  old| FAIL: 1 defect(s)
  new| ERROR row: MG-630 has an empty test cell
  new| FAIL: 1 defect(s)
## round5-research / feature_map_missing
old {'exit': 1, 'defects': 2, 'defects_digest': 'c9c349d068af23aa'}
new {'exit': 1, 'defects': 2, 'defects_digest': 'c9c349d068af23aa'}
  old| ERROR range: feature_map.MG-614 does not list S1100
  old| FAIL: 1 defect(s)
  new| ERROR range: feature_map.MG-614 does not list S1100
  new| FAIL: 1 defect(s)
## round5-research / informs_mismatch
old {'exit': 1, 'defects': 2, 'defects_digest': '5a3382b0ad3c8958'}
new {'exit': 1, 'defects': 2, 'defects_digest': '5a3382b0ad3c8958'}
  old| ERROR range: S1100 is cited by MG-614 but its informs list lacks MG-614
  old| FAIL: 1 defect(s)
  new| ERROR range: S1100 is cited by MG-614 but its informs list lacks MG-614
  new| FAIL: 1 defect(s)
## round5-research / key_string
old {'exit': 1, 'defects': 2, 'defects_digest': '63b190a17ce255bb'}
new {'exit': 1, 'defects': 2, 'defects_digest': '63b190a17ce255bb'}
  old| ERROR hygiene: key-shaped string found
  old| FAIL: 1 defect(s)
  new| ERROR hygiene: key-shaped string found
  new| FAIL: 1 defect(s)
## round5-research / limits_removed
old {'exit': 1, 'defects': 2, 'defects_digest': '81c0d9106c3220bb'}
new {'exit': 1, 'defects': 2, 'defects_digest': '81c0d9106c3220bb'}
  old| ERROR limits: 0 bullets in '## Limits', at least 3 required
  old| FAIL: 1 defect(s)
  new| ERROR limits: 0 bullets in '## Limits', at least 3 required
  new| FAIL: 1 defect(s)
## round5-research / listening_claim
old {'exit': 1, 'defects': 2, 'defects_digest': 'e5e6cbc83b6393ef'}
new {'exit': 1, 'defects': 2, 'defects_digest': 'e5e6cbc83b6393ef'}
  old| ERROR fabrication: phrase 'we listened' claims listening or human research by this project
  old| FAIL: 1 defect(s)
  new| ERROR fabrication: phrase 'we listened' claims listening or human research by this project
  new| FAIL: 1 defect(s)
## round5-research / missing_path
old {'exit': 1, 'defects': 3, 'defects_digest': '168289e93e313129'}
new {'exit': 1, 'defects': 3, 'defects_digest': '168289e93e313129'}
  old| ERROR evidence: MG-616 path 'docs/lab/no-such-file.md' does not exist
  old| ERROR evidence: MG-616 cites neither a docs/lab path nor a registered source
  old| FAIL: 2 defect(s)
  new| ERROR evidence: MG-616 path 'docs/lab/no-such-file.md' does not exist
  new| ERROR evidence: MG-616 cites neither a docs/lab path nor a registered source
  new| FAIL: 2 defect(s)
## round5-research / no-listening_section_dropped
old {'exit': 1, 'defects': 2, 'defects_digest': '30f4d3bbe01b9435'}
new {'exit': 1, 'defects': 2, 'defects_digest': '30f4d3bbe01b9435'}
  old| ERROR structure: missing section '## No listening or user research'
  old| FAIL: 1 defect(s)
  new| ERROR structure: missing section '## No listening or user research'
  new| FAIL: 1 defect(s)
## round5-research / no_evidence
old {'exit': 1, 'defects': 3, 'defects_digest': 'f6ded60591a1f940'}
new {'exit': 1, 'defects': 3, 'defects_digest': 'f6ded60591a1f940'}
  old| ERROR evidence: MG-617 cites no source ID and no repository path
  old| ERROR evidence: MG-617 cites neither a docs/lab path nor a registered source
  old| FAIL: 2 defect(s)
  new| ERROR evidence: MG-617 cites no source ID and no repository path
  new| ERROR evidence: MG-617 cites neither a docs/lab path nor a registered source
  new| FAIL: 2 defect(s)
## round5-research / non-round-5_feature
old {'exit': 1, 'defects': 2, 'defects_digest': '6f774b932243fa89'}
new {'exit': 1, 'defects': 2, 'defects_digest': '6f774b932243fa89'}
  old| ERROR row: feature 'MG-611' is not a Round 5 ID (MG-612..MG-643)
  old| FAIL: 1 defect(s)
  new| ERROR row: feature 'MG-611' is not a Round 5 ID (MG-612..MG-643)
  new| FAIL: 1 defect(s)
## round5-research / participants_claim
old {'exit': 1, 'defects': 2, 'defects_digest': '3274d6f661b49962'}
new {'exit': 1, 'defects': 2, 'defects_digest': '3274d6f661b49962'}
  old| ERROR fabrication: phrase 'our participants' claims listening or human research by this project
  old| FAIL: 1 defect(s)
  new| ERROR fabrication: phrase 'our participants' claims listening or human research by this project
  new| FAIL: 1 defect(s)
## round5-research / plan_path_only
old {'exit': 1, 'defects': 2, 'defects_digest': 'b04b540a84c08ae2'}
new {'exit': 1, 'defects': 2, 'defects_digest': 'b04b540a84c08ae2'}
  old| ERROR evidence: MG-641 cites neither a docs/lab path nor a registered source
  old| FAIL: 1 defect(s)
  new| ERROR evidence: MG-641 cites neither a docs/lab path nor a registered source
  new| FAIL: 1 defect(s)
## round5-research / profile_path
old {'exit': 1, 'defects': 2, 'defects_digest': 'cbcfa3c65a303861'}
new {'exit': 1, 'defects': 2, 'defects_digest': 'cbcfa3c65a303861'}
  old| ERROR hygiene: user-profile path found
  old| FAIL: 1 defect(s)
  new| ERROR hygiene: user-profile path found
  new| FAIL: 1 defect(s)
## round5-research / stale_lab_path
old {'exit': 1, 'defects': 2, 'defects_digest': '7ca67086f432290d'}
new {'exit': 1, 'defects': 2, 'defects_digest': '7ca67086f432290d'}
  old| ERROR lab-index: 'docs/lab/mcp-trial-old.md' does not exist under docs/lab/
  old| FAIL: 1 defect(s)
  new| ERROR lab-index: 'docs/lab/mcp-trial-old.md' does not exist under docs/lab/
  new| FAIL: 1 defect(s)
## round5-research / too_few_new_sources
old {'exit': 1, 'defects': 47, 'defects_digest': '1153496edeecf26c'}
new {'exit': 1, 'defects': 47, 'defects_digest': '1153496edeecf26c'}
  old| ERROR evidence: MG-613 cites S1105, which is not in the source register
  old| ERROR evidence: MG-613 cites S1108, which is not in the source register
  old| ERROR evidence: MG-614 cites S1100, which is not in the source register
  old| ERROR evidence: MG-614 cites S1102, which is not in the source register
  old| ERROR evidence: MG-615 cites S1114, which is not in the source register
  old| ERROR evidence: MG-615 cites S1116, which is not in the source register
  old| ERROR evidence: MG-619 cites S1101, which is not in the source register
  old| ERROR evidence: MG-619 cites S1108, which is not in the source register
  old| ERROR evidence: MG-620 cites S1120, which is not in the source register
  old| ERROR evidence: MG-621 cites S1120, which is not in the source register
  old| ERROR evidence: MG-622 cites S1108, which is not in the source register
  old| ERROR evidence: MG-623 cites S1114, which is not in the source register
  old| ERROR evidence: MG-623 cites S1115, which is not in the source register
  old| ERROR evidence: MG-623 cites S1120, which is not in the source register
  old| ERROR evidence: MG-623 cites S1121, which is not in the source register
  old| ERROR evidence: MG-625 cites S1101, which is not in the source register
  old| ERROR evidence: MG-625 cites S1106, which is not in the source register
  old| ERROR evidence: MG-625 cites S1109, which is not in the source register
  old| ERROR evidence: MG-625 cites S1110, which is not in the source register
  old| ERROR evidence: MG-625 cites S1126, which is not in the source register
  old| ERROR evidence: MG-626 cites S1107, which is not in the source register
  old| ERROR evidence: MG-627 cites S1107, which is not in the source register
  old| ERROR evidence: MG-628 cites S1104, which is not in the source register
  old| ERROR evidence: MG-628 cites S1105, which is not in the source register
  old| ERROR evidence: MG-629 cites S1111, which is not in the source register
  old| ERROR evidence: MG-629 cites S1112, which is not in the source register
  old| ERROR evidence: MG-629 cites S1113, which is not in the source register
  old| ERROR evidence: MG-630 cites S1112, which is not in the source register
  old| ERROR evidence: MG-630 cites S1116, which is not in the source register
  old| ERROR evidence: MG-631 cites S1117, which is not in the source register
  old| ERROR evidence: MG-631 cites S1118, which is not in the source register
  old| ERROR evidence: MG-631 cites S1119, which is not in the source register
  old| ERROR evidence: MG-632 cites S1114, which is not in the source register
  old| ERROR evidence: MG-632 cites S1122, which is not in the source register
  old| ERROR evidence: MG-633 cites S1103, which is not in the source register
  old| ERROR evidence: MG-633 cites S1127, which is not in the source register
  old| ERROR evidence: MG-635 cites S1120, which is not in the source register
  old| ERROR evidence: MG-635 cites S1121, which is not in the source register
  old| ERROR evidence: MG-637 cites S1101, which is not in the source register
  old| ERROR evidence: MG-639 cites S1123, which is not in the source register
  old| ERROR evidence: MG-639 cites S1124, which is not in the source register
  old| ERROR evidence: MG-639 cites S1125, which is not in the source register
  old| ERROR evidence: MG-639 cites neither a docs/lab path nor a registered source
  old| ERROR evidence: MG-640 cites S1128, which is not in the source register
  old| ERROR evidence: MG-642 cites S1126, which is not in the source register
  old| ERROR range: 0 sources in S1100..S1149, at least 20 required
  old| FAIL: 46 defect(s)
  new| ERROR evidence: MG-613 cites S1105, which is not in the source register
  new| ERROR evidence: MG-613 cites S1108, which is not in the source register
  new| ERROR evidence: MG-614 cites S1100, which is not in the source register
  new| ERROR evidence: MG-614 cites S1102, which is not in the source register
  new| ERROR evidence: MG-615 cites S1114, which is not in the source register
  new| ERROR evidence: MG-615 cites S1116, which is not in the source register
  new| ERROR evidence: MG-619 cites S1101, which is not in the source register
  new| ERROR evidence: MG-619 cites S1108, which is not in the source register
  new| ERROR evidence: MG-620 cites S1120, which is not in the source register
  new| ERROR evidence: MG-621 cites S1120, which is not in the source register
  new| ERROR evidence: MG-622 cites S1108, which is not in the source register
  new| ERROR evidence: MG-623 cites S1114, which is not in the source register
  new| ERROR evidence: MG-623 cites S1115, which is not in the source register
  new| ERROR evidence: MG-623 cites S1120, which is not in the source register
  new| ERROR evidence: MG-623 cites S1121, which is not in the source register
  new| ERROR evidence: MG-625 cites S1101, which is not in the source register
  new| ERROR evidence: MG-625 cites S1106, which is not in the source register
  new| ERROR evidence: MG-625 cites S1109, which is not in the source register
  new| ERROR evidence: MG-625 cites S1110, which is not in the source register
  new| ERROR evidence: MG-625 cites S1126, which is not in the source register
  new| ERROR evidence: MG-626 cites S1107, which is not in the source register
  new| ERROR evidence: MG-627 cites S1107, which is not in the source register
  new| ERROR evidence: MG-628 cites S1104, which is not in the source register
  new| ERROR evidence: MG-628 cites S1105, which is not in the source register
  new| ERROR evidence: MG-629 cites S1111, which is not in the source register
  new| ERROR evidence: MG-629 cites S1112, which is not in the source register
  new| ERROR evidence: MG-629 cites S1113, which is not in the source register
  new| ERROR evidence: MG-630 cites S1112, which is not in the source register
  new| ERROR evidence: MG-630 cites S1116, which is not in the source register
  new| ERROR evidence: MG-631 cites S1117, which is not in the source register
  new| ERROR evidence: MG-631 cites S1118, which is not in the source register
  new| ERROR evidence: MG-631 cites S1119, which is not in the source register
  new| ERROR evidence: MG-632 cites S1114, which is not in the source register
  new| ERROR evidence: MG-632 cites S1122, which is not in the source register
  new| ERROR evidence: MG-633 cites S1103, which is not in the source register
  new| ERROR evidence: MG-633 cites S1127, which is not in the source register
  new| ERROR evidence: MG-635 cites S1120, which is not in the source register
  new| ERROR evidence: MG-635 cites S1121, which is not in the source register
  new| ERROR evidence: MG-637 cites S1101, which is not in the source register
  new| ERROR evidence: MG-639 cites S1123, which is not in the source register
  new| ERROR evidence: MG-639 cites S1124, which is not in the source register
  new| ERROR evidence: MG-639 cites S1125, which is not in the source register
  new| ERROR evidence: MG-639 cites neither a docs/lab path nor a registered source
  new| ERROR evidence: MG-640 cites S1128, which is not in the source register
  new| ERROR evidence: MG-642 cites S1126, which is not in the source register
  new| ERROR range: 0 sources in S1100..S1149, at least 20 required
  new| FAIL: 46 defect(s)
## round5-research / uncited_new_source
old {'exit': 1, 'defects': 2, 'defects_digest': '91a4dbcf1b226781'}
new {'exit': 1, 'defects': 2, 'defects_digest': '91a4dbcf1b226781'}
  old| ERROR range: S1149 is registered but cited by no traceability row
  old| FAIL: 1 defect(s)
  new| ERROR range: S1149 is registered but cited by no traceability row
  new| FAIL: 1 defect(s)
## round5-research / unregistered_source
old {'exit': 1, 'defects': 6, 'defects_digest': 'a1a75578e8965322'}
new {'exit': 1, 'defects': 6, 'defects_digest': 'a1a75578e8965322'}
  old| ERROR evidence: MG-631 cites S1148, which is not in the source register
  old| ERROR evidence: MG-631 cites neither a docs/lab path nor a registered source
  old| ERROR range: S1117 is registered but cited by no traceability row
  old| ERROR range: S1118 is registered but cited by no traceability row
  old| ERROR range: S1119 is registered but cited by no traceability row
  old| FAIL: 5 defect(s)
  new| ERROR evidence: MG-631 cites S1148, which is not in the source register
  new| ERROR evidence: MG-631 cites neither a docs/lab path nor a registered source
  new| ERROR range: S1117 is registered but cited by no traceability row
  new| ERROR range: S1118 is registered but cited by no traceability row
  new| ERROR range: S1119 is registered but cited by no traceability row
  new| FAIL: 5 defect(s)
## round3-guides / current-tree MG-572 (ctest)
old {'exit': 0, 'defects': 0, 'defects_digest': 'e3b0c44298fc1c14'}
new {'exit': 0, 'defects': 0, 'defects_digest': 'e3b0c44298fc1c14'}
  old| round3 guide MG-572: OK (10 migrations, 11 menu paths, 0 keys, 26 cited tests (ctest), 0 workflows, 0 screenshots, 0 pending, 5 links)
  new| round3 guide MG-572: OK (10 migrations, 11 menu paths, 0 keys, 26 cited tests (ctest), 0 workflows, 0 screenshots, 0 pending, 5 links)
## round3-guides / current-tree MG-572 (static)
old {'exit': 1, 'defects': 17, 'defects_digest': '798e6131f6968526'}
new {'exit': 1, 'defects': 17, 'defects_digest': '798e6131f6968526'}
  old| TEST docs/guides/workspace-format.md:10 cited test is not registered in CTest (static): docs.round3_guide_mg572
  old| TEST docs/guides/workspace-format.md:92 cited test is not registered in CTest (static): test_workspace_disk_faults
  old| TEST docs/guides/workspace-format.md:99 cited test is not registered in CTest (static): core.workspace_recovery_standalone
  old| TEST docs/guides/workspace-format.md:100 cited test is not registered in CTest (static): test_studio_recovery
  old| TEST docs/guides/workspace-format.md:101 cited test is not registered in CTest (static): test_workspace_powerloss
  old| TEST docs/guides/workspace-format.md:111 cited test is not registered in CTest (static): test_workspace_backup
  old| TEST docs/guides/workspace-format.md:117 cited test is not registered in CTest (static): core.workspace_backup_schedule_standalone
  old| TEST docs/guides/workspace-format.md:117 cited test is not registered in CTest (static): test_studio_backup
  old| TEST docs/guides/workspace-format.md:124 cited test is not registered in CTest (static): test_workspace_archive
  old| TEST docs/guides/workspace-format.md:130 cited test is not registered in CTest (static): core.workspace_archive_import_standalone
  old| TEST docs/guides/workspace-format.md:131 cited test is not registered in CTest (static): test_workspace_archive_import
  old| TEST docs/guides/workspace-format.md:138 cited test is not registered in CTest (static): core.workspace_migration_safety_standalone
  old| TEST docs/guides/workspace-format.md:139 cited test is not registered in CTest (static): test_workspace_migration
  old| TEST docs/guides/workspace-format.md:161 cited test is not registered in CTest (static): test_workspace_restore
  old| TEST docs/guides/workspace-format.md:161 cited test is not registered in CTest (static): test_studio_restore
  old| TEST docs/guides/workspace-format.md:161 cited test is not registered in CTest (static): test_workspace_archive_import
  old| TEST docs/guides/workspace-format.md:215 cited test is not registered in CTest (static): test_ws_cli
  old| round3 guide MG-572: 17 defects (10 migrations, 11 menu paths, 0 keys, 25 cited tests (static), 0 workflows, 0 screenshots, 0 pending, 5 links)
  new| TEST docs/guides/workspace-format.md:10 cited test is not registered in CTest (static): docs.round3_guide_mg572
  new| TEST docs/guides/workspace-format.md:92 cited test is not registered in CTest (static): test_workspace_disk_faults
  new| TEST docs/guides/workspace-format.md:99 cited test is not registered in CTest (static): core.workspace_recovery_standalone
  new| TEST docs/guides/workspace-format.md:100 cited test is not registered in CTest (static): test_studio_recovery
  new| TEST docs/guides/workspace-format.md:101 cited test is not registered in CTest (static): test_workspace_powerloss
  new| TEST docs/guides/workspace-format.md:111 cited test is not registered in CTest (static): test_workspace_backup
  new| TEST docs/guides/workspace-format.md:117 cited test is not registered in CTest (static): core.workspace_backup_schedule_standalone
  new| TEST docs/guides/workspace-format.md:117 cited test is not registered in CTest (static): test_studio_backup
  new| TEST docs/guides/workspace-format.md:124 cited test is not registered in CTest (static): test_workspace_archive
  new| TEST docs/guides/workspace-format.md:130 cited test is not registered in CTest (static): core.workspace_archive_import_standalone
  new| TEST docs/guides/workspace-format.md:131 cited test is not registered in CTest (static): test_workspace_archive_import
  new| TEST docs/guides/workspace-format.md:138 cited test is not registered in CTest (static): core.workspace_migration_safety_standalone
  new| TEST docs/guides/workspace-format.md:139 cited test is not registered in CTest (static): test_workspace_migration
  new| TEST docs/guides/workspace-format.md:161 cited test is not registered in CTest (static): test_workspace_restore
  new| TEST docs/guides/workspace-format.md:161 cited test is not registered in CTest (static): test_studio_restore
  new| TEST docs/guides/workspace-format.md:161 cited test is not registered in CTest (static): test_workspace_archive_import
  new| TEST docs/guides/workspace-format.md:215 cited test is not registered in CTest (static): test_ws_cli
  new| round3 guide MG-572: 17 defects (10 migrations, 11 menu paths, 0 keys, 25 cited tests (static), 0 workflows, 0 screenshots, 0 pending, 5 links)
## round3-guides / current-tree MG-573 (ctest)
old {'exit': 0, 'defects': 0, 'defects_digest': 'e3b0c44298fc1c14'}
new {'exit': 0, 'defects': 0, 'defects_digest': 'e3b0c44298fc1c14'}
  old| round3 guide MG-573: OK (0 migrations, 19 menu paths, 32 keys, 43 cited tests (ctest), 0 workflows, 5 screenshots, 3 pending, 15 links)
  new| round3 guide MG-573: OK (0 migrations, 19 menu paths, 32 keys, 43 cited tests (ctest), 0 workflows, 5 screenshots, 3 pending, 15 links)
## round3-guides / current-tree MG-573 (static)
old {'exit': 1, 'defects': 37, 'defects_digest': '8757af2ff071d821'}
new {'exit': 1, 'defects': 37, 'defects_digest': '8757af2ff071d821'}
  old| TEST docs/guides/quickstart.md:9 cited test is not registered in CTest (static): docs.round3_guide_mg573
  old| TEST docs/guides/quickstart.md:10 cited test is not registered in CTest (static): test_keyboard_action_map
  old| TEST docs/guides/quickstart.md:37 cited test is not registered in CTest (static): test_start_screen
  old| TEST docs/guides/quickstart.md:37 cited test is not registered in CTest (static): core.shell_start_screen
  old| TEST docs/guides/quickstart.md:37 cited test is not registered in CTest (static): test_guided_tour
  old| TEST docs/guides/quickstart.md:45 cited test is not registered in CTest (static): test_start_screen
  old| TEST docs/guides/quickstart.md:45 cited test is not registered in CTest (static): test_ai_connection_e2e
  old| TEST docs/guides/quickstart.md:45 cited test is not registered in CTest (static): core.online_offer
  old| TEST docs/guides/quickstart.md:54 cited test is not registered in CTest (static): core.online_offer
  old| TEST docs/guides/quickstart.md:54 cited test is not registered in CTest (static): release.offline_pre_acceptance
  old| TEST docs/guides/quickstart.md:54 cited test is not registered in CTest (static): test_ai_connection_wiring
  old| TEST docs/guides/quickstart.md:72 cited test is not registered in CTest (static): test_connect_claude_dialog
  old| TEST docs/guides/quickstart.md:72 cited test is not registered in CTest (static): test_connection_status_indicator
  old| TEST docs/guides/quickstart.md:73 cited test is not registered in CTest (static): test_settings_window
  old| TEST docs/guides/quickstart.md:86 cited test is not registered in CTest (static): test_ai_song_flow
  old| TEST docs/guides/quickstart.md:86 cited test is not registered in CTest (static): core.ai_song_flow
  old| TEST docs/guides/quickstart.md:98 cited test is not registered in CTest (static): test_plan_card_panel
  old| TEST docs/guides/quickstart.md:98 cited test is not registered in CTest (static): test_plan_editor_panel
  old| TEST docs/guides/quickstart.md:98 cited test is not registered in CTest (static): core.llm_song_plan
  old| TEST docs/guides/quickstart.md:120 cited test is not registered in CTest (static): test_ai_song_flow
  old| TEST docs/guides/quickstart.md:120 cited test is not registered in CTest (static): test_ai_activity_view
  old| TEST docs/guides/quickstart.md:120 cited test is not registered in CTest (static): core.ai_activity
  old| TEST docs/guides/quickstart.md:120 cited test is not registered in CTest (static): test_composer_role_tools
  old| TEST docs/guides/quickstart.md:133 cited test is not registered in CTest (static): test_approval_inbox_panel
  old| TEST docs/guides/quickstart.md:133 cited test is not registered in CTest (static): core.approval_inbox
  old| TEST docs/guides/quickstart.md:133 cited test is not registered in CTest (static): test_ai_song_flow
  old| TEST docs/guides/quickstart.md:153 cited test is not registered in CTest (static): test_layered_roll_create
  old| TEST docs/guides/quickstart.md:153 cited test is not registered in CTest (static): test_layered_roll_move
  old| TEST docs/guides/quickstart.md:153 cited test is not registered in CTest (static): test_context_ai_actions
  old| TEST docs/guides/quickstart.md:154 cited test is not registered in CTest (static): core.contextual_actions
  old| TEST docs/guides/quickstart.md:165 cited test is not registered in CTest (static): test_review_hub
  old| TEST docs/guides/quickstart.md:165 cited test is not registered in CTest (static): test_compare_metrics_panel
  old| TEST docs/guides/quickstart.md:165 cited test is not registered in CTest (static): test_timeline_compare_panel
  old| TEST docs/guides/quickstart.md:180 cited test is not registered in CTest (static): test_export_assistant
  old| TEST docs/guides/quickstart.md:196 cited test is not registered in CTest (static): test_offline_fallback_panel
  old| TEST docs/guides/quickstart.md:196 cited test is not registered in CTest (static): core.offline_fallback
  old| TEST docs/guides/quickstart.md:196 cited test is not registered in CTest (static): test_start_screen
  old| round3 guide MG-573: 37 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (static), 0 workflows, 5 screenshots, 3 pending, 15 links)
  new| TEST docs/guides/quickstart.md:9 cited test is not registered in CTest (static): docs.round3_guide_mg573
  new| TEST docs/guides/quickstart.md:10 cited test is not registered in CTest (static): test_keyboard_action_map
  new| TEST docs/guides/quickstart.md:37 cited test is not registered in CTest (static): test_start_screen
  new| TEST docs/guides/quickstart.md:37 cited test is not registered in CTest (static): core.shell_start_screen
  new| TEST docs/guides/quickstart.md:37 cited test is not registered in CTest (static): test_guided_tour
  new| TEST docs/guides/quickstart.md:45 cited test is not registered in CTest (static): test_start_screen
  new| TEST docs/guides/quickstart.md:45 cited test is not registered in CTest (static): test_ai_connection_e2e
  new| TEST docs/guides/quickstart.md:45 cited test is not registered in CTest (static): core.online_offer
  new| TEST docs/guides/quickstart.md:54 cited test is not registered in CTest (static): core.online_offer
  new| TEST docs/guides/quickstart.md:54 cited test is not registered in CTest (static): release.offline_pre_acceptance
  new| TEST docs/guides/quickstart.md:54 cited test is not registered in CTest (static): test_ai_connection_wiring
  new| TEST docs/guides/quickstart.md:72 cited test is not registered in CTest (static): test_connect_claude_dialog
  new| TEST docs/guides/quickstart.md:72 cited test is not registered in CTest (static): test_connection_status_indicator
  new| TEST docs/guides/quickstart.md:73 cited test is not registered in CTest (static): test_settings_window
  new| TEST docs/guides/quickstart.md:86 cited test is not registered in CTest (static): test_ai_song_flow
  new| TEST docs/guides/quickstart.md:86 cited test is not registered in CTest (static): core.ai_song_flow
  new| TEST docs/guides/quickstart.md:98 cited test is not registered in CTest (static): test_plan_card_panel
  new| TEST docs/guides/quickstart.md:98 cited test is not registered in CTest (static): test_plan_editor_panel
  new| TEST docs/guides/quickstart.md:98 cited test is not registered in CTest (static): core.llm_song_plan
  new| TEST docs/guides/quickstart.md:120 cited test is not registered in CTest (static): test_ai_song_flow
  new| TEST docs/guides/quickstart.md:120 cited test is not registered in CTest (static): test_ai_activity_view
  new| TEST docs/guides/quickstart.md:120 cited test is not registered in CTest (static): core.ai_activity
  new| TEST docs/guides/quickstart.md:120 cited test is not registered in CTest (static): test_composer_role_tools
  new| TEST docs/guides/quickstart.md:133 cited test is not registered in CTest (static): test_approval_inbox_panel
  new| TEST docs/guides/quickstart.md:133 cited test is not registered in CTest (static): core.approval_inbox
  new| TEST docs/guides/quickstart.md:133 cited test is not registered in CTest (static): test_ai_song_flow
  new| TEST docs/guides/quickstart.md:153 cited test is not registered in CTest (static): test_layered_roll_create
  new| TEST docs/guides/quickstart.md:153 cited test is not registered in CTest (static): test_layered_roll_move
  new| TEST docs/guides/quickstart.md:153 cited test is not registered in CTest (static): test_context_ai_actions
  new| TEST docs/guides/quickstart.md:154 cited test is not registered in CTest (static): core.contextual_actions
  new| TEST docs/guides/quickstart.md:165 cited test is not registered in CTest (static): test_review_hub
  new| TEST docs/guides/quickstart.md:165 cited test is not registered in CTest (static): test_compare_metrics_panel
  new| TEST docs/guides/quickstart.md:165 cited test is not registered in CTest (static): test_timeline_compare_panel
  new| TEST docs/guides/quickstart.md:180 cited test is not registered in CTest (static): test_export_assistant
  new| TEST docs/guides/quickstart.md:196 cited test is not registered in CTest (static): test_offline_fallback_panel
  new| TEST docs/guides/quickstart.md:196 cited test is not registered in CTest (static): core.offline_fallback
  new| TEST docs/guides/quickstart.md:196 cited test is not registered in CTest (static): test_start_screen
  new| round3 guide MG-573: 37 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (static), 0 workflows, 5 screenshots, 3 pending, 15 links)
## round3-guides / current-tree MG-574 (ctest)
old {'exit': 0, 'defects': 0, 'defects_digest': 'e3b0c44298fc1c14'}
new {'exit': 0, 'defects': 0, 'defects_digest': 'e3b0c44298fc1c14'}
  old| round3 guide MG-574: OK (0 migrations, 42 menu paths, 90 keys, 86 cited tests (ctest), 26 workflows, 0 screenshots, 0 pending, 4 links)
  new| round3 guide MG-574: OK (0 migrations, 42 menu paths, 90 keys, 86 cited tests (ctest), 26 workflows, 0 screenshots, 0 pending, 4 links)
## round3-guides / current-tree MG-574 (static)
old {'exit': 1, 'defects': 108, 'defects_digest': 'c886aa1fbfdf5abd'}
new {'exit': 1, 'defects': 108, 'defects_digest': 'c886aa1fbfdf5abd'}
  old| TEST docs/guides/professional.md:7 cited test is not registered in CTest (static): docs.round3_guide_mg574
  old| TEST docs/guides/professional.md:32 cited test is not registered in CTest (static): test_professional_mode
  old| TEST docs/guides/professional.md:32 cited test is not registered in CTest (static): test_workspace_switcher
  old| TEST docs/guides/professional.md:32 cited test is not registered in CTest (static): test_studio_pages
  old| TEST docs/guides/professional.md:32 cited test is not registered in CTest (static): test_panels_tab
  old| TEST docs/guides/professional.md:32 cited test is not registered in CTest (static): core.shell_switcher
  old| TEST docs/guides/professional.md:43 cited test is not registered in CTest (static): test_responsive_layout
  old| TEST docs/guides/professional.md:43 cited test is not registered in CTest (static): test_focus_traversal
  old| TEST docs/guides/professional.md:43 cited test is not registered in CTest (static): test_aux_windows
  old| TEST docs/guides/professional.md:53 cited test is not registered in CTest (static): test_global_transport
  old| TEST docs/guides/professional.md:53 cited test is not registered in CTest (static): core.shell_transport
  old| TEST docs/guides/professional.md:72 cited test is not registered in CTest (static): core.pianoroll_layers
  old| TEST docs/guides/professional.md:72 cited test is not registered in CTest (static): core.pianoroll_ghosts
  old| TEST docs/guides/professional.md:72 cited test is not registered in CTest (static): test_layered_roll_focus
  old| TEST docs/guides/professional.md:72 cited test is not registered in CTest (static): test_layered_roll_multiedit
  old| TEST docs/guides/professional.md:73 cited test is not registered in CTest (static): core.pianoroll_palette
  old| TEST docs/guides/professional.md:83 cited test is not registered in CTest (static): test_layered_roll_selection
  old| TEST docs/guides/professional.md:83 cited test is not registered in CTest (static): test_layered_roll_overlap
  old| TEST docs/guides/professional.md:95 cited test is not registered in CTest (static): test_layered_roll_create
  old| TEST docs/guides/professional.md:95 cited test is not registered in CTest (static): test_layered_roll_move
  old| TEST docs/guides/professional.md:95 cited test is not registered in CTest (static): core.pianoroll_create
  old| TEST docs/guides/professional.md:95 cited test is not registered in CTest (static): core.pianoroll_move
  old| TEST docs/guides/professional.md:102 cited test is not registered in CTest (static): test_layered_roll_clipboard
  old| TEST docs/guides/professional.md:102 cited test is not registered in CTest (static): core.pianoroll_clipboard
  old| TEST docs/guides/professional.md:116 cited test is not registered in CTest (static): test_layered_roll_snap
  old| TEST docs/guides/professional.md:116 cited test is not registered in CTest (static): test_layered_roll_navigation
  old| TEST docs/guides/professional.md:116 cited test is not registered in CTest (static): test_layered_roll_guides
  old| TEST docs/guides/professional.md:117 cited test is not registered in CTest (static): test_layered_roll_drums
  old| TEST docs/guides/professional.md:125 cited test is not registered in CTest (static): test_layered_roll_keyboard
  old| TEST docs/guides/professional.md:125 cited test is not registered in CTest (static): test_key_audition
  old| TEST docs/guides/professional.md:135 cited test is not registered in CTest (static): test_velocity_lane
  old| TEST docs/guides/professional.md:135 cited test is not registered in CTest (static): test_expression_lane
  old| TEST docs/guides/professional.md:143 cited test is not registered in CTest (static): test_layered_roll_proposal
  old| TEST docs/guides/professional.md:143 cited test is not registered in CTest (static): core.pianoroll_proposal
  old| TEST docs/guides/professional.md:157 cited test is not registered in CTest (static): test_timeline_view
  old| TEST docs/guides/professional.md:157 cited test is not registered in CTest (static): test_accessible_arrangement
  old| TEST docs/guides/professional.md:157 cited test is not registered in CTest (static): core.timeline_navigation
  old| TEST docs/guides/professional.md:165 cited test is not registered in CTest (static): test_section_edit_panel
  old| TEST docs/guides/professional.md:165 cited test is not registered in CTest (static): core.section_edit
  old| TEST docs/guides/professional.md:172 cited test is not registered in CTest (static): test_track_manager_panel
  old| TEST docs/guides/professional.md:172 cited test is not registered in CTest (static): core.track_ops
  old| TEST docs/guides/professional.md:180 cited test is not registered in CTest (static): test_harmony_lane_panel
  old| TEST docs/guides/professional.md:180 cited test is not registered in CTest (static): test_motif_lane_panel
  old| TEST docs/guides/professional.md:180 cited test is not registered in CTest (static): test_energy_curve_panel
  old| TEST docs/guides/professional.md:191 cited test is not registered in CTest (static): test_document_workspace
  old| TEST docs/guides/professional.md:191 cited test is not registered in CTest (static): core.workspace_persistent_undo_standalone
  old| TEST docs/guides/professional.md:198 cited test is not registered in CTest (static): test_studio_branch_switch
  old| TEST docs/guides/professional.md:198 cited test is not registered in CTest (static): core.workspace_branch_switch_standalone
  old| TEST docs/guides/professional.md:207 cited test is not registered in CTest (static): test_studio_merge
  old| TEST docs/guides/professional.md:207 cited test is not registered in CTest (static): core.workspace_selective_merge_standalone
  old| TEST docs/guides/professional.md:208 cited test is not registered in CTest (static): core.workspace_merge_conflicts_standalone
  old| TEST docs/guides/professional.md:215 cited test is not registered in CTest (static): test_studio_restore
  old| TEST docs/guides/professional.md:215 cited test is not registered in CTest (static): core.workspace_revision_restore_standalone
  old| TEST docs/guides/professional.md:222 cited test is not registered in CTest (static): test_studio_history_search
  old| TEST docs/guides/professional.md:222 cited test is not registered in CTest (static): core.workspace_history_search_standalone
  old| TEST docs/guides/professional.md:230 cited test is not registered in CTest (static): test_studio_promotion
  old| TEST docs/guides/professional.md:230 cited test is not registered in CTest (static): core.workspace_candidate_promotion_standalone
  old| TEST docs/guides/professional.md:237 cited test is not registered in CTest (static): test_studio_storage
  old| TEST docs/guides/professional.md:237 cited test is not registered in CTest (static): core.workspace_storage_budget_standalone
  old| TEST docs/guides/professional.md:248 cited test is not registered in CTest (static): test_studio_promotion
  old| TEST docs/guides/professional.md:248 cited test is not registered in CTest (static): test_studio_branch_switch
  old| TEST docs/guides/professional.md:248 cited test is not registered in CTest (static): test_composer_workbench
  old| TEST docs/guides/professional.md:257 cited test is not registered in CTest (static): test_region_lock_panel
  old| TEST docs/guides/professional.md:258 cited test is not registered in CTest (static): test_arrangement_template_panel
  old| TEST docs/guides/professional.md:259 cited test is not registered in CTest (static): test_agent_overlay_panel
  old| TEST docs/guides/professional.md:260 cited test is not registered in CTest (static): test_timeline_compare_panel
  old| TEST docs/guides/professional.md:261 cited test is not registered in CTest (static): test_candidate_browser_panel
  old| TEST docs/guides/professional.md:261 cited test is not registered in CTest (static): test_candidate_diff_panel
  old| TEST docs/guides/professional.md:261 cited test is not registered in CTest (static): test_side_by_side_panel
  old| TEST docs/guides/professional.md:262 cited test is not registered in CTest (static): test_ab_audition
  old| TEST docs/guides/professional.md:262 cited test is not registered in CTest (static): test_loop_region_audition
  old| TEST docs/guides/professional.md:263 cited test is not registered in CTest (static): test_compare_metrics_panel
  old| TEST docs/guides/professional.md:263 cited test is not registered in CTest (static): test_candidate_annotation_panel
  old| TEST docs/guides/professional.md:263 cited test is not registered in CTest (static): test_preference_feedback_panel
  old| TEST docs/guides/professional.md:263 cited test is not registered in CTest (static): test_variant_ranking_panel
  old| TEST docs/guides/professional.md:264 cited test is not registered in CTest (static): test_revision_request_panel
  old| TEST docs/guides/professional.md:267 cited test is not registered in CTest (static): core.workspace_named_versions_standalone
  old| TEST docs/guides/professional.md:267 cited test is not registered in CTest (static): core.workspace_branch_creation_standalone
  old| TEST docs/guides/professional.md:268 cited test is not registered in CTest (static): core.workspace_version_diff_standalone
  old| TEST docs/guides/professional.md:280 cited test is not registered in CTest (static): test_shortcut_help
  old| TEST docs/guides/professional.md:280 cited test is not registered in CTest (static): test_keyboard_action_map
  old| TEST docs/guides/professional.md:280 cited test is not registered in CTest (static): test_shell_parity
  old| TEST docs/guides/professional.md:288 cited test is not registered in CTest (static): test_command_palette
  old| TEST docs/guides/professional.md:288 cited test is not registered in CTest (static): core.shell_palette
  old| TRACE docs/guides/professional.md:15 workflow cites no registered test: Professional level and workspaces
  old| TRACE docs/guides/professional.md:34 workflow cites no registered test: Panel areas and extra windows
  old| TRACE docs/guides/professional.md:63 workflow cites no registered test: Choose the active track and the context
  old| TRACE docs/guides/professional.md:75 workflow cites no registered test: Select notes
  old| TRACE docs/guides/professional.md:85 workflow cites no registered test: Create, move and resize
  old| TRACE docs/guides/professional.md:97 workflow cites no registered test: Copy, paste and duplicate
  old| TRACE docs/guides/professional.md:104 workflow cites no registered test: Grid, snap, zoom and guides
  old| TRACE docs/guides/professional.md:119 workflow cites no registered test: Piano keyboard strip
  old| TRACE docs/guides/professional.md:127 workflow cites no registered test: Velocity and expression lanes
  old| TRACE docs/guides/professional.md:137 workflow cites no registered test: Proposals over the roll
  old| TRACE docs/guides/professional.md:147 workflow cites no registered test: Navigate the timeline
  old| TRACE docs/guides/professional.md:159 workflow cites no registered test: Edit sections
  old| TRACE docs/guides/professional.md:167 workflow cites no registered test: Manage tracks
  old| TRACE docs/guides/professional.md:174 workflow cites no registered test: Harmony, motif and energy lanes
  old| TRACE docs/guides/professional.md:193 workflow cites no registered test: Switch branches
  old| TRACE docs/guides/professional.md:200 workflow cites no registered test: Merge part of another branch
  old| TRACE docs/guides/professional.md:210 workflow cites no registered test: Restore an older version
  old| TRACE docs/guides/professional.md:217 workflow cites no registered test: Search the history
  old| TRACE docs/guides/professional.md:224 workflow cites no registered test: Promote a candidate
  old| TRACE docs/guides/professional.md:232 workflow cites no registered test: Keep history storage in bounds
  old| TRACE docs/guides/professional.md:241 workflow cites no registered test: Work with alternatives in the studio
  old| TRACE docs/guides/professional.md:250 workflow cites no registered test: Panels added to the pages in Round 4
  old| TRACE docs/guides/professional.md:272 workflow cites no registered test: Find and change keys
  old| TRACE docs/guides/professional.md:282 workflow cites no registered test: Run any command by name
  old| round3 guide MG-574: 108 defects (0 migrations, 42 menu paths, 90 keys, 86 cited tests (static), 26 workflows, 0 screenshots, 0 pending, 4 links)
  new| TEST docs/guides/professional.md:7 cited test is not registered in CTest (static): docs.round3_guide_mg574
  new| TEST docs/guides/professional.md:32 cited test is not registered in CTest (static): test_professional_mode
  new| TEST docs/guides/professional.md:32 cited test is not registered in CTest (static): test_workspace_switcher
  new| TEST docs/guides/professional.md:32 cited test is not registered in CTest (static): test_studio_pages
  new| TEST docs/guides/professional.md:32 cited test is not registered in CTest (static): test_panels_tab
  new| TEST docs/guides/professional.md:32 cited test is not registered in CTest (static): core.shell_switcher
  new| TEST docs/guides/professional.md:43 cited test is not registered in CTest (static): test_responsive_layout
  new| TEST docs/guides/professional.md:43 cited test is not registered in CTest (static): test_focus_traversal
  new| TEST docs/guides/professional.md:43 cited test is not registered in CTest (static): test_aux_windows
  new| TEST docs/guides/professional.md:53 cited test is not registered in CTest (static): test_global_transport
  new| TEST docs/guides/professional.md:53 cited test is not registered in CTest (static): core.shell_transport
  new| TEST docs/guides/professional.md:72 cited test is not registered in CTest (static): core.pianoroll_layers
  new| TEST docs/guides/professional.md:72 cited test is not registered in CTest (static): core.pianoroll_ghosts
  new| TEST docs/guides/professional.md:72 cited test is not registered in CTest (static): test_layered_roll_focus
  new| TEST docs/guides/professional.md:72 cited test is not registered in CTest (static): test_layered_roll_multiedit
  new| TEST docs/guides/professional.md:73 cited test is not registered in CTest (static): core.pianoroll_palette
  new| TEST docs/guides/professional.md:83 cited test is not registered in CTest (static): test_layered_roll_selection
  new| TEST docs/guides/professional.md:83 cited test is not registered in CTest (static): test_layered_roll_overlap
  new| TEST docs/guides/professional.md:95 cited test is not registered in CTest (static): test_layered_roll_create
  new| TEST docs/guides/professional.md:95 cited test is not registered in CTest (static): test_layered_roll_move
  new| TEST docs/guides/professional.md:95 cited test is not registered in CTest (static): core.pianoroll_create
  new| TEST docs/guides/professional.md:95 cited test is not registered in CTest (static): core.pianoroll_move
  new| TEST docs/guides/professional.md:102 cited test is not registered in CTest (static): test_layered_roll_clipboard
  new| TEST docs/guides/professional.md:102 cited test is not registered in CTest (static): core.pianoroll_clipboard
  new| TEST docs/guides/professional.md:116 cited test is not registered in CTest (static): test_layered_roll_snap
  new| TEST docs/guides/professional.md:116 cited test is not registered in CTest (static): test_layered_roll_navigation
  new| TEST docs/guides/professional.md:116 cited test is not registered in CTest (static): test_layered_roll_guides
  new| TEST docs/guides/professional.md:117 cited test is not registered in CTest (static): test_layered_roll_drums
  new| TEST docs/guides/professional.md:125 cited test is not registered in CTest (static): test_layered_roll_keyboard
  new| TEST docs/guides/professional.md:125 cited test is not registered in CTest (static): test_key_audition
  new| TEST docs/guides/professional.md:135 cited test is not registered in CTest (static): test_velocity_lane
  new| TEST docs/guides/professional.md:135 cited test is not registered in CTest (static): test_expression_lane
  new| TEST docs/guides/professional.md:143 cited test is not registered in CTest (static): test_layered_roll_proposal
  new| TEST docs/guides/professional.md:143 cited test is not registered in CTest (static): core.pianoroll_proposal
  new| TEST docs/guides/professional.md:157 cited test is not registered in CTest (static): test_timeline_view
  new| TEST docs/guides/professional.md:157 cited test is not registered in CTest (static): test_accessible_arrangement
  new| TEST docs/guides/professional.md:157 cited test is not registered in CTest (static): core.timeline_navigation
  new| TEST docs/guides/professional.md:165 cited test is not registered in CTest (static): test_section_edit_panel
  new| TEST docs/guides/professional.md:165 cited test is not registered in CTest (static): core.section_edit
  new| TEST docs/guides/professional.md:172 cited test is not registered in CTest (static): test_track_manager_panel
  new| TEST docs/guides/professional.md:172 cited test is not registered in CTest (static): core.track_ops
  new| TEST docs/guides/professional.md:180 cited test is not registered in CTest (static): test_harmony_lane_panel
  new| TEST docs/guides/professional.md:180 cited test is not registered in CTest (static): test_motif_lane_panel
  new| TEST docs/guides/professional.md:180 cited test is not registered in CTest (static): test_energy_curve_panel
  new| TEST docs/guides/professional.md:191 cited test is not registered in CTest (static): test_document_workspace
  new| TEST docs/guides/professional.md:191 cited test is not registered in CTest (static): core.workspace_persistent_undo_standalone
  new| TEST docs/guides/professional.md:198 cited test is not registered in CTest (static): test_studio_branch_switch
  new| TEST docs/guides/professional.md:198 cited test is not registered in CTest (static): core.workspace_branch_switch_standalone
  new| TEST docs/guides/professional.md:207 cited test is not registered in CTest (static): test_studio_merge
  new| TEST docs/guides/professional.md:207 cited test is not registered in CTest (static): core.workspace_selective_merge_standalone
  new| TEST docs/guides/professional.md:208 cited test is not registered in CTest (static): core.workspace_merge_conflicts_standalone
  new| TEST docs/guides/professional.md:215 cited test is not registered in CTest (static): test_studio_restore
  new| TEST docs/guides/professional.md:215 cited test is not registered in CTest (static): core.workspace_revision_restore_standalone
  new| TEST docs/guides/professional.md:222 cited test is not registered in CTest (static): test_studio_history_search
  new| TEST docs/guides/professional.md:222 cited test is not registered in CTest (static): core.workspace_history_search_standalone
  new| TEST docs/guides/professional.md:230 cited test is not registered in CTest (static): test_studio_promotion
  new| TEST docs/guides/professional.md:230 cited test is not registered in CTest (static): core.workspace_candidate_promotion_standalone
  new| TEST docs/guides/professional.md:237 cited test is not registered in CTest (static): test_studio_storage
  new| TEST docs/guides/professional.md:237 cited test is not registered in CTest (static): core.workspace_storage_budget_standalone
  new| TEST docs/guides/professional.md:248 cited test is not registered in CTest (static): test_studio_promotion
  new| TEST docs/guides/professional.md:248 cited test is not registered in CTest (static): test_studio_branch_switch
  new| TEST docs/guides/professional.md:248 cited test is not registered in CTest (static): test_composer_workbench
  new| TEST docs/guides/professional.md:257 cited test is not registered in CTest (static): test_region_lock_panel
  new| TEST docs/guides/professional.md:258 cited test is not registered in CTest (static): test_arrangement_template_panel
  new| TEST docs/guides/professional.md:259 cited test is not registered in CTest (static): test_agent_overlay_panel
  new| TEST docs/guides/professional.md:260 cited test is not registered in CTest (static): test_timeline_compare_panel
  new| TEST docs/guides/professional.md:261 cited test is not registered in CTest (static): test_candidate_browser_panel
  new| TEST docs/guides/professional.md:261 cited test is not registered in CTest (static): test_candidate_diff_panel
  new| TEST docs/guides/professional.md:261 cited test is not registered in CTest (static): test_side_by_side_panel
  new| TEST docs/guides/professional.md:262 cited test is not registered in CTest (static): test_ab_audition
  new| TEST docs/guides/professional.md:262 cited test is not registered in CTest (static): test_loop_region_audition
  new| TEST docs/guides/professional.md:263 cited test is not registered in CTest (static): test_compare_metrics_panel
  new| TEST docs/guides/professional.md:263 cited test is not registered in CTest (static): test_candidate_annotation_panel
  new| TEST docs/guides/professional.md:263 cited test is not registered in CTest (static): test_preference_feedback_panel
  new| TEST docs/guides/professional.md:263 cited test is not registered in CTest (static): test_variant_ranking_panel
  new| TEST docs/guides/professional.md:264 cited test is not registered in CTest (static): test_revision_request_panel
  new| TEST docs/guides/professional.md:267 cited test is not registered in CTest (static): core.workspace_named_versions_standalone
  new| TEST docs/guides/professional.md:267 cited test is not registered in CTest (static): core.workspace_branch_creation_standalone
  new| TEST docs/guides/professional.md:268 cited test is not registered in CTest (static): core.workspace_version_diff_standalone
  new| TEST docs/guides/professional.md:280 cited test is not registered in CTest (static): test_shortcut_help
  new| TEST docs/guides/professional.md:280 cited test is not registered in CTest (static): test_keyboard_action_map
  new| TEST docs/guides/professional.md:280 cited test is not registered in CTest (static): test_shell_parity
  new| TEST docs/guides/professional.md:288 cited test is not registered in CTest (static): test_command_palette
  new| TEST docs/guides/professional.md:288 cited test is not registered in CTest (static): core.shell_palette
  new| TRACE docs/guides/professional.md:15 workflow cites no registered test: Professional level and workspaces
  new| TRACE docs/guides/professional.md:34 workflow cites no registered test: Panel areas and extra windows
  new| TRACE docs/guides/professional.md:63 workflow cites no registered test: Choose the active track and the context
  new| TRACE docs/guides/professional.md:75 workflow cites no registered test: Select notes
  new| TRACE docs/guides/professional.md:85 workflow cites no registered test: Create, move and resize
  new| TRACE docs/guides/professional.md:97 workflow cites no registered test: Copy, paste and duplicate
  new| TRACE docs/guides/professional.md:104 workflow cites no registered test: Grid, snap, zoom and guides
  new| TRACE docs/guides/professional.md:119 workflow cites no registered test: Piano keyboard strip
  new| TRACE docs/guides/professional.md:127 workflow cites no registered test: Velocity and expression lanes
  new| TRACE docs/guides/professional.md:137 workflow cites no registered test: Proposals over the roll
  new| TRACE docs/guides/professional.md:147 workflow cites no registered test: Navigate the timeline
  new| TRACE docs/guides/professional.md:159 workflow cites no registered test: Edit sections
  new| TRACE docs/guides/professional.md:167 workflow cites no registered test: Manage tracks
  new| TRACE docs/guides/professional.md:174 workflow cites no registered test: Harmony, motif and energy lanes
  new| TRACE docs/guides/professional.md:193 workflow cites no registered test: Switch branches
  new| TRACE docs/guides/professional.md:200 workflow cites no registered test: Merge part of another branch
  new| TRACE docs/guides/professional.md:210 workflow cites no registered test: Restore an older version
  new| TRACE docs/guides/professional.md:217 workflow cites no registered test: Search the history
  new| TRACE docs/guides/professional.md:224 workflow cites no registered test: Promote a candidate
  new| TRACE docs/guides/professional.md:232 workflow cites no registered test: Keep history storage in bounds
  new| TRACE docs/guides/professional.md:241 workflow cites no registered test: Work with alternatives in the studio
  new| TRACE docs/guides/professional.md:250 workflow cites no registered test: Panels added to the pages in Round 4
  new| TRACE docs/guides/professional.md:272 workflow cites no registered test: Find and change keys
  new| TRACE docs/guides/professional.md:282 workflow cites no registered test: Run any command by name
  new| round3 guide MG-574: 108 defects (0 migrations, 42 menu paths, 90 keys, 86 cited tests (static), 26 workflows, 0 screenshots, 0 pending, 4 links)
## round3-guides / current-tree MG-604 (ctest)
old {'exit': 0, 'defects': 0, 'defects_digest': 'e3b0c44298fc1c14'}
new {'exit': 0, 'defects': 0, 'defects_digest': 'e3b0c44298fc1c14'}
  old| round3 guide MG-604: OK (0 migrations, 19 menu paths, 32 keys, 43 cited tests (ctest), 11 workflows, 5 screenshots, 3 pending, 15 links, 11 flow steps)
  new| round3 guide MG-604: OK (0 migrations, 19 menu paths, 32 keys, 43 cited tests (ctest), 11 workflows, 5 screenshots, 3 pending, 15 links, 11 flow steps)
## round3-guides / current-tree MG-604 (static)
old {'exit': 1, 'defects': 45, 'defects_digest': 'cc195ff386e18677'}
new {'exit': 1, 'defects': 45, 'defects_digest': 'cc195ff386e18677'}
  old| TEST docs/guides/quickstart.md:9 cited test is not registered in CTest (static): docs.round3_guide_mg573
  old| TEST docs/guides/quickstart.md:10 cited test is not registered in CTest (static): test_keyboard_action_map
  old| TEST docs/guides/quickstart.md:37 cited test is not registered in CTest (static): test_start_screen
  old| TEST docs/guides/quickstart.md:37 cited test is not registered in CTest (static): core.shell_start_screen
  old| TEST docs/guides/quickstart.md:37 cited test is not registered in CTest (static): test_guided_tour
  old| TEST docs/guides/quickstart.md:45 cited test is not registered in CTest (static): test_start_screen
  old| TEST docs/guides/quickstart.md:45 cited test is not registered in CTest (static): test_ai_connection_e2e
  old| TEST docs/guides/quickstart.md:45 cited test is not registered in CTest (static): core.online_offer
  old| TEST docs/guides/quickstart.md:54 cited test is not registered in CTest (static): core.online_offer
  old| TEST docs/guides/quickstart.md:54 cited test is not registered in CTest (static): release.offline_pre_acceptance
  old| TEST docs/guides/quickstart.md:54 cited test is not registered in CTest (static): test_ai_connection_wiring
  old| TEST docs/guides/quickstart.md:72 cited test is not registered in CTest (static): test_connect_claude_dialog
  old| TEST docs/guides/quickstart.md:72 cited test is not registered in CTest (static): test_connection_status_indicator
  old| TEST docs/guides/quickstart.md:73 cited test is not registered in CTest (static): test_settings_window
  old| TEST docs/guides/quickstart.md:86 cited test is not registered in CTest (static): test_ai_song_flow
  old| TEST docs/guides/quickstart.md:86 cited test is not registered in CTest (static): core.ai_song_flow
  old| TEST docs/guides/quickstart.md:98 cited test is not registered in CTest (static): test_plan_card_panel
  old| TEST docs/guides/quickstart.md:98 cited test is not registered in CTest (static): test_plan_editor_panel
  old| TEST docs/guides/quickstart.md:98 cited test is not registered in CTest (static): core.llm_song_plan
  old| TEST docs/guides/quickstart.md:120 cited test is not registered in CTest (static): test_ai_song_flow
  old| TEST docs/guides/quickstart.md:120 cited test is not registered in CTest (static): test_ai_activity_view
  old| TEST docs/guides/quickstart.md:120 cited test is not registered in CTest (static): core.ai_activity
  old| TEST docs/guides/quickstart.md:120 cited test is not registered in CTest (static): test_composer_role_tools
  old| TEST docs/guides/quickstart.md:133 cited test is not registered in CTest (static): test_approval_inbox_panel
  old| TEST docs/guides/quickstart.md:133 cited test is not registered in CTest (static): core.approval_inbox
  old| TEST docs/guides/quickstart.md:133 cited test is not registered in CTest (static): test_ai_song_flow
  old| TEST docs/guides/quickstart.md:153 cited test is not registered in CTest (static): test_layered_roll_create
  old| TEST docs/guides/quickstart.md:153 cited test is not registered in CTest (static): test_layered_roll_move
  old| TEST docs/guides/quickstart.md:153 cited test is not registered in CTest (static): test_context_ai_actions
  old| TEST docs/guides/quickstart.md:154 cited test is not registered in CTest (static): core.contextual_actions
  old| TEST docs/guides/quickstart.md:165 cited test is not registered in CTest (static): test_review_hub
  old| TEST docs/guides/quickstart.md:165 cited test is not registered in CTest (static): test_compare_metrics_panel
  old| TEST docs/guides/quickstart.md:165 cited test is not registered in CTest (static): test_timeline_compare_panel
  old| TEST docs/guides/quickstart.md:180 cited test is not registered in CTest (static): test_export_assistant
  old| TEST docs/guides/quickstart.md:196 cited test is not registered in CTest (static): test_offline_fallback_panel
  old| TEST docs/guides/quickstart.md:196 cited test is not registered in CTest (static): core.offline_fallback
  old| TEST docs/guides/quickstart.md:196 cited test is not registered in CTest (static): test_start_screen
  old| TRACE docs/guides/quickstart.md:28 workflow cites no registered test: Step 1: Open the studio
  old| TRACE docs/guides/quickstart.md:39 workflow cites no registered test: Step 2: Choose Compose with AI
  old| TRACE docs/guides/quickstart.md:47 workflow cites no registered test: Step 3: Accept the connection
  old| TRACE docs/guides/quickstart.md:75 workflow cites no registered test: Step 5: Write a brief
  old| TRACE docs/guides/quickstart.md:88 workflow cites no registered test: Step 6: Review the plan
  old| TRACE docs/guides/quickstart.md:123 workflow cites no registered test: Step 8: Approve the changes
  old| TRACE docs/guides/quickstart.md:135 workflow cites no registered test: Step 9: Edit notes and chords
  old| TRACE docs/guides/quickstart.md:156 workflow cites no registered test: Step 10: Review the song
  old| round3 guide MG-604: 45 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (static), 11 workflows, 5 screenshots, 3 pending, 15 links, 11 flow steps)
  new| TEST docs/guides/quickstart.md:9 cited test is not registered in CTest (static): docs.round3_guide_mg573
  new| TEST docs/guides/quickstart.md:10 cited test is not registered in CTest (static): test_keyboard_action_map
  new| TEST docs/guides/quickstart.md:37 cited test is not registered in CTest (static): test_start_screen
  new| TEST docs/guides/quickstart.md:37 cited test is not registered in CTest (static): core.shell_start_screen
  new| TEST docs/guides/quickstart.md:37 cited test is not registered in CTest (static): test_guided_tour
  new| TEST docs/guides/quickstart.md:45 cited test is not registered in CTest (static): test_start_screen
  new| TEST docs/guides/quickstart.md:45 cited test is not registered in CTest (static): test_ai_connection_e2e
  new| TEST docs/guides/quickstart.md:45 cited test is not registered in CTest (static): core.online_offer
  new| TEST docs/guides/quickstart.md:54 cited test is not registered in CTest (static): core.online_offer
  new| TEST docs/guides/quickstart.md:54 cited test is not registered in CTest (static): release.offline_pre_acceptance
  new| TEST docs/guides/quickstart.md:54 cited test is not registered in CTest (static): test_ai_connection_wiring
  new| TEST docs/guides/quickstart.md:72 cited test is not registered in CTest (static): test_connect_claude_dialog
  new| TEST docs/guides/quickstart.md:72 cited test is not registered in CTest (static): test_connection_status_indicator
  new| TEST docs/guides/quickstart.md:73 cited test is not registered in CTest (static): test_settings_window
  new| TEST docs/guides/quickstart.md:86 cited test is not registered in CTest (static): test_ai_song_flow
  new| TEST docs/guides/quickstart.md:86 cited test is not registered in CTest (static): core.ai_song_flow
  new| TEST docs/guides/quickstart.md:98 cited test is not registered in CTest (static): test_plan_card_panel
  new| TEST docs/guides/quickstart.md:98 cited test is not registered in CTest (static): test_plan_editor_panel
  new| TEST docs/guides/quickstart.md:98 cited test is not registered in CTest (static): core.llm_song_plan
  new| TEST docs/guides/quickstart.md:120 cited test is not registered in CTest (static): test_ai_song_flow
  new| TEST docs/guides/quickstart.md:120 cited test is not registered in CTest (static): test_ai_activity_view
  new| TEST docs/guides/quickstart.md:120 cited test is not registered in CTest (static): core.ai_activity
  new| TEST docs/guides/quickstart.md:120 cited test is not registered in CTest (static): test_composer_role_tools
  new| TEST docs/guides/quickstart.md:133 cited test is not registered in CTest (static): test_approval_inbox_panel
  new| TEST docs/guides/quickstart.md:133 cited test is not registered in CTest (static): core.approval_inbox
  new| TEST docs/guides/quickstart.md:133 cited test is not registered in CTest (static): test_ai_song_flow
  new| TEST docs/guides/quickstart.md:153 cited test is not registered in CTest (static): test_layered_roll_create
  new| TEST docs/guides/quickstart.md:153 cited test is not registered in CTest (static): test_layered_roll_move
  new| TEST docs/guides/quickstart.md:153 cited test is not registered in CTest (static): test_context_ai_actions
  new| TEST docs/guides/quickstart.md:154 cited test is not registered in CTest (static): core.contextual_actions
  new| TEST docs/guides/quickstart.md:165 cited test is not registered in CTest (static): test_review_hub
  new| TEST docs/guides/quickstart.md:165 cited test is not registered in CTest (static): test_compare_metrics_panel
  new| TEST docs/guides/quickstart.md:165 cited test is not registered in CTest (static): test_timeline_compare_panel
  new| TEST docs/guides/quickstart.md:180 cited test is not registered in CTest (static): test_export_assistant
  new| TEST docs/guides/quickstart.md:196 cited test is not registered in CTest (static): test_offline_fallback_panel
  new| TEST docs/guides/quickstart.md:196 cited test is not registered in CTest (static): core.offline_fallback
  new| TEST docs/guides/quickstart.md:196 cited test is not registered in CTest (static): test_start_screen
  new| TRACE docs/guides/quickstart.md:28 workflow cites no registered test: Step 1: Open the studio
  new| TRACE docs/guides/quickstart.md:39 workflow cites no registered test: Step 2: Choose Compose with AI
  new| TRACE docs/guides/quickstart.md:47 workflow cites no registered test: Step 3: Accept the connection
  new| TRACE docs/guides/quickstart.md:75 workflow cites no registered test: Step 5: Write a brief
  new| TRACE docs/guides/quickstart.md:88 workflow cites no registered test: Step 6: Review the plan
  new| TRACE docs/guides/quickstart.md:123 workflow cites no registered test: Step 8: Approve the changes
  new| TRACE docs/guides/quickstart.md:135 workflow cites no registered test: Step 9: Edit notes and chords
  new| TRACE docs/guides/quickstart.md:156 workflow cites no registered test: Step 10: Review the song
  new| round3 guide MG-604: 45 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (static), 11 workflows, 5 screenshots, 3 pending, 15 links, 11 flow steps)
## round3-guides / mg-572_clean_copy
old {'exit': 0, 'defects': 0, 'defects_digest': 'e3b0c44298fc1c14'}
new {'exit': 0, 'defects': 0, 'defects_digest': 'e3b0c44298fc1c14'}
  old| round3 guide MG-572: OK (10 migrations, 11 menu paths, 0 keys, 32 cited tests (list), 0 workflows, 0 screenshots, 0 pending, 5 links)
  new| round3 guide MG-572: OK (10 migrations, 11 menu paths, 0 keys, 32 cited tests (list), 0 workflows, 0 screenshots, 0 pending, 5 links)
## round3-guides / mg-572_menu_path_not_in_bold
old {'exit': 1, 'defects': 1, 'defects_digest': 'ee178999b7217b06'}
new {'exit': 1, 'defects': 1, 'defects_digest': 'ee178999b7217b06'}
  old| MENU docs/guides/workspace-format.md:224 menu path not in bold (unverifiable): File > Save now.
  old| round3 guide MG-572: 1 defects (10 migrations, 11 menu paths, 0 keys, 32 cited tests (list), 0 workflows, 0 screenshots, 0 pending, 5 links)
  new| MENU docs/guides/workspace-format.md:224 menu path not in bold (unverifiable): File > Save now.
  new| round3 guide MG-572: 1 defects (10 migrations, 11 menu paths, 0 keys, 32 cited tests (list), 0 workflows, 0 screenshots, 0 pending, 5 links)
## round3-guides / mg-572_migration_row_removed
old {'exit': 1, 'defects': 1, 'defects_digest': 'a9a27c736646c7d3'}
new {'exit': 1, 'defects': 1, 'defects_digest': 'a9a27c736646c7d3'}
  old| SCHEMA docs/guides/workspace-format.md:0 migration 0008 (0008_prompt_history.sql) is not listed in the schema table
  old| round3 guide MG-572: 1 defects (9 migrations, 11 menu paths, 0 keys, 32 cited tests (list), 0 workflows, 0 screenshots, 0 pending, 5 links)
  new| SCHEMA docs/guides/workspace-format.md:0 migration 0008 (0008_prompt_history.sql) is not listed in the schema table
  new| round3 guide MG-572: 1 defects (9 migrations, 11 menu paths, 0 keys, 32 cited tests (list), 0 workflows, 0 screenshots, 0 pending, 5 links)
## round3-guides / mg-572_missing_anchor
old {'exit': 1, 'defects': 1, 'defects_digest': '7030b862da0f3751'}
new {'exit': 1, 'defects': 1, 'defects_digest': '7030b862da0f3751'}
  old| LINK docs/guides/workspace-format.md:224 missing anchor: #no-such-heading-here
  old| round3 guide MG-572: 1 defects (10 migrations, 11 menu paths, 0 keys, 32 cited tests (list), 0 workflows, 0 screenshots, 0 pending, 6 links)
  new| LINK docs/guides/workspace-format.md:224 missing anchor: #no-such-heading-here
  new| round3 guide MG-572: 1 defects (10 migrations, 11 menu paths, 0 keys, 32 cited tests (list), 0 workflows, 0 screenshots, 0 pending, 6 links)
## round3-guides / mg-572_missing_link_target
old {'exit': 1, 'defects': 1, 'defects_digest': 'd10eecc80c4893ab'}
new {'exit': 1, 'defects': 1, 'defects_digest': 'd10eecc80c4893ab'}
  old| LINK docs/guides/workspace-format.md:224 missing target: does-not-exist.md
  old| round3 guide MG-572: 1 defects (10 migrations, 11 menu paths, 0 keys, 32 cited tests (list), 0 workflows, 0 screenshots, 0 pending, 6 links)
  new| LINK docs/guides/workspace-format.md:224 missing target: does-not-exist.md
  new| round3 guide MG-572: 1 defects (10 migrations, 11 menu paths, 0 keys, 32 cited tests (list), 0 workflows, 0 screenshots, 0 pending, 6 links)
## round3-guides / mg-572_new_migration_not_documented
old {'exit': 1, 'defects': 2, 'defects_digest': 'bc1896d44e1b32be'}
new {'exit': 1, 'defects': 2, 'defects_digest': 'bc1896d44e1b32be'}
  old| SCHEMA docs/guides/workspace-format.md:0 migration 0099 (0099_future.sql) is not listed in the schema table
  old| SCHEMA docs/guides/workspace-format.md:45 current schema version is 99, guide says 10
  old| round3 guide MG-572: 2 defects (10 migrations, 11 menu paths, 0 keys, 32 cited tests (list), 0 workflows, 0 screenshots, 0 pending, 5 links)
  new| SCHEMA docs/guides/workspace-format.md:0 migration 0099 (0099_future.sql) is not listed in the schema table
  new| SCHEMA docs/guides/workspace-format.md:45 current schema version is 99, guide says 10
  new| round3 guide MG-572: 2 defects (10 migrations, 11 menu paths, 0 keys, 32 cited tests (list), 0 workflows, 0 screenshots, 0 pending, 5 links)
## round3-guides / mg-572_undocumented_key
old {'exit': 1, 'defects': 1, 'defects_digest': 'b2f72baed6818918'}
new {'exit': 1, 'defects': 1, 'defects_digest': 'b2f72baed6818918'}
  old| SHORTCUT docs/guides/workspace-format.md:224 key not in docs/lab/engineering/rounds/round3/ux/keyboard.md: Ctrl+Alt+Shift+F12
  old| round3 guide MG-572: 1 defects (10 migrations, 11 menu paths, 1 keys, 32 cited tests (list), 0 workflows, 0 screenshots, 0 pending, 5 links)
  new| SHORTCUT docs/guides/workspace-format.md:224 key not in docs/lab/engineering/rounds/round3/ux/keyboard.md: Ctrl+Alt+Shift+F12
  new| round3 guide MG-572: 1 defects (10 migrations, 11 menu paths, 1 keys, 32 cited tests (list), 0 workflows, 0 screenshots, 0 pending, 5 links)
## round3-guides / mg-572_unknown_menu_path
old {'exit': 1, 'defects': 1, 'defects_digest': '4c34dd20aec8d6a6'}
new {'exit': 1, 'defects': 1, 'defects_digest': '4c34dd20aec8d6a6'}
  old| MENU docs/guides/workspace-format.md:224 menu path not in the current command map: File > Save everything
  old| round3 guide MG-572: 1 defects (10 migrations, 12 menu paths, 0 keys, 32 cited tests (list), 0 workflows, 0 screenshots, 0 pending, 5 links)
  new| MENU docs/guides/workspace-format.md:224 menu path not in the current command map: File > Save everything
  new| round3 guide MG-572: 1 defects (10 migrations, 12 menu paths, 0 keys, 32 cited tests (list), 0 workflows, 0 screenshots, 0 pending, 5 links)
## round3-guides / mg-572_unregistered_test
old {'exit': 1, 'defects': 1, 'defects_digest': '8bd049a62a9112fb'}
new {'exit': 1, 'defects': 1, 'defects_digest': '8bd049a62a9112fb'}
  old| TEST docs/guides/workspace-format.md:224 cited test is not registered in CTest (list): test_does_not_exist_mg572
  old| round3 guide MG-572: 1 defects (10 migrations, 11 menu paths, 0 keys, 33 cited tests (list), 0 workflows, 0 screenshots, 0 pending, 5 links)
  new| TEST docs/guides/workspace-format.md:224 cited test is not registered in CTest (list): test_does_not_exist_mg572
  new| round3 guide MG-572: 1 defects (10 migrations, 11 menu paths, 0 keys, 33 cited tests (list), 0 workflows, 0 screenshots, 0 pending, 5 links)
## round3-guides / mg-572_wrong_current_version
old {'exit': 1, 'defects': 1, 'defects_digest': 'c87fa864bb2b541f'}
new {'exit': 1, 'defects': 1, 'defects_digest': 'c87fa864bb2b541f'}
  old| SCHEMA docs/guides/workspace-format.md:45 current schema version is 10, guide says 9
  old| round3 guide MG-572: 1 defects (10 migrations, 11 menu paths, 0 keys, 32 cited tests (list), 0 workflows, 0 screenshots, 0 pending, 5 links)
  new| SCHEMA docs/guides/workspace-format.md:45 current schema version is 10, guide says 9
  new| round3 guide MG-572: 1 defects (10 migrations, 11 menu paths, 0 keys, 32 cited tests (list), 0 workflows, 0 screenshots, 0 pending, 5 links)
## round3-guides / mg-572_wrong_file_name
old {'exit': 1, 'defects': 1, 'defects_digest': 'db88c585ca0bd506'}
new {'exit': 1, 'defects': 1, 'defects_digest': 'db88c585ca0bd506'}
  old| SCHEMA docs/guides/workspace-format.md:51 migration 0003 is 0003_provider_audit.sql, guide says 0003_audit.sql
  old| round3 guide MG-572: 1 defects (10 migrations, 11 menu paths, 0 keys, 32 cited tests (list), 0 workflows, 0 screenshots, 0 pending, 5 links)
  new| SCHEMA docs/guides/workspace-format.md:51 migration 0003 is 0003_provider_audit.sql, guide says 0003_audit.sql
  new| round3 guide MG-572: 1 defects (10 migrations, 11 menu paths, 0 keys, 32 cited tests (list), 0 workflows, 0 screenshots, 0 pending, 5 links)
## round3-guides / mg-572_wrong_key_after_a_command
old {'exit': 1, 'defects': 2, 'defects_digest': 'c0bdeb8f8afa4176'}
new {'exit': 1, 'defects': 2, 'defects_digest': 'c0bdeb8f8afa4176'}
  old| SHORTCUT docs/guides/workspace-format.md:224 Edit > Undo has key Ctrl+Z, guide says Ctrl+U
  old| SHORTCUT docs/guides/workspace-format.md:224 key not in docs/lab/engineering/rounds/round3/ux/keyboard.md: Ctrl+U
  old| round3 guide MG-572: 2 defects (10 migrations, 12 menu paths, 2 keys, 32 cited tests (list), 0 workflows, 0 screenshots, 0 pending, 5 links)
  new| SHORTCUT docs/guides/workspace-format.md:224 Edit > Undo has key Ctrl+Z, guide says Ctrl+U
  new| SHORTCUT docs/guides/workspace-format.md:224 key not in docs/lab/engineering/rounds/round3/ux/keyboard.md: Ctrl+U
  new| round3 guide MG-572: 2 defects (10 migrations, 12 menu paths, 2 keys, 32 cited tests (list), 0 workflows, 0 screenshots, 0 pending, 5 links)
## round3-guides / mg-572_wrong_table_name
old {'exit': 1, 'defects': 2, 'defects_digest': '778501be570d5f1a'}
new {'exit': 1, 'defects': 2, 'defects_digest': '778501be570d5f1a'}
  old| SCHEMA docs/guides/workspace-format.md:50 migration 0002 creates provider_budgets, not listed
  old| SCHEMA docs/guides/workspace-format.md:50 migration 0002 does not create provider_budget
  old| round3 guide MG-572: 2 defects (10 migrations, 11 menu paths, 0 keys, 32 cited tests (list), 0 workflows, 0 screenshots, 0 pending, 5 links)
  new| SCHEMA docs/guides/workspace-format.md:50 migration 0002 creates provider_budgets, not listed
  new| SCHEMA docs/guides/workspace-format.md:50 migration 0002 does not create provider_budget
  new| round3 guide MG-572: 2 defects (10 migrations, 11 menu paths, 0 keys, 32 cited tests (list), 0 workflows, 0 screenshots, 0 pending, 5 links)
## round3-guides / mg-573_clean_copy
old {'exit': 0, 'defects': 0, 'defects_digest': 'e3b0c44298fc1c14'}
new {'exit': 0, 'defects': 0, 'defects_digest': 'e3b0c44298fc1c14'}
  old| round3 guide MG-573: OK (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 0 workflows, 5 screenshots, 3 pending, 15 links)
  new| round3 guide MG-573: OK (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 0 workflows, 5 screenshots, 3 pending, 15 links)
## round3-guides / mg-573_drawn__non-native__image
old {'exit': 1, 'defects': 1, 'defects_digest': '3ea6fc55a0142a6f'}
new {'exit': 1, 'defects': 1, 'defects_digest': '3ea6fc55a0142a6f'}
  old| SHOT docs/guides/quickstart.md:205 not a native capture (native-*.png under .autonomy/evidence/MG-302/ or docs/lab/engineering/rounds/round3/ux/screenshots/): drawn.png
  old| round3 guide MG-573: 1 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 0 workflows, 6 screenshots, 3 pending, 16 links)
  new| SHOT docs/guides/quickstart.md:205 not a native capture (native-*.png under .autonomy/evidence/MG-302/ or docs/lab/engineering/rounds/round3/ux/screenshots/): drawn.png
  new| round3 guide MG-573: 1 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 0 workflows, 6 screenshots, 3 pending, 16 links)
## round3-guides / mg-573_menu_path_not_in_bold
old {'exit': 1, 'defects': 1, 'defects_digest': '2081c7f8665ea8ac'}
new {'exit': 1, 'defects': 1, 'defects_digest': '2081c7f8665ea8ac'}
  old| MENU docs/guides/quickstart.md:205 menu path not in bold (unverifiable): File > Save now.
  old| round3 guide MG-573: 1 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 0 workflows, 5 screenshots, 3 pending, 15 links)
  new| MENU docs/guides/quickstart.md:205 menu path not in bold (unverifiable): File > Save now.
  new| round3 guide MG-573: 1 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 0 workflows, 5 screenshots, 3 pending, 15 links)
## round3-guides / mg-573_missing_anchor
old {'exit': 1, 'defects': 1, 'defects_digest': '08c484cfed1234fb'}
new {'exit': 1, 'defects': 1, 'defects_digest': '08c484cfed1234fb'}
  old| LINK docs/guides/quickstart.md:205 missing anchor: #no-such-heading-here
  old| round3 guide MG-573: 1 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 0 workflows, 5 screenshots, 3 pending, 16 links)
  new| LINK docs/guides/quickstart.md:205 missing anchor: #no-such-heading-here
  new| round3 guide MG-573: 1 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 0 workflows, 5 screenshots, 3 pending, 16 links)
## round3-guides / mg-573_missing_link_target
old {'exit': 1, 'defects': 1, 'defects_digest': 'fdb7f2014f124667'}
new {'exit': 1, 'defects': 1, 'defects_digest': 'fdb7f2014f124667'}
  old| LINK docs/guides/quickstart.md:205 missing target: does-not-exist.md
  old| round3 guide MG-573: 1 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 0 workflows, 5 screenshots, 3 pending, 16 links)
  new| LINK docs/guides/quickstart.md:205 missing target: does-not-exist.md
  new| round3 guide MG-573: 1 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 0 workflows, 5 screenshots, 3 pending, 16 links)
## round3-guides / mg-573_missing_screenshot
old {'exit': 1, 'defects': 2, 'defects_digest': 'c8e45035f77dca29'}
new {'exit': 1, 'defects': 2, 'defects_digest': 'c8e45035f77dca29'}
  old| SHOT docs/guides/quickstart.md:205 image missing: ../../.autonomy/evidence/MG-302/native-missing.png
  old| LINK docs/guides/quickstart.md:205 missing target: ../../.autonomy/evidence/MG-302/native-missing.png
  old| round3 guide MG-573: 2 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 0 workflows, 6 screenshots, 3 pending, 16 links)
  new| SHOT docs/guides/quickstart.md:205 image missing: ../../.autonomy/evidence/MG-302/native-missing.png
  new| LINK docs/guides/quickstart.md:205 missing target: ../../.autonomy/evidence/MG-302/native-missing.png
  new| round3 guide MG-573: 2 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 0 workflows, 6 screenshots, 3 pending, 16 links)
## round3-guides / mg-573_obsolete_menu_name
old {'exit': 1, 'defects': 1, 'defects_digest': 'c372f8f9714e61d7'}
new {'exit': 1, 'defects': 1, 'defects_digest': 'c372f8f9714e61d7'}
  old| OBSOLETE docs/guides/quickstart.md:205 menu path not in the current command map: Transport > Play
  old| round3 guide MG-573: 1 defects (0 migrations, 20 menu paths, 32 keys, 43 cited tests (list), 0 workflows, 5 screenshots, 3 pending, 15 links)
  new| OBSOLETE docs/guides/quickstart.md:205 menu path not in the current command map: Transport > Play
  new| round3 guide MG-573: 1 defects (0 migrations, 20 menu paths, 32 keys, 43 cited tests (list), 0 workflows, 5 screenshots, 3 pending, 15 links)
## round3-guides / mg-573_undocumented_key
old {'exit': 1, 'defects': 1, 'defects_digest': '0c1d58e180f5b773'}
new {'exit': 1, 'defects': 1, 'defects_digest': '0c1d58e180f5b773'}
  old| SHORTCUT docs/guides/quickstart.md:205 key not in docs/lab/engineering/rounds/round3/ux/keyboard.md: Ctrl+Alt+Shift+F12
  old| round3 guide MG-573: 1 defects (0 migrations, 19 menu paths, 33 keys, 43 cited tests (list), 0 workflows, 5 screenshots, 3 pending, 15 links)
  new| SHORTCUT docs/guides/quickstart.md:205 key not in docs/lab/engineering/rounds/round3/ux/keyboard.md: Ctrl+Alt+Shift+F12
  new| round3 guide MG-573: 1 defects (0 migrations, 19 menu paths, 33 keys, 43 cited tests (list), 0 workflows, 5 screenshots, 3 pending, 15 links)
## round3-guides / mg-573_unknown_menu_path
old {'exit': 1, 'defects': 1, 'defects_digest': '86eae0264bb8a5db'}
new {'exit': 1, 'defects': 1, 'defects_digest': '86eae0264bb8a5db'}
  old| OBSOLETE docs/guides/quickstart.md:205 menu path not in the current command map: File > Save everything
  old| round3 guide MG-573: 1 defects (0 migrations, 20 menu paths, 32 keys, 43 cited tests (list), 0 workflows, 5 screenshots, 3 pending, 15 links)
  new| OBSOLETE docs/guides/quickstart.md:205 menu path not in the current command map: File > Save everything
  new| round3 guide MG-573: 1 defects (0 migrations, 20 menu paths, 32 keys, 43 cited tests (list), 0 workflows, 5 screenshots, 3 pending, 15 links)
## round3-guides / mg-573_unregistered_test
old {'exit': 1, 'defects': 1, 'defects_digest': '3bf28cd0a2b3007e'}
new {'exit': 1, 'defects': 1, 'defects_digest': '3bf28cd0a2b3007e'}
  old| TEST docs/guides/quickstart.md:205 cited test is not registered in CTest (list): test_does_not_exist_mg572
  old| round3 guide MG-573: 1 defects (0 migrations, 19 menu paths, 32 keys, 44 cited tests (list), 0 workflows, 5 screenshots, 3 pending, 15 links)
  new| TEST docs/guides/quickstart.md:205 cited test is not registered in CTest (list): test_does_not_exist_mg572
  new| round3 guide MG-573: 1 defects (0 migrations, 19 menu paths, 32 keys, 44 cited tests (list), 0 workflows, 5 screenshots, 3 pending, 15 links)
## round3-guides / mg-573_wrong_key_after_a_command
old {'exit': 1, 'defects': 2, 'defects_digest': '4d1401f6cdab11d8'}
new {'exit': 1, 'defects': 2, 'defects_digest': '4d1401f6cdab11d8'}
  old| SHORTCUT docs/guides/quickstart.md:205 Edit > Undo has key Ctrl+Z, guide says Ctrl+U
  old| SHORTCUT docs/guides/quickstart.md:205 key not in docs/lab/engineering/rounds/round3/ux/keyboard.md: Ctrl+U
  old| round3 guide MG-573: 2 defects (0 migrations, 20 menu paths, 34 keys, 43 cited tests (list), 0 workflows, 5 screenshots, 3 pending, 15 links)
  new| SHORTCUT docs/guides/quickstart.md:205 Edit > Undo has key Ctrl+Z, guide says Ctrl+U
  new| SHORTCUT docs/guides/quickstart.md:205 key not in docs/lab/engineering/rounds/round3/ux/keyboard.md: Ctrl+U
  new| round3 guide MG-573: 2 defects (0 migrations, 20 menu paths, 34 keys, 43 cited tests (list), 0 workflows, 5 screenshots, 3 pending, 15 links)
## round3-guides / mg-574_clean_copy
old {'exit': 0, 'defects': 0, 'defects_digest': 'e3b0c44298fc1c14'}
new {'exit': 0, 'defects': 0, 'defects_digest': 'e3b0c44298fc1c14'}
  old| round3 guide MG-574: OK (0 migrations, 42 menu paths, 90 keys, 86 cited tests (list), 26 workflows, 0 screenshots, 0 pending, 4 links)
  new| round3 guide MG-574: OK (0 migrations, 42 menu paths, 90 keys, 86 cited tests (list), 26 workflows, 0 screenshots, 0 pending, 4 links)
## round3-guides / mg-574_menu_path_not_in_bold
old {'exit': 1, 'defects': 1, 'defects_digest': '4c12fb3015230542'}
new {'exit': 1, 'defects': 1, 'defects_digest': '4c12fb3015230542'}
  old| MENU docs/guides/professional.md:290 menu path not in bold (unverifiable): File > Save now.
  old| round3 guide MG-574: 1 defects (0 migrations, 42 menu paths, 90 keys, 86 cited tests (list), 26 workflows, 0 screenshots, 0 pending, 4 links)
  new| MENU docs/guides/professional.md:290 menu path not in bold (unverifiable): File > Save now.
  new| round3 guide MG-574: 1 defects (0 migrations, 42 menu paths, 90 keys, 86 cited tests (list), 26 workflows, 0 screenshots, 0 pending, 4 links)
## round3-guides / mg-574_missing_anchor
old {'exit': 1, 'defects': 1, 'defects_digest': 'e36e1f240ea08acd'}
new {'exit': 1, 'defects': 1, 'defects_digest': 'e36e1f240ea08acd'}
  old| LINK docs/guides/professional.md:290 missing anchor: #no-such-heading-here
  old| round3 guide MG-574: 1 defects (0 migrations, 42 menu paths, 90 keys, 86 cited tests (list), 26 workflows, 0 screenshots, 0 pending, 5 links)
  new| LINK docs/guides/professional.md:290 missing anchor: #no-such-heading-here
  new| round3 guide MG-574: 1 defects (0 migrations, 42 menu paths, 90 keys, 86 cited tests (list), 26 workflows, 0 screenshots, 0 pending, 5 links)
## round3-guides / mg-574_missing_link_target
old {'exit': 1, 'defects': 1, 'defects_digest': '649b87c8df17f556'}
new {'exit': 1, 'defects': 1, 'defects_digest': '649b87c8df17f556'}
  old| LINK docs/guides/professional.md:290 missing target: does-not-exist.md
  old| round3 guide MG-574: 1 defects (0 migrations, 42 menu paths, 90 keys, 86 cited tests (list), 26 workflows, 0 screenshots, 0 pending, 5 links)
  new| LINK docs/guides/professional.md:290 missing target: does-not-exist.md
  new| round3 guide MG-574: 1 defects (0 migrations, 42 menu paths, 90 keys, 86 cited tests (list), 26 workflows, 0 screenshots, 0 pending, 5 links)
## round3-guides / mg-574_undocumented_key
old {'exit': 1, 'defects': 1, 'defects_digest': '25ad98b2e7006bff'}
new {'exit': 1, 'defects': 1, 'defects_digest': '25ad98b2e7006bff'}
  old| SHORTCUT docs/guides/professional.md:290 key not in docs/lab/engineering/rounds/round3/ux/keyboard.md: Ctrl+Alt+Shift+F12
  old| round3 guide MG-574: 1 defects (0 migrations, 42 menu paths, 91 keys, 86 cited tests (list), 26 workflows, 0 screenshots, 0 pending, 4 links)
  new| SHORTCUT docs/guides/professional.md:290 key not in docs/lab/engineering/rounds/round3/ux/keyboard.md: Ctrl+Alt+Shift+F12
  new| round3 guide MG-574: 1 defects (0 migrations, 42 menu paths, 91 keys, 86 cited tests (list), 26 workflows, 0 screenshots, 0 pending, 4 links)
## round3-guides / mg-574_unknown_menu_path
old {'exit': 1, 'defects': 1, 'defects_digest': '0786419ad22dce03'}
new {'exit': 1, 'defects': 1, 'defects_digest': '0786419ad22dce03'}
  old| MENU docs/guides/professional.md:290 menu path not in the current command map: File > Save everything
  old| round3 guide MG-574: 1 defects (0 migrations, 43 menu paths, 90 keys, 86 cited tests (list), 26 workflows, 0 screenshots, 0 pending, 4 links)
  new| MENU docs/guides/professional.md:290 menu path not in the current command map: File > Save everything
  new| round3 guide MG-574: 1 defects (0 migrations, 43 menu paths, 90 keys, 86 cited tests (list), 26 workflows, 0 screenshots, 0 pending, 4 links)
## round3-guides / mg-574_unregistered_test
old {'exit': 1, 'defects': 1, 'defects_digest': '57d7d84abf451dcf'}
new {'exit': 1, 'defects': 1, 'defects_digest': '57d7d84abf451dcf'}
  old| TEST docs/guides/professional.md:290 cited test is not registered in CTest (list): test_does_not_exist_mg572
  old| round3 guide MG-574: 1 defects (0 migrations, 42 menu paths, 90 keys, 87 cited tests (list), 26 workflows, 0 screenshots, 0 pending, 4 links)
  new| TEST docs/guides/professional.md:290 cited test is not registered in CTest (list): test_does_not_exist_mg572
  new| round3 guide MG-574: 1 defects (0 migrations, 42 menu paths, 90 keys, 87 cited tests (list), 26 workflows, 0 screenshots, 0 pending, 4 links)
## round3-guides / mg-574_workflow_without_a_test
old {'exit': 1, 'defects': 1, 'defects_digest': '7b4ff473f5a29d68'}
new {'exit': 1, 'defects': 1, 'defects_digest': '7b4ff473f5a29d68'}
  old| TRACE docs/guides/professional.md:290 workflow cites no registered test: Untested workflow
  old| round3 guide MG-574: 1 defects (0 migrations, 42 menu paths, 90 keys, 86 cited tests (list), 27 workflows, 0 screenshots, 0 pending, 4 links)
  new| TRACE docs/guides/professional.md:290 workflow cites no registered test: Untested workflow
  new| round3 guide MG-574: 1 defects (0 migrations, 42 menu paths, 90 keys, 86 cited tests (list), 27 workflows, 0 screenshots, 0 pending, 4 links)
## round3-guides / mg-574_wrong_key_after_a_command
old {'exit': 1, 'defects': 2, 'defects_digest': '58e08a937c8d4d2e'}
new {'exit': 1, 'defects': 2, 'defects_digest': '58e08a937c8d4d2e'}
  old| SHORTCUT docs/guides/professional.md:290 Edit > Undo has key Ctrl+Z, guide says Ctrl+U
  old| SHORTCUT docs/guides/professional.md:290 key not in docs/lab/engineering/rounds/round3/ux/keyboard.md: Ctrl+U
  old| round3 guide MG-574: 2 defects (0 migrations, 43 menu paths, 92 keys, 86 cited tests (list), 26 workflows, 0 screenshots, 0 pending, 4 links)
  new| SHORTCUT docs/guides/professional.md:290 Edit > Undo has key Ctrl+Z, guide says Ctrl+U
  new| SHORTCUT docs/guides/professional.md:290 key not in docs/lab/engineering/rounds/round3/ux/keyboard.md: Ctrl+U
  new| round3 guide MG-574: 2 defects (0 migrations, 43 menu paths, 92 keys, 86 cited tests (list), 26 workflows, 0 screenshots, 0 pending, 4 links)
## round3-guides / mg-604_ai-first_step_duplicated
old {'exit': 1, 'defects': 2, 'defects_digest': '2934f8e9e0a1b472'}
new {'exit': 1, 'defects': 2, 'defects_digest': '2934f8e9e0a1b472'}
  old| FLOW docs/guides/quickstart.md:135 step 8 found where step 9 belongs (steps 1..11 in order)
  old| FLOW docs/guides/quickstart.md:0 missing ### Step 9: (edit)
  old| round3 guide MG-604: 2 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 15 links, 10 flow steps)
  new| FLOW docs/guides/quickstart.md:135 step 8 found where step 9 belongs (steps 1..11 in order)
  new| FLOW docs/guides/quickstart.md:0 missing ### Step 9: (edit)
  new| round3 guide MG-604: 2 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 15 links, 10 flow steps)
## round3-guides / mg-604_ai-first_step_missing
old {'exit': 1, 'defects': 7, 'defects_digest': 'ac44bc5fb06f4f05'}
new {'exit': 1, 'defects': 7, 'defects_digest': 'ac44bc5fb06f4f05'}
  old| FLOW docs/guides/quickstart.md:88 step 6 found where step 5 belongs (steps 1..11 in order)
  old| FLOW docs/guides/quickstart.md:100 step 7 found where step 6 belongs (steps 1..11 in order)
  old| FLOW docs/guides/quickstart.md:123 step 8 found where step 7 belongs (steps 1..11 in order)
  old| FLOW docs/guides/quickstart.md:135 step 9 found where step 8 belongs (steps 1..11 in order)
  old| FLOW docs/guides/quickstart.md:156 step 10 found where step 9 belongs (steps 1..11 in order)
  old| FLOW docs/guides/quickstart.md:167 step 11 found where step 10 belongs (steps 1..11 in order)
  old| FLOW docs/guides/quickstart.md:0 missing ### Step 5: (brief)
  old| round3 guide MG-604: 7 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 15 links, 4 flow steps)
  new| FLOW docs/guides/quickstart.md:88 step 6 found where step 5 belongs (steps 1..11 in order)
  new| FLOW docs/guides/quickstart.md:100 step 7 found where step 6 belongs (steps 1..11 in order)
  new| FLOW docs/guides/quickstart.md:123 step 8 found where step 7 belongs (steps 1..11 in order)
  new| FLOW docs/guides/quickstart.md:135 step 9 found where step 8 belongs (steps 1..11 in order)
  new| FLOW docs/guides/quickstart.md:156 step 10 found where step 9 belongs (steps 1..11 in order)
  new| FLOW docs/guides/quickstart.md:167 step 11 found where step 10 belongs (steps 1..11 in order)
  new| FLOW docs/guides/quickstart.md:0 missing ### Step 5: (brief)
  new| round3 guide MG-604: 7 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 15 links, 4 flow steps)
## round3-guides / mg-604_ai-first_step_without_its_subject
old {'exit': 1, 'defects': 1, 'defects_digest': 'dc1ff24d95ea06dd'}
new {'exit': 1, 'defects': 1, 'defects_digest': 'dc1ff24d95ea06dd'}
  old| FLOW docs/guides/quickstart.md:100 step 7 must be about 'generate': Wait a moment
  old| round3 guide MG-604: 1 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 15 links, 11 flow steps)
  new| FLOW docs/guides/quickstart.md:100 step 7 must be about 'generate': Wait a moment
  new| round3 guide MG-604: 1 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 15 links, 11 flow steps)
## round3-guides / mg-604_ai-first_steps_out_of_order
old {'exit': 1, 'defects': 2, 'defects_digest': 'a8d5ef84626db53d'}
new {'exit': 1, 'defects': 2, 'defects_digest': 'a8d5ef84626db53d'}
  old| FLOW docs/guides/quickstart.md:39 step 3 found where step 2 belongs (steps 1..11 in order)
  old| FLOW docs/guides/quickstart.md:47 step 2 found where step 3 belongs (steps 1..11 in order)
  old| round3 guide MG-604: 2 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 15 links, 9 flow steps)
  new| FLOW docs/guides/quickstart.md:39 step 3 found where step 2 belongs (steps 1..11 in order)
  new| FLOW docs/guides/quickstart.md:47 step 2 found where step 3 belongs (steps 1..11 in order)
  new| round3 guide MG-604: 2 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 15 links, 9 flow steps)
## round3-guides / mg-604_billing_wording_missing
old {'exit': 1, 'defects': 1, 'defects_digest': '0eef84ece597cd57'}
new {'exit': 1, 'defects': 1, 'defects_digest': '0eef84ece597cd57'}
  old| CONSENT docs/guides/quickstart.md:0 missing the sentence that Claude use is billed to your own key
  old| round3 guide MG-604: 1 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 15 links, 11 flow steps)
  new| CONSENT docs/guides/quickstart.md:0 missing the sentence that Claude use is billed to your own key
  new| round3 guide MG-604: 1 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 15 links, 11 flow steps)
## round3-guides / mg-604_clean_copy
old {'exit': 0, 'defects': 0, 'defects_digest': 'e3b0c44298fc1c14'}
new {'exit': 0, 'defects': 0, 'defects_digest': 'e3b0c44298fc1c14'}
  old| round3 guide MG-604: OK (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 15 links, 11 flow steps)
  new| round3 guide MG-604: OK (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 15 links, 11 flow steps)
## round3-guides / mg-604_consent_wording_missing
old {'exit': 1, 'defects': 1, 'defects_digest': '09a6c6e73ee18ad2'}
new {'exit': 1, 'defects': 1, 'defects_digest': '09a6c6e73ee18ad2'}
  old| CONSENT docs/guides/quickstart.md:0 missing the sentence that nothing connects until you choose AI and agree
  old| round3 guide MG-604: 1 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 15 links, 11 flow steps)
  new| CONSENT docs/guides/quickstart.md:0 missing the sentence that nothing connects until you choose AI and agree
  new| round3 guide MG-604: 1 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 15 links, 11 flow steps)
## round3-guides / mg-604_drawn__non-native__image
old {'exit': 1, 'defects': 1, 'defects_digest': '3ea6fc55a0142a6f'}
new {'exit': 1, 'defects': 1, 'defects_digest': '3ea6fc55a0142a6f'}
  old| SHOT docs/guides/quickstart.md:205 not a native capture (native-*.png under .autonomy/evidence/MG-302/ or docs/lab/engineering/rounds/round3/ux/screenshots/): drawn.png
  old| round3 guide MG-604: 1 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 11 workflows, 6 screenshots, 3 pending, 16 links, 11 flow steps)
  new| SHOT docs/guides/quickstart.md:205 not a native capture (native-*.png under .autonomy/evidence/MG-302/ or docs/lab/engineering/rounds/round3/ux/screenshots/): drawn.png
  new| round3 guide MG-604: 1 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 11 workflows, 6 screenshots, 3 pending, 16 links, 11 flow steps)
## round3-guides / mg-604_menu_path_not_in_bold
old {'exit': 1, 'defects': 1, 'defects_digest': '2081c7f8665ea8ac'}
new {'exit': 1, 'defects': 1, 'defects_digest': '2081c7f8665ea8ac'}
  old| MENU docs/guides/quickstart.md:205 menu path not in bold (unverifiable): File > Save now.
  old| round3 guide MG-604: 1 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 15 links, 11 flow steps)
  new| MENU docs/guides/quickstart.md:205 menu path not in bold (unverifiable): File > Save now.
  new| round3 guide MG-604: 1 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 15 links, 11 flow steps)
## round3-guides / mg-604_missing_anchor
old {'exit': 1, 'defects': 1, 'defects_digest': '08c484cfed1234fb'}
new {'exit': 1, 'defects': 1, 'defects_digest': '08c484cfed1234fb'}
  old| LINK docs/guides/quickstart.md:205 missing anchor: #no-such-heading-here
  old| round3 guide MG-604: 1 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 16 links, 11 flow steps)
  new| LINK docs/guides/quickstart.md:205 missing anchor: #no-such-heading-here
  new| round3 guide MG-604: 1 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 16 links, 11 flow steps)
## round3-guides / mg-604_missing_link_target
old {'exit': 1, 'defects': 1, 'defects_digest': 'fdb7f2014f124667'}
new {'exit': 1, 'defects': 1, 'defects_digest': 'fdb7f2014f124667'}
  old| LINK docs/guides/quickstart.md:205 missing target: does-not-exist.md
  old| round3 guide MG-604: 1 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 16 links, 11 flow steps)
  new| LINK docs/guides/quickstart.md:205 missing target: does-not-exist.md
  new| round3 guide MG-604: 1 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 16 links, 11 flow steps)
## round3-guides / mg-604_obsolete_first-run_path
old {'exit': 1, 'defects': 1, 'defects_digest': '102c89dad1d21564'}
new {'exit': 1, 'defects': 1, 'defects_digest': '102c89dad1d21564'}
  old| OBSOLETE docs/guides/quickstart.md:205 View > Composer workbench: Round 3 first-run step; proposals are reviewed in the AI composer Approvals tab (MG-592)
  old| round3 guide MG-604: 1 defects (0 migrations, 20 menu paths, 32 keys, 43 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 15 links, 11 flow steps)
  new| OBSOLETE docs/guides/quickstart.md:205 View > Composer workbench: Round 3 first-run step; proposals are reviewed in the AI composer Approvals tab (MG-592)
  new| round3 guide MG-604: 1 defects (0 migrations, 20 menu paths, 32 keys, 43 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 15 links, 11 flow steps)
## round3-guides / mg-604_offline_section_missing
old {'exit': 1, 'defects': 1, 'defects_digest': 'd3f94907c4976f36'}
new {'exit': 1, 'defects': 1, 'defects_digest': 'd3f94907c4976f36'}
  old| FLOW docs/guides/quickstart.md:0 missing the '## Offline' section (Compose offline and the announced fallback)
  old| round3 guide MG-604: 1 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 15 links, 11 flow steps)
  new| FLOW docs/guides/quickstart.md:0 missing the '## Offline' section (Compose offline and the announced fallback)
  new| round3 guide MG-604: 1 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 15 links, 11 flow steps)
## round3-guides / mg-604_retired_menu__view___panels_
old {'exit': 1, 'defects': 1, 'defects_digest': '18a5c401e1264273'}
new {'exit': 1, 'defects': 1, 'defects_digest': '18a5c401e1264273'}
  old| OBSOLETE docs/guides/quickstart.md:205 View > Panels > Tracks: retired (the owner asked that no feature hide behind View > Panels; every panel is anchored in the Panels tab and placed on its page)
  old| round3 guide MG-604: 1 defects (0 migrations, 20 menu paths, 32 keys, 43 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 15 links, 11 flow steps)
  new| OBSOLETE docs/guides/quickstart.md:205 View > Panels > Tracks: retired (the owner asked that no feature hide behind View > Panels; every panel is anchored in the Panels tab and placed on its page)
  new| round3 guide MG-604: 1 defects (0 migrations, 20 menu paths, 32 keys, 43 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 15 links, 11 flow steps)
## round3-guides / mg-604_step_without_a_test
old {'exit': 1, 'defects': 1, 'defects_digest': '7b6e40d1db940a8f'}
new {'exit': 1, 'defects': 1, 'defects_digest': '7b6e40d1db940a8f'}
  old| TRACE docs/guides/quickstart.md:205 workflow cites no registered test: Untested note
  old| round3 guide MG-604: 1 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 12 workflows, 5 screenshots, 3 pending, 15 links, 11 flow steps)
  new| TRACE docs/guides/quickstart.md:205 workflow cites no registered test: Untested note
  new| round3 guide MG-604: 1 defects (0 migrations, 19 menu paths, 32 keys, 43 cited tests (list), 12 workflows, 5 screenshots, 3 pending, 15 links, 11 flow steps)
## round3-guides / mg-604_undocumented_key
old {'exit': 1, 'defects': 1, 'defects_digest': '0c1d58e180f5b773'}
new {'exit': 1, 'defects': 1, 'defects_digest': '0c1d58e180f5b773'}
  old| SHORTCUT docs/guides/quickstart.md:205 key not in docs/lab/engineering/rounds/round3/ux/keyboard.md: Ctrl+Alt+Shift+F12
  old| round3 guide MG-604: 1 defects (0 migrations, 19 menu paths, 33 keys, 43 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 15 links, 11 flow steps)
  new| SHORTCUT docs/guides/quickstart.md:205 key not in docs/lab/engineering/rounds/round3/ux/keyboard.md: Ctrl+Alt+Shift+F12
  new| round3 guide MG-604: 1 defects (0 migrations, 19 menu paths, 33 keys, 43 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 15 links, 11 flow steps)
## round3-guides / mg-604_unknown_menu_path
old {'exit': 1, 'defects': 1, 'defects_digest': 'b686e45a7aa90b20'}
new {'exit': 1, 'defects': 1, 'defects_digest': 'b686e45a7aa90b20'}
  old| MENU docs/guides/quickstart.md:205 menu path not in the current command map: File > Save everything
  old| round3 guide MG-604: 1 defects (0 migrations, 20 menu paths, 32 keys, 43 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 15 links, 11 flow steps)
  new| MENU docs/guides/quickstart.md:205 menu path not in the current command map: File > Save everything
  new| round3 guide MG-604: 1 defects (0 migrations, 20 menu paths, 32 keys, 43 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 15 links, 11 flow steps)
## round3-guides / mg-604_unregistered_test
old {'exit': 1, 'defects': 1, 'defects_digest': '3bf28cd0a2b3007e'}
new {'exit': 1, 'defects': 1, 'defects_digest': '3bf28cd0a2b3007e'}
  old| TEST docs/guides/quickstart.md:205 cited test is not registered in CTest (list): test_does_not_exist_mg572
  old| round3 guide MG-604: 1 defects (0 migrations, 19 menu paths, 32 keys, 44 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 15 links, 11 flow steps)
  new| TEST docs/guides/quickstart.md:205 cited test is not registered in CTest (list): test_does_not_exist_mg572
  new| round3 guide MG-604: 1 defects (0 migrations, 19 menu paths, 32 keys, 44 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 15 links, 11 flow steps)
## round3-guides / mg-604_wrong_key_after_a_command
old {'exit': 1, 'defects': 2, 'defects_digest': '4d1401f6cdab11d8'}
new {'exit': 1, 'defects': 2, 'defects_digest': '4d1401f6cdab11d8'}
  old| SHORTCUT docs/guides/quickstart.md:205 Edit > Undo has key Ctrl+Z, guide says Ctrl+U
  old| SHORTCUT docs/guides/quickstart.md:205 key not in docs/lab/engineering/rounds/round3/ux/keyboard.md: Ctrl+U
  old| round3 guide MG-604: 2 defects (0 migrations, 20 menu paths, 34 keys, 43 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 15 links, 11 flow steps)
  new| SHORTCUT docs/guides/quickstart.md:205 Edit > Undo has key Ctrl+Z, guide says Ctrl+U
  new| SHORTCUT docs/guides/quickstart.md:205 key not in docs/lab/engineering/rounds/round3/ux/keyboard.md: Ctrl+U
  new| round3 guide MG-604: 2 defects (0 migrations, 20 menu paths, 34 keys, 43 cited tests (list), 11 workflows, 5 screenshots, 3 pending, 15 links, 11 flow steps)
## round3-research / self-test
old {'exit': 0}
new {'exit': 0}
  old| Ran 38 tests in 33.416s
  old| OK
  new| round3 research selftest: all 36 defects detected
  new| round3-research self-test: OK (37 cases)
## round4-research / self-test
old {'exit': 0}
new {'exit': 0}
  old| round4 research negative: 24/24 mutations rejected, 0 failures
  new| round4 research negative: 24/24 mutations rejected, 0 failures
  new| round4-research self-test: OK (2 cases)
## round5-research / self-test
old {'exit': 0}
new {'exit': 0}
  old| round5 research negative: 20/20 mutations rejected, 0 failures
  new| round5 research negative: 20/20 mutations rejected, 0 failures
  new| round5-research self-test: OK (3 cases)
## round3-guides / self-test
old {'exit': 0}
new {'exit': 0}
  old| round3 guides selftest: all 48 defects detected
  new| round3 guides selftest: all 48 defects detected
  new| round3-guides self-test: OK (2 cases)
```
