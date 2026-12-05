# MG-867 (R6-291) parity: Round 6 migration audit, Python vs C++

Revision: 0d97f34fe73855b2d3da3eda00feb0750d9cafed (the feature branch before the deletion commit). Old: scripts/round6_migration_check.py
on the current tree (`check`, validators on) and on every planted case of tests/scripts/test_round6_migration.py
(AuditTest audit calls, CliTest runs), recorded by `.autonomy/evidence/MG-867/parity_r6m.py`. New:
`mg_repo_check round6-migration --self-test --parity DIR` through tests/repo_check/drivers/r6-277-jobs.cmake.
Defect lines are the problem lines (FAIL: prefix removed); exit-2 cases compare as one `<input error>` line (the
exception wording of Python and C++ differs; both print `round6 migration: FAILED (1 problem)` and exit 2).
Digest: first 16 hex of the sha256 of the sorted defect lines joined with LF. The Python Round5ScopeTest cases went
with the retired Round 5 audit and have no counterpart. Validators: Python ran ledger validate and the Round 5
audit, C++ runs ledger validate in process (the Round 5 audit is retired).

| case | old exit | new exit | old defects | new defects | old digest | new digest | equal |
|---|---|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| active_entry_drift | 1 | 1 | 2 | 2 | 9d756ae59b8c8752 | 9d756ae59b8c8752 | yes |
| amend_manifest_header_and_drift | 1 | 1 | 1 | 1 | 673e78b6e4568d1d | 673e78b6e4568d1d | yes |
| amend_manifest_header_and_drift_2 | 1 | 1 | 1 | 1 | 053d9f00d4402c3d | 053d9f00d4402c3d | yes |
| amend_manifest_missing | 1 | 1 | 1 | 1 | a769ff0370b9c204 | a769ff0370b9c204 | yes |
| amended_entry_drift_against_round6_plan | 1 | 1 | 2 | 2 | a0cd7e8a363eb582 | a0cd7e8a363eb582 | yes |
| amended_frozen_record_tampered | 1 | 1 | 2 | 2 | 194a00ca113ac9d3 | 194a00ca113ac9d3 | yes |
| amended_id_map_batch_drift_allowed | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| amended_id_map_entry_drift | 1 | 1 | 2 | 2 | abbfe6b7f3b176b9 | abbfe6b7f3b176b9 | yes |
| amended_identity_drift | 1 | 1 | 2 | 2 | fb98ee645aca5a80 | fb98ee645aca5a80 | yes |
| amended_missing_block | 1 | 1 | 44 | 44 | b8e4556864dac19e | b8e4556864dac19e | yes |
| amended_notes_drift | 1 | 1 | 1 | 1 | 0b1bd867aff91c0a | 0b1bd867aff91c0a | yes |
| amended_partial | 1 | 1 | 2 | 2 | e51e56734f7ebf3f | e51e56734f7ebf3f | yes |
| amended_passes | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| amended_progress_allowed | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| amendment_pair_drift_in_id_map | 1 | 1 | 4 | 4 | 9c31f0ae0d448126 | 9c31f0ae0d448126 | yes |
| archive_byte_drift | 1 | 1 | 1 | 1 | e067c3156947609e | e067c3156947609e | yes |
| archive_checkout_line_endings_accepted | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| archive_single_character_drift | 1 | 1 | 1 | 1 | e067c3156947609e | e067c3156947609e | yes |
| cli_amended_ok | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| cli_bad_source_revision_exits_2 | 2 | 2 | 1 | 1 | 8ed67555244123cf | 8ed67555244123cf | yes |
| cli_extended_ok_with_baseline_file | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| cli_pre_extend_ok | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| cli_tampered_exits_1 | 1 | 1 | 1 | 1 | e2ed2eea547ba174 | e2ed2eea547ba174 | yes |
| cli_unreadable_exits_2 | 2 | 2 | 1 | 1 | 8ed67555244123cf | 8ed67555244123cf | yes |
| engineering_output_file_misplaced | 1 | 1 | 1 | 1 | 8c9b9f7b29503c9f | 8c9b9f7b29503c9f | yes |
| engineering_output_under_research_flagged | 1 | 1 | 1 | 1 | f8d21816f9c388c1 | f8d21816f9c388c1 | yes |
| extended_block_fields | 1 | 1 | 1 | 1 | ad8e49dbe8bb9452 | ad8e49dbe8bb9452 | yes |
| extended_count_mismatch | 1 | 1 | 2 | 2 | 912428604e16e9b1 | 912428604e16e9b1 | yes |
| extended_digest_mismatch | 1 | 1 | 1 | 1 | 7e051fc4d7fde6cb | 7e051fc4d7fde6cb | yes |
| extended_passes | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| extended_round6_identity_drift | 1 | 1 | 2 | 2 | 194a00ca113ac9d3 | 194a00ca113ac9d3 | yes |
| extended_round6_progress_allowed | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| extended_tampered_historical_record | 1 | 1 | 1 | 1 | e2ed2eea547ba174 | e2ed2eea547ba174 | yes |
| extended_without_baseline_fails | 1 | 1 | 1 | 1 | 0f6b6d3f768cdad8 | 0f6b6d3f768cdad8 | yes |
| feature_index_row_missing | 1 | 1 | 1 | 1 | 03710da01066e5c2 | 03710da01066e5c2 | yes |
| feature_index_row_name_drift | 1 | 1 | 1 | 1 | d7b65d6052061e88 | d7b65d6052061e88 | yes |
| freeze_sha_crlf_checkout_accepted | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| freeze_sha_mismatch | 1 | 1 | 1 | 1 | 43b8ce47904baa99 | 43b8ce47904baa99 | yes |
| id_map_bijection_passes | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| id_map_differs_from_proposal_order | 1 | 1 | 4 | 4 | 7acea50dab331e69 | 7acea50dab331e69 | yes |
| id_map_duplicate_mg | 1 | 1 | 5 | 5 | 764c8384ee7aaccc | 764c8384ee7aaccc | yes |
| id_map_missing_r6 | 1 | 1 | 5 | 5 | 57ad63467ffe6b2f | 57ad63467ffe6b2f | yes |
| manifest_header | 1 | 1 | 1 | 1 | 0c0e61cbc8e17e87 | 0c0e61cbc8e17e87 | yes |
| manifest_identity_drift | 1 | 1 | 1 | 1 | aa28af00246d12b0 | aa28af00246d12b0 | yes |
| manifest_notes_differ_from_id_map | 1 | 1 | 2 | 2 | 29724d26512684a8 | 29724d26512684a8 | yes |
| manifest_record_not_pending | 1 | 1 | 1 | 1 | de4dfe22eba11ee6 | de4dfe22eba11ee6 | yes |
| new_proposal_feature_without_mg_id | 1 | 1 | 11 | 11 | 3502cf807af1e56f | 3502cf807af1e56f | yes |
| paths_clean | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| plan_render_uses_frozen_id_map_not_mg_order | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| pre_extend_passes | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| pre_extend_with_round6_block_fails | 1 | 1 | 186 | 186 | 99256ccd69030da7 | 99256ccd69030da7 | yes |
| pre_extend_without_round5_fails | 1 | 1 | 1 | 1 | 5b8f209f625a9693 | 5b8f209f625a9693 | yes |
| retired_path_flagged | 1 | 1 | 1 | 1 | 07fe780c153d48a5 | 07fe780c153d48a5 | yes |
| retired_rule_text_allowed | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| round5_entry_in_active_plan | 1 | 1 | 4 | 4 | 5f7d9007a5bcb7ca | 5f7d9007a5bcb7ca | yes |
| round6_id_duplicated | 1 | 1 | 3 | 3 | a4d68ae0ba416a9f | a4d68ae0ba416a9f | yes |
| round6_id_missing_from_active_plan | 1 | 1 | 2 | 2 | 8327064a9699d43f | 8327064a9699d43f | yes |
| round6_plan_stale_against_proposal | 1 | 1 | 1 | 1 | 7e47d2dc8fb44809 | 7e47d2dc8fb44809 | yes |
| wrong_active_plan_path_flagged | 1 | 1 | 2 | 2 | fbe026088246ef1d | fbe026088246ef1d | yes |

Equal: 60 of 60 cases.

## Full defect lines

### current-tree

old:
```
```
new:
```
```

### active_entry_drift

old:
```
MG-700 plan: active entry differs from docs/lab/engineering/rounds/round6/round6-plan.md
MG-700 scope: manifest value differs from plan
```
new:
```
MG-700 plan: active entry differs from docs/lab/engineering/rounds/round6/round6-plan.md
MG-700 scope: manifest value differs from plan
```

### amend_manifest_header_and_drift

old:
```
amendment manifest new_count: 7, expected 8
```
new:
```
amendment manifest new_count: 7, expected 8
```

### amend_manifest_header_and_drift_2

old:
```
MG-833 name: amendment manifest value differs from plan
```
new:
```
MG-833 name: amendment manifest value differs from plan
```

### amend_manifest_missing

old:
```
amendment manifest docs/lab/engineering/rounds/round6/ledger-amend-rp178.json not given
```
new:
```
amendment manifest docs/lab/engineering/rounds/round6/ledger-amend-rp178.json not given
```

### amended_entry_drift_against_round6_plan

old:
```
MG-832 plan: active entry differs from docs/lab/engineering/rounds/round6/round6-plan.md
MG-832 scope: amendment manifest value differs from plan
```
new:
```
MG-832 plan: active entry differs from docs/lab/engineering/rounds/round6/round6-plan.md
MG-832 scope: amendment manifest value differs from plan
```

### amended_frozen_record_tampered

old:
```
MG-700 slug: ledger value differs from manifest
MG-700 slug: ledger value differs from plan
```
new:
```
MG-700 slug: ledger value differs from manifest
MG-700 slug: ledger value differs from plan
```

### amended_id_map_batch_drift_allowed

old:
```
```
new:
```
```

### amended_id_map_entry_drift

old:
```
id map: amended entry R6-255 differs from the proposal (name or proposal-only keys)
MG-831 notes: amendment manifest notes differ from the id map
```
new:
```
id map: amended entry R6-255 differs from the proposal (name or proposal-only keys)
MG-831 notes: amendment manifest notes differ from the id map
```

### amended_identity_drift

old:
```
MG-830 scope: ledger value differs from manifest
MG-830 scope: ledger value differs from plan
```
new:
```
MG-830 scope: ledger value differs from manifest
MG-830 scope: ledger value differs from plan
```

### amended_missing_block

old:
```
round6_amendments: MG-828..MG-869 present but no amendment is recorded (`ledger.py amend-round6`), got None
MG-828 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-829 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-830 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-831 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-832 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-833 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-834 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-835 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-836 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-837 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-838 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-839 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-840 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-841 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-842 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-843 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-844 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-845 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-846 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-847 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-848 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-849 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-850 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-851 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-852 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-853 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-854 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-855 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-856 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-857 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-858 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-859 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-860 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-861 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-862 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-863 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-864 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-865 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-866 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-867 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-868 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-869 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
ledger (round6 amended) count: 869 records, expected 827
```
new:
```
round6_amendments: MG-828..MG-869 present but no amendment is recorded (`ledger.py amend-round6`), got None
MG-828 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-829 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-830 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-831 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-832 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-833 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-834 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-835 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-836 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-837 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-838 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-839 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-840 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-841 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-842 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-843 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-844 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-845 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-846 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-847 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-848 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-849 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-850 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-851 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-852 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-853 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-854 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-855 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-856 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-857 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-858 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-859 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-860 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-861 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-862 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-863 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-864 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-865 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-866 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-867 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-868 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
MG-869 id: unexpected in ledger (round6 amended) (expected MG-001..MG-827)
ledger (round6 amended) count: 869 records, expected 827
```

### amended_notes_drift

old:
```
MG-831 notes: ledger value differs from manifest
```
new:
```
MG-831 notes: ledger value differs from manifest
```

### amended_partial

old:
```
MG-869 id: missing from ledger (round6 amended)
ledger (round6 amended) count: 868 records, expected 869
```
new:
```
MG-869 id: missing from ledger (round6 amended)
ledger (round6 amended) count: 868 records, expected 869
```

### amended_passes

old:
```
```
new:
```
```

### amended_progress_allowed

old:
```
```
new:
```
```

### amendment_pair_drift_in_id_map

old:
```
id map: amended R6-252 maps to MG-829, expected MG-828 (round6_bootstrap.AMENDMENTS)
id map: amended R6-253 maps to MG-828, expected MG-829 (round6_bootstrap.AMENDMENTS)
MG-828 notes: amendment manifest notes differ from the id map
MG-829 notes: amendment manifest notes differ from the id map
```
new:
```
id map: amended R6-252 maps to MG-829, expected MG-828 (round6_bootstrap.AMENDMENTS)
id map: amended R6-253 maps to MG-828, expected MG-829 (round6_bootstrap.AMENDMENTS)
MG-828 notes: amendment manifest notes differ from the id map
MG-829 notes: amendment manifest notes differ from the id map
```

### archive_byte_drift

old:
```
archive docs/lab/engineering/rounds/archive/autocreator-round5.md differs from autocreator.md at c74d5ff (must be byte-identical)
```
new:
```
archive docs/lab/engineering/rounds/archive/autocreator-round5.md differs from autocreator.md at c74d5ff (must be byte-identical)
```

### archive_checkout_line_endings_accepted

old:
```
```
new:
```
```

### archive_single_character_drift

old:
```
archive docs/lab/engineering/rounds/archive/autocreator-round5.md differs from autocreator.md at c74d5ff (must be byte-identical)
```
new:
```
archive docs/lab/engineering/rounds/archive/autocreator-round5.md differs from autocreator.md at c74d5ff (must be byte-identical)
```

### cli_amended_ok

old:
```
```
new:
```
```

### cli_bad_source_revision_exits_2

old:
```
<input error>
```
new:
```
<input error>
```

### cli_extended_ok_with_baseline_file

old:
```
```
new:
```
```

### cli_pre_extend_ok

old:
```
```
new:
```
```

### cli_tampered_exits_1

old:
```
MG-020 name: identity field changed since baseline 0d97f34
```
new:
```
MG-020 name: identity field changed since baseline 0d97f34
```

### cli_unreadable_exits_2

old:
```
<input error>
```
new:
```
<input error>
```

### engineering_output_file_misplaced

old:
```
path: engineering output docs/lab/round6/id-map.json is under docs/lab/round6/
```
new:
```
path: engineering output docs/lab/round6/id-map.json is under docs/lab/round6/
```

### engineering_output_under_research_flagged

old:
```
path: docs/lab/engineering/rounds/round6/round6-plan.md:1619 places an engineering output under research: docs/lab/round6/evidence-build.json
```
new:
```
path: docs/lab/engineering/rounds/round6/round6-plan.md:1619 places an engineering output under research: docs/lab/round6/evidence-build.json
```

### extended_block_fields

old:
```
round6 historical_plan: 'autocreator.md', expected 'docs/lab/engineering/rounds/archive/autocreator-round5.md'
```
new:
```
round6 historical_plan: 'autocreator.md', expected 'docs/lab/engineering/rounds/archive/autocreator-round5.md'
```

### extended_count_mismatch

old:
```
MG-827 id: missing from ledger (round6 declared)
ledger (round6 declared) count: 826 records, expected 827
```
new:
```
MG-827 id: missing from ledger (round6 declared)
ledger (round6 declared) count: 826 records, expected 827
```

### extended_digest_mismatch

old:
```
round6 baseline_records_sha256: does not match the first 643 records of the baseline ledger at 0d97f34fe7
```
new:
```
round6 baseline_records_sha256: does not match the first 643 records of the baseline ledger at 0d97f34fe7
```

### extended_passes

old:
```
```
new:
```
```

### extended_round6_identity_drift

old:
```
MG-700 slug: ledger value differs from manifest
MG-700 slug: ledger value differs from plan
```
new:
```
MG-700 slug: ledger value differs from manifest
MG-700 slug: ledger value differs from plan
```

### extended_round6_progress_allowed

old:
```
```
new:
```
```

### extended_tampered_historical_record

old:
```
MG-020 name: identity field changed since baseline 0d97f34
```
new:
```
MG-020 name: identity field changed since baseline 0d97f34
```

### extended_without_baseline_fails

old:
```
round6 baseline: the ledger at round6.baseline_revision is unavailable; prior records cannot be compared
```
new:
```
round6 baseline: the ledger at round6.baseline_revision is unavailable; prior records cannot be compared
```

### feature_index_row_missing

old:
```
MG-700 index: 0 row(s) in the active plan's feature index (expected 1)
```
new:
```
MG-700 index: 0 row(s) in the active plan's feature index (expected 1)
```

### feature_index_row_name_drift

old:
```
MG-700 index: row name differs from the entry heading
```
new:
```
MG-700 index: row name differs from the entry heading
```

### freeze_sha_crlf_checkout_accepted

old:
```
```
new:
```
```

### freeze_sha_mismatch

old:
```
id map experiments_r6_sha256 '8e5132c007b0a541004fce61a6f31f6668455479dbcd11cd83254aae7982a4c1' is not the sha256 of docs/lab/round6/experiments-r6.md (33476995b4e13b2a2786217ba7be5076d0044583ab4445440358d06e6192dc21); the preregistration freeze reference does not match
```
new:
```
id map experiments_r6_sha256 '8e5132c007b0a541004fce61a6f31f6668455479dbcd11cd83254aae7982a4c1' is not the sha256 of docs/lab/round6/experiments-r6.md (33476995b4e13b2a2786217ba7be5076d0044583ab4445440358d06e6192dc21); the preregistration freeze reference does not match
```

### id_map_bijection_passes

old:
```
```
new:
```
```

### id_map_differs_from_proposal_order

old:
```
docs/lab/engineering/rounds/round6/round6-plan.md differs from a fresh render of docs/lab/round6/ledger-proposal.json (frozen id map plus the amendment pairs); the frozen entries are never regenerated, amended entries come from `python -I scripts/round6_bootstrap.py amend-apply`
id map: 2 R6 id(s) map differently from the frozen extend mapping (R6 id notes of docs/lab/engineering/rounds/round6/ledger-append.json), first R6-025: MG-655 vs MG-654
MG-654 notes: manifest notes differ from the id map
MG-655 notes: manifest notes differ from the id map
```
new:
```
docs/lab/engineering/rounds/round6/round6-plan.md differs from a fresh render of docs/lab/round6/ledger-proposal.json (frozen id map plus the amendment pairs); the frozen entries are never regenerated, amended entries come from `python -I scripts/round6_bootstrap.py amend-apply`
id map: 2 R6 id(s) map differently from the frozen extend mapping (R6 id notes of docs/lab/engineering/rounds/round6/ledger-append.json), first R6-025: MG-655 vs MG-654
MG-654 notes: manifest notes differ from the id map
MG-655 notes: manifest notes differ from the id map
```

### id_map_duplicate_mg

old:
```
proposal: frozen id map: MG ids are not MG-644..MG-827 once each (184 entries)
id map: MG id MG-648 appears 2 times
id map: 1 R6 id(s) map differently from the frozen extend mapping (R6 id notes of docs/lab/engineering/rounds/round6/ledger-append.json), first R6-245: MG-648 vs MG-649
MG-648 notes: manifest notes differ from the id map
MG-649 notes: manifest notes differ from the id map
```
new:
```
proposal: frozen id map: MG ids are not MG-644..MG-827 once each (184 entries)
id map: MG id MG-648 appears 2 times
id map: 1 R6 id(s) map differently from the frozen extend mapping (R6 id notes of docs/lab/engineering/rounds/round6/ledger-append.json), first R6-245: MG-648 vs MG-649
MG-648 notes: manifest notes differ from the id map
MG-649 notes: manifest notes differ from the id map
```

### id_map_missing_r6

old:
```
proposal: frozen id map: MG ids are not MG-644..MG-827 once each (183 entries)
proposal: proposal R6 id R6-249 has no MG id (neither in the frozen id map nor in an applied amendment)
id map: proposal R6 id R6-249 missing
id map: 1 R6 id(s) map differently from the frozen extend mapping (R6 id notes of docs/lab/engineering/rounds/round6/ledger-append.json), first R6-249: None vs MG-651
MG-651 notes: manifest notes differ from the id map
```
new:
```
proposal: frozen id map: MG ids are not MG-644..MG-827 once each (183 entries)
proposal: proposal R6 id R6-249 has no MG id (neither in the frozen id map nor in an applied amendment)
id map: proposal R6 id R6-249 missing
id map: 1 R6 id(s) map differently from the frozen extend mapping (R6 id notes of docs/lab/engineering/rounds/round6/ledger-append.json), first R6-249: None vs MG-651
MG-651 notes: manifest notes differ from the id map
```

### manifest_header

old:
```
manifest new_count: 183, expected 184
```
new:
```
manifest new_count: 183, expected 184
```

### manifest_identity_drift

old:
```
MG-650 scope: manifest value differs from plan
```
new:
```
MG-650 scope: manifest value differs from plan
```

### manifest_notes_differ_from_id_map

old:
```
id map: 1 R6 id(s) map differently from the frozen extend mapping (R6 id notes of docs/lab/engineering/rounds/round6/ledger-append.json), first R6-999: None vs MG-650
MG-650 notes: manifest notes differ from the id map
```
new:
```
id map: 1 R6 id(s) map differently from the frozen extend mapping (R6 id notes of docs/lab/engineering/rounds/round6/ledger-append.json), first R6-999: None vs MG-650
MG-650 notes: manifest notes differ from the id map
```

### manifest_record_not_pending

old:
```
MG-650 manifest: state 'pass' with evidence/checks, expected pending with none
```
new:
```
MG-650 manifest: state 'pass' with evidence/checks, expected pending with none
```

### new_proposal_feature_without_mg_id

old:
```
MG-870 id: missing from plans
plans count: 869 records, expected 870
docs/lab/engineering/rounds/round6/round6-plan.md: 226 entries, expected 227
docs/lab/engineering/rounds/round6/round6-plan.md differs from a fresh render of docs/lab/round6/ledger-proposal.json (frozen id map plus the amendment pairs); the frozen entries are never regenerated, amended entries come from `python -I scripts/round6_bootstrap.py amend-apply`
id map count: 226, expected 227
id map: proposal R6 id R6-299 missing
id map: amended R6-299 maps to None, expected MG-870 (round6_bootstrap.AMENDMENTS)
amendment manifest cpptools new_count: 34, expected 35
amendment manifest cpptools cumulative_count: 869, expected 870
MG-870 id: missing from amendment manifest cpptools
amendment manifest cpptools count: 34 records, expected 35
```
new:
```
MG-870 id: missing from plans
plans count: 869 records, expected 870
docs/lab/engineering/rounds/round6/round6-plan.md: 226 entries, expected 227
docs/lab/engineering/rounds/round6/round6-plan.md differs from a fresh render of docs/lab/round6/ledger-proposal.json (frozen id map plus the amendment pairs); the frozen entries are never regenerated, amended entries come from `python -I scripts/round6_bootstrap.py amend-apply`
id map count: 226, expected 227
id map: proposal R6 id R6-299 missing
id map: amended R6-299 maps to None, expected MG-870 (round6_bootstrap.AMENDMENTS)
amendment manifest cpptools new_count: 34, expected 35
amendment manifest cpptools cumulative_count: 869, expected 870
MG-870 id: missing from amendment manifest cpptools
amendment manifest cpptools count: 34 records, expected 35
```

### paths_clean

old:
```
```
new:
```
```

### plan_render_uses_frozen_id_map_not_mg_order

old:
```
```
new:
```
```

### pre_extend_passes

old:
```
```
new:
```
```

### pre_extend_with_round6_block_fails

old:
```
MG-644 id: missing from ledger (round6 declared)
MG-645 id: missing from ledger (round6 declared)
MG-646 id: missing from ledger (round6 declared)
MG-647 id: missing from ledger (round6 declared)
MG-648 id: missing from ledger (round6 declared)
MG-649 id: missing from ledger (round6 declared)
MG-650 id: missing from ledger (round6 declared)
MG-651 id: missing from ledger (round6 declared)
MG-652 id: missing from ledger (round6 declared)
MG-653 id: missing from ledger (round6 declared)
MG-654 id: missing from ledger (round6 declared)
MG-655 id: missing from ledger (round6 declared)
MG-656 id: missing from ledger (round6 declared)
MG-657 id: missing from ledger (round6 declared)
MG-658 id: missing from ledger (round6 declared)
MG-659 id: missing from ledger (round6 declared)
MG-660 id: missing from ledger (round6 declared)
MG-661 id: missing from ledger (round6 declared)
MG-662 id: missing from ledger (round6 declared)
MG-663 id: missing from ledger (round6 declared)
MG-664 id: missing from ledger (round6 declared)
MG-665 id: missing from ledger (round6 declared)
MG-666 id: missing from ledger (round6 declared)
MG-667 id: missing from ledger (round6 declared)
MG-668 id: missing from ledger (round6 declared)
MG-669 id: missing from ledger (round6 declared)
MG-670 id: missing from ledger (round6 declared)
MG-671 id: missing from ledger (round6 declared)
MG-672 id: missing from ledger (round6 declared)
MG-673 id: missing from ledger (round6 declared)
MG-674 id: missing from ledger (round6 declared)
MG-675 id: missing from ledger (round6 declared)
MG-676 id: missing from ledger (round6 declared)
MG-677 id: missing from ledger (round6 declared)
MG-678 id: missing from ledger (round6 declared)
MG-679 id: missing from ledger (round6 declared)
MG-680 id: missing from ledger (round6 declared)
MG-681 id: missing from ledger (round6 declared)
MG-682 id: missing from ledger (round6 declared)
MG-683 id: missing from ledger (round6 declared)
MG-684 id: missing from ledger (round6 declared)
MG-685 id: missing from ledger (round6 declared)
MG-686 id: missing from ledger (round6 declared)
MG-687 id: missing from ledger (round6 declared)
MG-688 id: missing from ledger (round6 declared)
MG-689 id: missing from ledger (round6 declared)
MG-690 id: missing from ledger (round6 declared)
MG-691 id: missing from ledger (round6 declared)
MG-692 id: missing from ledger (round6 declared)
MG-693 id: missing from ledger (round6 declared)
MG-694 id: missing from ledger (round6 declared)
MG-695 id: missing from ledger (round6 declared)
MG-696 id: missing from ledger (round6 declared)
MG-697 id: missing from ledger (round6 declared)
MG-698 id: missing from ledger (round6 declared)
MG-699 id: missing from ledger (round6 declared)
MG-700 id: missing from ledger (round6 declared)
MG-701 id: missing from ledger (round6 declared)
MG-702 id: missing from ledger (round6 declared)
MG-703 id: missing from ledger (round6 declared)
MG-704 id: missing from ledger (round6 declared)
MG-705 id: missing from ledger (round6 declared)
MG-706 id: missing from ledger (round6 declared)
MG-707 id: missing from ledger (round6 declared)
MG-708 id: missing from ledger (round6 declared)
MG-709 id: missing from ledger (round6 declared)
MG-710 id: missing from ledger (round6 declared)
MG-711 id: missing from ledger (round6 declared)
MG-712 id: missing from ledger (round6 declared)
MG-713 id: missing from ledger (round6 declared)
MG-714 id: missing from ledger (round6 declared)
MG-715 id: missing from ledger (round6 declared)
MG-716 id: missing from ledger (round6 declared)
MG-717 id: missing from ledger (round6 declared)
MG-718 id: missing from ledger (round6 declared)
MG-719 id: missing from ledger (round6 declared)
MG-720 id: missing from ledger (round6 declared)
MG-721 id: missing from ledger (round6 declared)
MG-722 id: missing from ledger (round6 declared)
MG-723 id: missing from ledger (round6 declared)
MG-724 id: missing from ledger (round6 declared)
MG-725 id: missing from ledger (round6 declared)
MG-726 id: missing from ledger (round6 declared)
MG-727 id: missing from ledger (round6 declared)
MG-728 id: missing from ledger (round6 declared)
MG-729 id: missing from ledger (round6 declared)
MG-730 id: missing from ledger (round6 declared)
MG-731 id: missing from ledger (round6 declared)
MG-732 id: missing from ledger (round6 declared)
MG-733 id: missing from ledger (round6 declared)
MG-734 id: missing from ledger (round6 declared)
MG-735 id: missing from ledger (round6 declared)
MG-736 id: missing from ledger (round6 declared)
MG-737 id: missing from ledger (round6 declared)
MG-738 id: missing from ledger (round6 declared)
MG-739 id: missing from ledger (round6 declared)
MG-740 id: missing from ledger (round6 declared)
MG-741 id: missing from ledger (round6 declared)
MG-742 id: missing from ledger (round6 declared)
MG-743 id: missing from ledger (round6 declared)
MG-744 id: missing from ledger (round6 declared)
MG-745 id: missing from ledger (round6 declared)
MG-746 id: missing from ledger (round6 declared)
MG-747 id: missing from ledger (round6 declared)
MG-748 id: missing from ledger (round6 declared)
MG-749 id: missing from ledger (round6 declared)
MG-750 id: missing from ledger (round6 declared)
MG-751 id: missing from ledger (round6 declared)
MG-752 id: missing from ledger (round6 declared)
MG-753 id: missing from ledger (round6 declared)
MG-754 id: missing from ledger (round6 declared)
MG-755 id: missing from ledger (round6 declared)
MG-756 id: missing from ledger (round6 declared)
MG-757 id: missing from ledger (round6 declared)
MG-758 id: missing from ledger (round6 declared)
MG-759 id: missing from ledger (round6 declared)
MG-760 id: missing from ledger (round6 declared)
MG-761 id: missing from ledger (round6 declared)
MG-762 id: missing from ledger (round6 declared)
MG-763 id: missing from ledger (round6 declared)
MG-764 id: missing from ledger (round6 declared)
MG-765 id: missing from ledger (round6 declared)
MG-766 id: missing from ledger (round6 declared)
MG-767 id: missing from ledger (round6 declared)
MG-768 id: missing from ledger (round6 declared)
MG-769 id: missing from ledger (round6 declared)
MG-770 id: missing from ledger (round6 declared)
MG-771 id: missing from ledger (round6 declared)
MG-772 id: missing from ledger (round6 declared)
MG-773 id: missing from ledger (round6 declared)
MG-774 id: missing from ledger (round6 declared)
MG-775 id: missing from ledger (round6 declared)
MG-776 id: missing from ledger (round6 declared)
MG-777 id: missing from ledger (round6 declared)
MG-778 id: missing from ledger (round6 declared)
MG-779 id: missing from ledger (round6 declared)
MG-780 id: missing from ledger (round6 declared)
MG-781 id: missing from ledger (round6 declared)
MG-782 id: missing from ledger (round6 declared)
MG-783 id: missing from ledger (round6 declared)
MG-784 id: missing from ledger (round6 declared)
MG-785 id: missing from ledger (round6 declared)
MG-786 id: missing from ledger (round6 declared)
MG-787 id: missing from ledger (round6 declared)
MG-788 id: missing from ledger (round6 declared)
MG-789 id: missing from ledger (round6 declared)
MG-790 id: missing from ledger (round6 declared)
MG-791 id: missing from ledger (round6 declared)
MG-792 id: missing from ledger (round6 declared)
MG-793 id: missing from ledger (round6 declared)
MG-794 id: missing from ledger (round6 declared)
MG-795 id: missing from ledger (round6 declared)
MG-796 id: missing from ledger (round6 declared)
MG-797 id: missing from ledger (round6 declared)
MG-798 id: missing from ledger (round6 declared)
MG-799 id: missing from ledger (round6 declared)
MG-800 id: missing from ledger (round6 declared)
MG-801 id: missing from ledger (round6 declared)
MG-802 id: missing from ledger (round6 declared)
MG-803 id: missing from ledger (round6 declared)
MG-804 id: missing from ledger (round6 declared)
MG-805 id: missing from ledger (round6 declared)
MG-806 id: missing from ledger (round6 declared)
MG-807 id: missing from ledger (round6 declared)
MG-808 id: missing from ledger (round6 declared)
MG-809 id: missing from ledger (round6 declared)
MG-810 id: missing from ledger (round6 declared)
MG-811 id: missing from ledger (round6 declared)
MG-812 id: missing from ledger (round6 declared)
MG-813 id: missing from ledger (round6 declared)
MG-814 id: missing from ledger (round6 declared)
MG-815 id: missing from ledger (round6 declared)
MG-816 id: missing from ledger (round6 declared)
MG-817 id: missing from ledger (round6 declared)
MG-818 id: missing from ledger (round6 declared)
MG-819 id: missing from ledger (round6 declared)
MG-820 id: missing from ledger (round6 declared)
MG-821 id: missing from ledger (round6 declared)
MG-822 id: missing from ledger (round6 declared)
MG-823 id: missing from ledger (round6 declared)
MG-824 id: missing from ledger (round6 declared)
MG-825 id: missing from ledger (round6 declared)
MG-826 id: missing from ledger (round6 declared)
MG-827 id: missing from ledger (round6 declared)
ledger (round6 declared) count: 643 records, expected 827
round6 baseline: the ledger at round6.baseline_revision is unavailable; prior records cannot be compared
```
new:
```
MG-644 id: missing from ledger (round6 declared)
MG-645 id: missing from ledger (round6 declared)
MG-646 id: missing from ledger (round6 declared)
MG-647 id: missing from ledger (round6 declared)
MG-648 id: missing from ledger (round6 declared)
MG-649 id: missing from ledger (round6 declared)
MG-650 id: missing from ledger (round6 declared)
MG-651 id: missing from ledger (round6 declared)
MG-652 id: missing from ledger (round6 declared)
MG-653 id: missing from ledger (round6 declared)
MG-654 id: missing from ledger (round6 declared)
MG-655 id: missing from ledger (round6 declared)
MG-656 id: missing from ledger (round6 declared)
MG-657 id: missing from ledger (round6 declared)
MG-658 id: missing from ledger (round6 declared)
MG-659 id: missing from ledger (round6 declared)
MG-660 id: missing from ledger (round6 declared)
MG-661 id: missing from ledger (round6 declared)
MG-662 id: missing from ledger (round6 declared)
MG-663 id: missing from ledger (round6 declared)
MG-664 id: missing from ledger (round6 declared)
MG-665 id: missing from ledger (round6 declared)
MG-666 id: missing from ledger (round6 declared)
MG-667 id: missing from ledger (round6 declared)
MG-668 id: missing from ledger (round6 declared)
MG-669 id: missing from ledger (round6 declared)
MG-670 id: missing from ledger (round6 declared)
MG-671 id: missing from ledger (round6 declared)
MG-672 id: missing from ledger (round6 declared)
MG-673 id: missing from ledger (round6 declared)
MG-674 id: missing from ledger (round6 declared)
MG-675 id: missing from ledger (round6 declared)
MG-676 id: missing from ledger (round6 declared)
MG-677 id: missing from ledger (round6 declared)
MG-678 id: missing from ledger (round6 declared)
MG-679 id: missing from ledger (round6 declared)
MG-680 id: missing from ledger (round6 declared)
MG-681 id: missing from ledger (round6 declared)
MG-682 id: missing from ledger (round6 declared)
MG-683 id: missing from ledger (round6 declared)
MG-684 id: missing from ledger (round6 declared)
MG-685 id: missing from ledger (round6 declared)
MG-686 id: missing from ledger (round6 declared)
MG-687 id: missing from ledger (round6 declared)
MG-688 id: missing from ledger (round6 declared)
MG-689 id: missing from ledger (round6 declared)
MG-690 id: missing from ledger (round6 declared)
MG-691 id: missing from ledger (round6 declared)
MG-692 id: missing from ledger (round6 declared)
MG-693 id: missing from ledger (round6 declared)
MG-694 id: missing from ledger (round6 declared)
MG-695 id: missing from ledger (round6 declared)
MG-696 id: missing from ledger (round6 declared)
MG-697 id: missing from ledger (round6 declared)
MG-698 id: missing from ledger (round6 declared)
MG-699 id: missing from ledger (round6 declared)
MG-700 id: missing from ledger (round6 declared)
MG-701 id: missing from ledger (round6 declared)
MG-702 id: missing from ledger (round6 declared)
MG-703 id: missing from ledger (round6 declared)
MG-704 id: missing from ledger (round6 declared)
MG-705 id: missing from ledger (round6 declared)
MG-706 id: missing from ledger (round6 declared)
MG-707 id: missing from ledger (round6 declared)
MG-708 id: missing from ledger (round6 declared)
MG-709 id: missing from ledger (round6 declared)
MG-710 id: missing from ledger (round6 declared)
MG-711 id: missing from ledger (round6 declared)
MG-712 id: missing from ledger (round6 declared)
MG-713 id: missing from ledger (round6 declared)
MG-714 id: missing from ledger (round6 declared)
MG-715 id: missing from ledger (round6 declared)
MG-716 id: missing from ledger (round6 declared)
MG-717 id: missing from ledger (round6 declared)
MG-718 id: missing from ledger (round6 declared)
MG-719 id: missing from ledger (round6 declared)
MG-720 id: missing from ledger (round6 declared)
MG-721 id: missing from ledger (round6 declared)
MG-722 id: missing from ledger (round6 declared)
MG-723 id: missing from ledger (round6 declared)
MG-724 id: missing from ledger (round6 declared)
MG-725 id: missing from ledger (round6 declared)
MG-726 id: missing from ledger (round6 declared)
MG-727 id: missing from ledger (round6 declared)
MG-728 id: missing from ledger (round6 declared)
MG-729 id: missing from ledger (round6 declared)
MG-730 id: missing from ledger (round6 declared)
MG-731 id: missing from ledger (round6 declared)
MG-732 id: missing from ledger (round6 declared)
MG-733 id: missing from ledger (round6 declared)
MG-734 id: missing from ledger (round6 declared)
MG-735 id: missing from ledger (round6 declared)
MG-736 id: missing from ledger (round6 declared)
MG-737 id: missing from ledger (round6 declared)
MG-738 id: missing from ledger (round6 declared)
MG-739 id: missing from ledger (round6 declared)
MG-740 id: missing from ledger (round6 declared)
MG-741 id: missing from ledger (round6 declared)
MG-742 id: missing from ledger (round6 declared)
MG-743 id: missing from ledger (round6 declared)
MG-744 id: missing from ledger (round6 declared)
MG-745 id: missing from ledger (round6 declared)
MG-746 id: missing from ledger (round6 declared)
MG-747 id: missing from ledger (round6 declared)
MG-748 id: missing from ledger (round6 declared)
MG-749 id: missing from ledger (round6 declared)
MG-750 id: missing from ledger (round6 declared)
MG-751 id: missing from ledger (round6 declared)
MG-752 id: missing from ledger (round6 declared)
MG-753 id: missing from ledger (round6 declared)
MG-754 id: missing from ledger (round6 declared)
MG-755 id: missing from ledger (round6 declared)
MG-756 id: missing from ledger (round6 declared)
MG-757 id: missing from ledger (round6 declared)
MG-758 id: missing from ledger (round6 declared)
MG-759 id: missing from ledger (round6 declared)
MG-760 id: missing from ledger (round6 declared)
MG-761 id: missing from ledger (round6 declared)
MG-762 id: missing from ledger (round6 declared)
MG-763 id: missing from ledger (round6 declared)
MG-764 id: missing from ledger (round6 declared)
MG-765 id: missing from ledger (round6 declared)
MG-766 id: missing from ledger (round6 declared)
MG-767 id: missing from ledger (round6 declared)
MG-768 id: missing from ledger (round6 declared)
MG-769 id: missing from ledger (round6 declared)
MG-770 id: missing from ledger (round6 declared)
MG-771 id: missing from ledger (round6 declared)
MG-772 id: missing from ledger (round6 declared)
MG-773 id: missing from ledger (round6 declared)
MG-774 id: missing from ledger (round6 declared)
MG-775 id: missing from ledger (round6 declared)
MG-776 id: missing from ledger (round6 declared)
MG-777 id: missing from ledger (round6 declared)
MG-778 id: missing from ledger (round6 declared)
MG-779 id: missing from ledger (round6 declared)
MG-780 id: missing from ledger (round6 declared)
MG-781 id: missing from ledger (round6 declared)
MG-782 id: missing from ledger (round6 declared)
MG-783 id: missing from ledger (round6 declared)
MG-784 id: missing from ledger (round6 declared)
MG-785 id: missing from ledger (round6 declared)
MG-786 id: missing from ledger (round6 declared)
MG-787 id: missing from ledger (round6 declared)
MG-788 id: missing from ledger (round6 declared)
MG-789 id: missing from ledger (round6 declared)
MG-790 id: missing from ledger (round6 declared)
MG-791 id: missing from ledger (round6 declared)
MG-792 id: missing from ledger (round6 declared)
MG-793 id: missing from ledger (round6 declared)
MG-794 id: missing from ledger (round6 declared)
MG-795 id: missing from ledger (round6 declared)
MG-796 id: missing from ledger (round6 declared)
MG-797 id: missing from ledger (round6 declared)
MG-798 id: missing from ledger (round6 declared)
MG-799 id: missing from ledger (round6 declared)
MG-800 id: missing from ledger (round6 declared)
MG-801 id: missing from ledger (round6 declared)
MG-802 id: missing from ledger (round6 declared)
MG-803 id: missing from ledger (round6 declared)
MG-804 id: missing from ledger (round6 declared)
MG-805 id: missing from ledger (round6 declared)
MG-806 id: missing from ledger (round6 declared)
MG-807 id: missing from ledger (round6 declared)
MG-808 id: missing from ledger (round6 declared)
MG-809 id: missing from ledger (round6 declared)
MG-810 id: missing from ledger (round6 declared)
MG-811 id: missing from ledger (round6 declared)
MG-812 id: missing from ledger (round6 declared)
MG-813 id: missing from ledger (round6 declared)
MG-814 id: missing from ledger (round6 declared)
MG-815 id: missing from ledger (round6 declared)
MG-816 id: missing from ledger (round6 declared)
MG-817 id: missing from ledger (round6 declared)
MG-818 id: missing from ledger (round6 declared)
MG-819 id: missing from ledger (round6 declared)
MG-820 id: missing from ledger (round6 declared)
MG-821 id: missing from ledger (round6 declared)
MG-822 id: missing from ledger (round6 declared)
MG-823 id: missing from ledger (round6 declared)
MG-824 id: missing from ledger (round6 declared)
MG-825 id: missing from ledger (round6 declared)
MG-826 id: missing from ledger (round6 declared)
MG-827 id: missing from ledger (round6 declared)
ledger (round6 declared) count: 643 records, expected 827
round6 baseline: the ledger at round6.baseline_revision is unavailable; prior records cannot be compared
```

### pre_extend_without_round5_fails

old:
```
round5: not declared; the Round 6 baseline is the Round 5 ledger (MG-001..MG-643)
```
new:
```
round5: not declared; the Round 6 baseline is the Round 5 ledger (MG-001..MG-643)
```

### retired_path_flagged

old:
```
path: docs/lab/engineering/autocreator.md:1944 names the retired path docs/round6/
```
new:
```
path: docs/lab/engineering/autocreator.md:1944 names the retired path docs/round6/
```

### retired_rule_text_allowed

old:
```
```
new:
```
```

### round5_entry_in_active_plan

old:
```
MG-620 id: duplicate in plans (2 times)
plans count: 870 records, expected 869
MG-620 plan: declared in active, expected range MG-644..MG-869
MG-620 index: 0 row(s) in the active plan's feature index (expected 1)
```
new:
```
MG-620 id: duplicate in plans (2 times)
plans count: 870 records, expected 869
MG-620 plan: declared in active, expected range MG-644..MG-869
MG-620 index: 0 row(s) in the active plan's feature index (expected 1)
```

### round6_id_duplicated

old:
```
MG-700 id: duplicate in plans (2 times)
plans count: 870 records, expected 869
MG-700 phase: manifest value differs from plan
```
new:
```
MG-700 id: duplicate in plans (2 times)
plans count: 870 records, expected 869
MG-700 phase: manifest value differs from plan
```

### round6_id_missing_from_active_plan

old:
```
MG-700 id: missing from plans
plans count: 868 records, expected 869
```
new:
```
MG-700 id: missing from plans
plans count: 868 records, expected 869
```

### round6_plan_stale_against_proposal

old:
```
docs/lab/engineering/rounds/round6/round6-plan.md differs from a fresh render of docs/lab/round6/ledger-proposal.json (frozen id map plus the amendment pairs); the frozen entries are never regenerated, amended entries come from `python -I scripts/round6_bootstrap.py amend-apply`
```
new:
```
docs/lab/engineering/rounds/round6/round6-plan.md differs from a fresh render of docs/lab/round6/ledger-proposal.json (frozen id map plus the amendment pairs); the frozen entries are never regenerated, amended entries come from `python -I scripts/round6_bootstrap.py amend-apply`
```

### wrong_active_plan_path_flagged

old:
```
path: docs/lab/engineering/autocreator.md:1944 names the active plan as 'autocreator.md', expected docs/lab/engineering/autocreator.md
path: docs/lab/engineering/autocreator.md:1944 names the active plan as 'docs/autocreator.md', expected docs/lab/engineering/autocreator.md
```
new:
```
path: docs/lab/engineering/autocreator.md:1944 names the active plan as 'autocreator.md', expected docs/lab/engineering/autocreator.md
path: docs/lab/engineering/autocreator.md:1944 names the active plan as 'docs/autocreator.md', expected docs/lab/engineering/autocreator.md
```

