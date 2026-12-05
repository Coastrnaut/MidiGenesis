# MG-854 (R6-278) parity record

Old: the Python check (`python -I scripts/<file> [args]`). New: `mg_repo_check <subcommand> [args]`. Planted
cases come from `mg_repo_check <subcommand> --plant DIR` (one folder per case of the former harnesses, with its
arguments in args.json; `{case}` is the case folder). Each side runs on its own copy of the case. The protocol
check takes `--root <case copy>` on both sides; the others read their inputs through the case arguments.
Defect lines are every output line (stdout and stderr) except the summary lines, sorted, with case folders
scrubbed to `<case>` and the repository to `<root>`.

| Check | Case | Old exit/defects/digest | New exit/defects/digest | Equal |
|---|---|---|---|---|
| research-register | current-tree | 0/3/39cc5198298394aa | 0/3/39cc5198298394aa | yes |
| research-register | bad_access_date | 1/1/54eca3371970fdf1 | 1/1/54eca3371970fdf1 | yes |
| research-register | bad_category | 1/1/92446208b2611803 | 1/1/92446208b2611803 | yes |
| research-register | bad_id_format | 1/11/1a4fd5c3a971db5c | 1/11/1a4fd5c3a971db5c | yes |
| research-register | bad_verification_level | 1/1/8e15152b4dffe66f | 1/1/8e15152b4dffe66f | yes |
| research-register | beyond_round6_feature_in_informs_rejected | 1/1/c2041fe36a85b518 | 1/1/c2041fe36a85b518 | yes |
| research-register | clearance_claim_in_source | 1/1/8e2f97525bacdbf5 | 1/1/8e2f97525bacdbf5 | yes |
| research-register | duplicate_doi | 1/1/94e61012627cebad | 1/1/94e61012627cebad | yes |
| research-register | duplicate_id | 1/13/6c0b8f5ca6ca0293 | 1/13/6c0b8f5ca6ca0293 | yes |
| research-register | empty_required_field | 1/1/dc3c59c5e68c3f58 | 1/1/dc3c59c5e68c3f58 | yes |
| research-register | feature_references_missing_source | 1/1/a72daf296373814f | 1/1/a72daf296373814f | yes |
| research-register | feature_without_source_or_rationale | 1/1/fb48f3f0a81941a7 | 1/1/fb48f3f0a81941a7 | yes |
| research-register | five_digit_id_rejected | 1/11/7d39bcd47939d68d | 1/11/7d39bcd47939d68d | yes |
| research-register | five_digit_source_id_rejected | 1/13/43bbc9afa17b711b | 1/13/43bbc9afa17b711b | yes |
| research-register | four_digit_id_accepted | 0/3/39cc5198298394aa | 0/3/39cc5198298394aa | yes |
| research-register | four_digit_source_id_accepted | 1/12/a6fa15266c5a83ac | 1/12/a6fa15266c5a83ac | yes |
| research-register | informs_inconsistent_with_map | 1/1/59da1ccc9f55f701 | 1/1/59da1ccc9f55f701 | yes |
| research-register | invalid_json | 2/1/8a380661b1340dee | 2/1/8a380661b1340dee | yes |
| research-register | malformed_doi | 1/1/a5c26f6f4af0c8bd | 1/1/a5c26f6f4af0c8bd | yes |
| research-register | missing_file | 2/1/177de000f49534ff | 2/1/177de000f49534ff | yes |
| research-register | missing_required_field | 1/1/652145f6c2f391ce | 1/1/652145f6c2f391ce | yes |
| research-register | register_markdown_in_sync | 0/3/39cc5198298394aa | 0/3/39cc5198298394aa | yes |
| research-register | register_markdown_missing_feature | 1/1/45441eb0922b239d | 1/1/45441eb0922b239d | yes |
| research-register | register_markdown_missing_source | 1/1/4c4248f8206234cd | 1/1/4c4248f8206234cd | yes |
| research-register | register_markdown_unknown_source | 1/1/eef84498d900115c | 1/1/eef84498d900115c | yes |
| research-register | round3_feature_in_informs_accepted | 0/3/6169a20c22efd936 | 0/3/6169a20c22efd936 | yes |
| research-register | round3_feature_map_without_informs | 1/4/efbc52adaa650e96 | 1/4/efbc52adaa650e96 | yes |
| research-register | round3_informs_without_feature_map_entry | 1/1/27da4875868371d3 | 1/1/27da4875868371d3 | yes |
| research-register | round4_feature_in_informs_accepted | 0/3/6169a20c22efd936 | 0/3/6169a20c22efd936 | yes |
| research-register | round4_informs_without_feature_map_entry | 1/1/ffb0803cf98609ad | 1/1/ffb0803cf98609ad | yes |
| research-register | round6_feature_in_informs_accepted | 0/3/6169a20c22efd936 | 0/3/6169a20c22efd936 | yes |
| research-register | too_few_sources | 1/1/67a1b0f549739d75 | 1/1/67a1b0f549739d75 | yes |
| research-register | uncovered_feature | 1/1/1a2f45db5735581e | 1/1/1a2f45db5735581e | yes |
| research-register | unknown_feature_in_informs | 1/1/cebf1100b171cbd4 | 1/1/cebf1100b171cbd4 | yes |
| research-register | unknown_feature_key | 1/1/6b59cd8e32d2b0d3 | 1/1/6b59cd8e32d2b0d3 | yes |
| research-register | unmodified_copy_passes | 0/3/39cc5198298394aa | 0/3/39cc5198298394aa | yes |
| research-register | url_with_whitespace | 1/1/31dd8bb02bb0f6b8 | 1/1/31dd8bb02bb0f6b8 | yes |
| research-register | url_without_scheme | 1/1/840094122e4a64c5 | 1/1/840094122e4a64c5 | yes |
| research-register | wrong_schema_version | 1/1/12d39cc390ada362 | 1/1/12d39cc390ada362 | yes |
| source-register | current-tree | 0/10/f42b02c8e7b28266 | 0/10/f42b02c8e7b28266 | yes |
| source-register | bad_argument | 2/1/bd88b2f84a39ea5f | 2/1/bd88b2f84a39ea5f | yes |
| source-register | dir_json_format | 1/11/145de691dde2e6f0 | 1/11/145de691dde2e6f0 | yes |
| source-register | dir_legacy_beside | 1/1/91a5a808b8480d39 | 1/1/91a5a808b8480d39 | yes |
| source-register | dir_neg_bad_file | 1/1/fc24d74a10eec6ef | 1/1/fc24d74a10eec6ef | yes |
| source-register | dir_neg_dup_arxiv | 1/1/61bfb5f4c674b7bb | 1/1/61bfb5f4c674b7bb | yes |
| source-register | dir_neg_dup_doi | 1/1/70a084d9af27be83 | 1/1/70a084d9af27be83 | yes |
| source-register | dir_neg_dup_id | 1/2/56d3254f73881858 | 1/2/56d3254f73881858 | yes |
| source-register | dir_neg_no_header | 1/1/4dca65b4e35004a6 | 1/1/4dca65b4e35004a6 | yes |
| source-register | dir_neg_parse | 1/1/e48c7bf5bc52c47d | 1/1/e48c7bf5bc52c47d | yes |
| source-register | dir_pos_clean | 0/0/e3b0c44298fc1c14 | 0/0/e3b0c44298fc1c14 | yes |
| source-register | dir_warn_title | 0/1/0766e01246b256eb | 0/1/0766e01246b256eb | yes |
| source-register | dir_warn_title_strict | 1/1/0766e01246b256eb | 1/1/0766e01246b256eb | yes |
| source-register | legacy_dup | 1/11/237fe65216276b44 | 1/11/237fe65216276b44 | yes |
| source-register | legacy_live | 0/10/d0295e4953667098 | 0/10/d0295e4953667098 | yes |
| source-register | md_crlf | 0/0/e3b0c44298fc1c14 | 0/0/e3b0c44298fc1c14 | yes |
| source-register | missing_path | 2/1/430790bc268b1dbb | 2/1/430790bc268b1dbb | yes |
| source-register | neg_dup_arxiv | 1/1/58314fa32e3a9fe9 | 1/1/58314fa32e3a9fe9 | yes |
| source-register | neg_dup_doi | 1/1/8e4313d557ae0d80 | 1/1/8e4313d557ae0d80 | yes |
| source-register | neg_dup_feature | 1/1/7d4c4db40288fa7a | 1/1/7d4c4db40288fa7a | yes |
| source-register | neg_dup_id | 1/1/9a43e72a45c959b3 | 1/1/9a43e72a45c959b3 | yes |
| source-register | neg_joined | 1/1/08791ed50a45829b | 1/1/08791ed50a45829b | yes |
| source-register | neg_md_broken | 1/1/710262c733141cf6 | 1/1/710262c733141cf6 | yes |
| source-register | neg_md_dup_entry | 1/1/3e70c8e87c21bbc4 | 1/1/3e70c8e87c21bbc4 | yes |
| source-register | neg_md_dup_row | 1/1/da2fe9ca96fd634e | 1/1/da2fe9ca96fd634e | yes |
| source-register | neg_md_field | 1/1/86966ba078da7077 | 1/1/86966ba078da7077 | yes |
| source-register | neg_md_heading | 1/1/c19809a42eaaa8d5 | 1/1/c19809a42eaaa8d5 | yes |
| source-register | neg_md_row_key | 1/1/02cee53992263fe7 | 1/1/02cee53992263fe7 | yes |
| source-register | neg_two_headers | 1/1/6cfa52f5164bedff | 1/1/6cfa52f5164bedff | yes |
| source-register | pos_clean | 0/0/e3b0c44298fc1c14 | 0/0/e3b0c44298fc1c14 | yes |
| source-register | pos_md | 0/0/e3b0c44298fc1c14 | 0/0/e3b0c44298fc1c14 | yes |
| source-register | warn_title | 0/1/39f9e5b1f0dc0ac1 | 0/1/39f9e5b1f0dc0ac1 | yes |
| research-review | current-tree | 0/0/e3b0c44298fc1c14 | 0/0/e3b0c44298fc1c14 | yes |
| research-review | access_date_malformed | 1/1/7bc8259ab2b2fdef | 1/1/7bc8259ab2b2fdef | yes |
| research-review | clean_copy | 0/0/e3b0c44298fc1c14 | 0/0/e3b0c44298fc1c14 | yes |
| research-review | clearance_wording_in_a_source | 1/1/6bc420e9da2b12be | 1/1/6bc420e9da2b12be | yes |
| research-review | clearance_wording_in_review | 1/1/22e95a6faf13686f | 1/1/22e95a6faf13686f | yes |
| research-review | co-creation_study_only_bibliographic | 1/2/f30527d49b3dd844 | 1/2/f30527d49b3dd844 | yes |
| research-review | decision_cites_unknown_source | 1/1/902bc7c7c0eff5e6 | 1/1/902bc7c7c0eff5e6 | yes |
| research-review | decision_owner_out_of_range | 1/1/20c0107ebb52dd9b | 1/1/20c0107ebb52dd9b | yes |
| research-review | decision_row_d-306_missing | 1/1/efdcd3482c2c9e85 | 1/1/efdcd3482c2c9e85 | yes |
| research-review | decision_without_hypothesis | 1/1/b44330327aa6768a | 1/1/b44330327aa6768a | yes |
| research-review | duplicate_urls_inflate_count | 1/10/d8f89cd8294b281e | 1/10/d8f89cd8294b281e | yes |
| research-review | equivalence_removed | 1/1/4e2b4a80688d1bc2 | 1/1/4e2b4a80688d1bc2 | yes |
| research-review | fewer_than_40_verified | 1/477/de3c9143a5799b75 | 1/477/de3c9143a5799b75 | yes |
| research-review | heading_missing | 1/1/613714216010bc64 | 1/1/613714216010bc64 | yes |
| research-review | inventory_level_differs | 1/1/52ea7f965d0dd2ce | 1/1/52ea7f965d0dd2ce | yes |
| research-review | inventory_row_missing | 1/1/e1dc804485099343 | 1/1/e1dc804485099343 | yes |
| research-review | limit_missing | 1/1/b25a9a602d87b8ec | 1/1/b25a9a602d87b8ec | yes |
| research-review | missing_review | 2/1/d49a6cee71151836 | 2/1/d49a6cee71151836 | yes |
| research-review | no_review_findings | 1/1/e08f2462ba46f1c8 | 1/1/e08f2462ba46f1c8 | yes |
| research-review | no_section-6_decision | 1/1/9d5dbca2d2b2a288 | 1/1/9d5dbca2d2b2a288 | yes |
| research-review | plan_source_removed__dpapi_ | 1/4/b8236ab8813572f5 | 1/4/b8236ab8813572f5 | yes |
| research-review | review_finding_with_bad_severity | 1/1/22e808b4e5b8190b | 1/1/22e808b4e5b8190b | yes |
| research-review | too_few_co-creation_rows | 1/1/e74f18b9abef5800 | 1/1/e74f18b9abef5800 | yes |
| protocol | current-tree | 0/0/e3b0c44298fc1c14 | 0/0/e3b0c44298fc1c14 | yes |
| protocol | 1_edited_frozen_version | 1/1/02375d94c9377402 | 1/1/02375d94c9377402 | yes |
| protocol | 2_holdout_hash_mismatch | 1/1/35619925d870cfda | 1/1/35619925d870cfda | yes |
| protocol | 3a_holdout_id_leak | 1/1/b24b72c80d5b215c | 1/1/b24b72c80d5b215c | yes |
| protocol | 3b_holdout_text_leak | 1/1/7831fab4650aa297 | 1/1/7831fab4650aa297 | yes |
| protocol | 4_unknown_outcome_metric | 1/1/61bf59b2aafd361a | 1/1/61bf59b2aafd361a | yes |
| protocol | 5a_overlap_by_id | 1/1/1ca6a69f1ed54f10 | 1/1/1ca6a69f1ed54f10 | yes |
| protocol | 5b_overlap_by_text | 1/1/9116b87fc26fd33d | 1/1/9116b87fc26fd33d | yes |
| protocol | 6_incomplete_manifest | 1/1/d433be94e5706aa3 | 1/1/d433be94e5706aa3 | yes |
| protocol | 6b_manifest_unfrozen_or_unknown | 1/7/3baf4929bc59f662 | 1/7/3baf4929bc59f662 | yes |
| protocol | 6c_valid_manifest | 0/0/e3b0c44298fc1c14 | 0/0/e3b0c44298fc1c14 | yes |
| protocol | 7a_machine_human_evidence | 1/2/db82d53a0f4f57e5 | 1/2/db82d53a0f4f57e5 | yes |
| protocol | 7b_pending_with_results | 1/2/05bba53179987f6f | 1/2/05bba53179987f6f | yes |
| protocol | ablation_needs_reference_and_changes | 1/1/e2188ab92c933613 | 1/1/e2188ab92c933613 | yes |
| protocol | clean_passes | 0/0/e3b0c44298fc1c14 | 0/0/e3b0c44298fc1c14 | yes |
| protocol | empty_prompt | 1/1/8052a503d8cfb9b8 | 1/1/8052a503d8cfb9b8 | yes |
| protocol | freeze_clean_draft_v2 | 0/0/e3b0c44298fc1c14 | 0/0/e3b0c44298fc1c14 | yes |
| protocol | freeze_refuses_frozen | 1/1/ea1c5ce8de10b0bc | 1/1/ea1c5ce8de10b0bc | yes |
| protocol | holdout_fraction_too_small | 1/2/e628ab8a917f7715 | 1/2/e628ab8a917f7715 | yes |
| protocol | missing_analysis_field | 1/1/ad87767da0920782 | 1/1/ad87767da0920782 | yes |
| protocol | missing_index | 2/1/2d5bc6108b1ae4d2 | 2/1/2d5bc6108b1ae4d2 | yes |
| protocol | new_version_needs_predecessor_and_rationale | 1/2/f64470a3b6416d10 | 1/2/f64470a3b6416d10 | yes |
| protocol | study_status_bad_value | 1/1/6c9e4a400bb28991 | 1/1/6c9e4a400bb28991 | yes |
| protocol | study_status_blocked_passes | 0/0/e3b0c44298fc1c14 | 0/0/e3b0c44298fc1c14 | yes |
| protocol | study_status_blocked_with_data | 1/1/92017c2fb031a367 | 1/1/92017c2fb031a367 | yes |
| protocol | study_status_blocked_with_results | 1/1/92017c2fb031a367 | 1/1/92017c2fb031a367 | yes |
| protocol | study_status_collected_while_pending | 1/2/22c688161ec77c6d | 1/2/22c688161ec77c6d | yes |
| protocol | too_few_prompts | 1/1/8a919381c54341af | 1/1/8a919381c54341af | yes |

Result: 122/122 cases equal, 0 differences.

## Defect lines

### research-register / current-tree

```text
categories: accessibility=43, algorithmic=33, api-spec=208, cognition=12, daw-practice=43, design-system=16, evaluation=42, format-spec=32, hci=95, legal-license=16, math-stochastic=25, mir-features=10, orchestration=13, protocol=10, rhythm=13, security=25, theory=14
excluded candidates: 24
verification: abstract=77, bibliographic record=64, full text=38, official page=467, publisher page=4
```

### research-register / bad_access_date

```text
ERROR S008.access_date: must be YYYY-MM-DD
```

### research-register / bad_category

```text
ERROR S009.category: 'misc' not in allowed set
```

### research-register / bad_id_format

```text
ERROR X-2.id: must match S### or S#### 
ERROR X-2.informs: MG-205 not listing X-2 in feature_map (inconsistent)
ERROR X-2.informs: MG-216 not listing X-2 in feature_map (inconsistent)
ERROR X-2.informs: MG-224 not listing X-2 in feature_map (inconsistent)
ERROR X-2.informs: MG-225 not listing X-2 in feature_map (inconsistent)
ERROR X-2.informs: MG-245 not listing X-2 in feature_map (inconsistent)
ERROR feature_map.MG-205: references missing source S003
ERROR feature_map.MG-216: references missing source S003
ERROR feature_map.MG-224: references missing source S003
ERROR feature_map.MG-225: references missing source S003
ERROR feature_map.MG-245: references missing source S003
```

### research-register / bad_verification_level

```text
ERROR S009.verification_level: 'trust me' not in allowed set
```

### research-register / beyond_round6_feature_in_informs_rejected

```text
ERROR S001.informs: unknown feature id MG-870 (allowed MG-137..MG-869)
```

### research-register / clearance_claim_in_source

```text
ERROR S010.provenance_license: forbidden clearance phrase 'cleared for use'
```

### research-register / duplicate_doi

```text
ERROR 10.1525/mp.2001.19.1.1: duplicate doi (2 entries)
```

### research-register / duplicate_id

```text
ERROR S001.informs: MG-208 not listing S001 in feature_map (inconsistent)
ERROR S001.informs: MG-226 not listing S001 in feature_map (inconsistent)
ERROR S001.informs: MG-234 not listing S001 in feature_map (inconsistent)
ERROR S001: duplicate id (2 entries)
ERROR feature_map.MG-204: S001 listed but its informs list lacks MG-204 (inconsistent)
ERROR feature_map.MG-208: references missing source S002
ERROR feature_map.MG-210: references missing source S002
ERROR feature_map.MG-216: references missing source S002
ERROR feature_map.MG-226: references missing source S002
ERROR feature_map.MG-229: references missing source S002
ERROR feature_map.MG-230: S001 listed but its informs list lacks MG-230 (inconsistent)
ERROR feature_map.MG-234: references missing source S002
ERROR feature_map.MG-261: references missing source S002
```

### research-register / empty_required_field

```text
ERROR S004.limitations: missing or empty
```

### research-register / feature_references_missing_source

```text
ERROR feature_map.MG-168: S999 listed but its informs list lacks MG-168 (inconsistent)
```

### research-register / feature_without_source_or_rationale

```text
ERROR feature_map.MG-221: needs sources or a rationale starting 'No external source needed:'
```

### research-register / five_digit_id_rejected

```text
ERROR S10000.id: must match S### or S#### 
ERROR S10000.informs: MG-205 not listing S10000 in feature_map (inconsistent)
ERROR S10000.informs: MG-216 not listing S10000 in feature_map (inconsistent)
ERROR S10000.informs: MG-224 not listing S10000 in feature_map (inconsistent)
ERROR S10000.informs: MG-225 not listing S10000 in feature_map (inconsistent)
ERROR S10000.informs: MG-245 not listing S10000 in feature_map (inconsistent)
ERROR feature_map.MG-205: references missing source S003
ERROR feature_map.MG-216: references missing source S003
ERROR feature_map.MG-224: references missing source S003
ERROR feature_map.MG-225: references missing source S003
ERROR feature_map.MG-245: references missing source S003
```

### research-register / five_digit_source_id_rejected

```text
ERROR S12345.id: must match S### or S#### 
ERROR S12345.informs: MG-204 not listing S12345 in feature_map (inconsistent)
ERROR S12345.informs: MG-210 not listing S12345 in feature_map (inconsistent)
ERROR S12345.informs: MG-216 not listing S12345 in feature_map (inconsistent)
ERROR S12345.informs: MG-229 not listing S12345 in feature_map (inconsistent)
ERROR S12345.informs: MG-230 not listing S12345 in feature_map (inconsistent)
ERROR S12345.informs: MG-261 not listing S12345 in feature_map (inconsistent)
ERROR feature_map.MG-204: references missing source S001
ERROR feature_map.MG-210: references missing source S001
ERROR feature_map.MG-216: references missing source S001
ERROR feature_map.MG-229: references missing source S001
ERROR feature_map.MG-230: references missing source S001
ERROR feature_map.MG-261: references missing source S001
```

### research-register / four_digit_id_accepted

```text
categories: accessibility=43, algorithmic=33, api-spec=208, cognition=12, daw-practice=43, design-system=16, evaluation=42, format-spec=32, hci=95, legal-license=16, math-stochastic=25, mir-features=10, orchestration=13, protocol=10, rhythm=13, security=25, theory=14
excluded candidates: 24
verification: abstract=77, bibliographic record=64, full text=38, official page=467, publisher page=4
```

### research-register / four_digit_source_id_accepted

```text
ERROR S1999.informs: MG-204 not listing S1999 in feature_map (inconsistent)
ERROR S1999.informs: MG-210 not listing S1999 in feature_map (inconsistent)
ERROR S1999.informs: MG-216 not listing S1999 in feature_map (inconsistent)
ERROR S1999.informs: MG-229 not listing S1999 in feature_map (inconsistent)
ERROR S1999.informs: MG-230 not listing S1999 in feature_map (inconsistent)
ERROR S1999.informs: MG-261 not listing S1999 in feature_map (inconsistent)
ERROR feature_map.MG-204: references missing source S001
ERROR feature_map.MG-210: references missing source S001
ERROR feature_map.MG-216: references missing source S001
ERROR feature_map.MG-229: references missing source S001
ERROR feature_map.MG-230: references missing source S001
ERROR feature_map.MG-261: references missing source S001
```

### research-register / informs_inconsistent_with_map

```text
ERROR S001.informs: MG-204 not listing S001 in feature_map (inconsistent)
```

### research-register / invalid_json

```text
ERROR cannot read <case>\sources.json: Expecting property name enclosed in double quotes: line 1 column 2 (char 1)
```

### research-register / malformed_doi

```text
ERROR S002.doi: malformed 'doi:10.1234'
```

### research-register / missing_file

```text
ERROR cannot read <case>\nope.json: [Errno 2] No such file or directory: '<case>\\nope.json'
```

### research-register / missing_required_field

```text
ERROR S005.decision: missing or empty
```

### research-register / register_markdown_in_sync

```text
categories: accessibility=43, algorithmic=33, api-spec=208, cognition=12, daw-practice=43, design-system=16, evaluation=42, format-spec=32, hci=95, legal-license=16, math-stochastic=25, mir-features=10, orchestration=13, protocol=10, rhythm=13, security=25, theory=14
excluded candidates: 24
verification: abstract=77, bibliographic record=64, full text=38, official page=467, publisher page=4
```

### research-register / register_markdown_missing_feature

```text
ERROR register.md: feature MG-250 missing from feature map table
```

### research-register / register_markdown_missing_source

```text
ERROR register.md: source S011 missing from Markdown register
```

### research-register / register_markdown_unknown_source

```text
ERROR register.md: unknown source S9998 not in the JSON register
```

### research-register / round3_feature_in_informs_accepted

```text
categories: accessibility=44, algorithmic=33, api-spec=208, cognition=9, daw-practice=44, design-system=16, evaluation=42, format-spec=32, hci=96, legal-license=16, math-stochastic=25, mir-features=10, orchestration=13, protocol=10, rhythm=13, security=25, theory=14
excluded candidates: 24
verification: abstract=77, bibliographic record=64, full text=38, official page=467, publisher page=4
```

### research-register / round3_feature_map_without_informs

```text
ERROR S310.informs: MG-451 not listing S310 in feature_map (inconsistent)
ERROR S806.informs: MG-451 not listing S806 in feature_map (inconsistent)
ERROR S807.informs: MG-451 not listing S807 in feature_map (inconsistent)
ERROR feature_map.MG-451: S001 listed but its informs list lacks MG-451 (inconsistent)
```

### research-register / round3_informs_without_feature_map_entry

```text
ERROR S001.informs: MG-450 not listing S001 in feature_map (inconsistent)
```

### research-register / round4_feature_in_informs_accepted

```text
categories: accessibility=44, algorithmic=33, api-spec=208, cognition=9, daw-practice=44, design-system=16, evaluation=42, format-spec=32, hci=96, legal-license=16, math-stochastic=25, mir-features=10, orchestration=13, protocol=10, rhythm=13, security=25, theory=14
excluded candidates: 24
verification: abstract=77, bibliographic record=64, full text=38, official page=467, publisher page=4
```

### research-register / round4_informs_without_feature_map_entry

```text
ERROR S001.informs: MG-590 not listing S001 in feature_map (inconsistent)
```

### research-register / round6_feature_in_informs_accepted

```text
categories: accessibility=44, algorithmic=33, api-spec=208, cognition=9, daw-practice=44, design-system=16, evaluation=42, format-spec=32, hci=96, legal-license=16, math-stochastic=25, mir-features=10, orchestration=13, protocol=10, rhythm=13, security=25, theory=14
excluded candidates: 24
verification: abstract=77, bibliographic record=64, full text=38, official page=467, publisher page=4
```

### research-register / too_few_sources

```text
ERROR sources: 39 entries, minimum 40 required
```

### research-register / uncovered_feature

```text
ERROR feature_map.MG-200: not covered
```

### research-register / unknown_feature_in_informs

```text
ERROR S001.informs: unknown feature id MG-136 (allowed MG-137..MG-869)
```

### research-register / unknown_feature_key

```text
ERROR feature_map.MG-870: unknown feature id (allowed MG-137..MG-869)
```

### research-register / unmodified_copy_passes

```text
categories: accessibility=43, algorithmic=33, api-spec=208, cognition=12, daw-practice=43, design-system=16, evaluation=42, format-spec=32, hci=95, legal-license=16, math-stochastic=25, mir-features=10, orchestration=13, protocol=10, rhythm=13, security=25, theory=14
excluded candidates: 24
verification: abstract=77, bibliographic record=64, full text=38, official page=467, publisher page=4
```

### research-register / url_with_whitespace

```text
ERROR S007.url: malformed 'https://example.org/a paper'
```

### research-register / url_without_scheme

```text
ERROR S006.url: malformed 'www.example.org/paper'
```

### research-register / wrong_schema_version

```text
ERROR schema_version: must be 1 (legacy sources.json) or 2 (register/ layout)
```

### source-register / current-tree

```text
WARNING sources.similar_title: "flushfilebuffers function fileapi h" (living document (page dated 2018-12-05)) in S551 (sources/S551.json) and S709 (sources/S709.json)
WARNING sources.similar_title: "git branch list create or delete branches" (living document) in S656 (sources/S656.json) and S900 (sources/S900.json)
WARNING sources.similar_title: "guidelines for progress controls windows apps" (2026) in S1065 (sources/S1065.json) and S843 (sources/S843.json)
WARNING sources.similar_title: "preventing user errors avoiding conscious mistakes" (2015) in S505 (sources/S505.json) and S810 (sources/S810.json)
WARNING sources.similar_title: "prov dm the prov data model" (2013) in S624 (sources/S624.json) and S814 (sources/S814.json)
WARNING sources.similar_title: "terminateprocess function processthreadsapi h" (living document (page dated 2025-12-30)) in S554 (sources/S554.json) and S708 (sources/S708.json)
WARNING sources.similar_title: "text scaling windows apps" (2022) in S694 (sources/S694.json) and S712 (sources/S712.json)
WARNING sources.similar_title: "user control and freedom usability heuristic 3" (2020) in S821 (sources/S821.json) and S903 (sources/S903.json)
WARNING sources.similar_title: "visibility of system status usability heuristic 1" (2018) in S1064 (sources/S1064.json) and S398 (sources/S398.json)
WARNING sources.similar_title: "visibility of system status usability heuristic 1" (2018) in S1064 (sources/S1064.json) and S720 (sources/S720.json)
```

### source-register / bad_argument

```text
ERROR usage: argument --format: invalid choice: 'xml' (choose from text, json)
```

### source-register / dir_json_format

```text
   "detail": "10.1525/mp.2001.19.1.1 in S001 (sources/S001.json) and S002 (sources/S002.json)"
   "rule": "sources.duplicate_doi",
   "severity": "ERROR",
  {
  }
 "errors": 1,
 "findings": [
 "warnings": 0,
 ]
{
}
```

### source-register / dir_legacy_beside

```text
ERROR sources.legacy_file_present: <case>/sources.json exists beside register/ (remove it after migration)
```

### source-register / dir_neg_bad_file

```text
ERROR sources.bad_file: sources/s003.json (expected header.json, excluded.json, sources/S<3-4 digits>.json or feature-map/MG-<3 digits>.json)
```

### source-register / dir_neg_dup_arxiv

```text
ERROR sources.duplicate_arxiv: 2008.01951 in S001 (sources/S001.json) and S002 (sources/S002.json)
```

### source-register / dir_neg_dup_doi

```text
ERROR sources.duplicate_doi: 10.1525/mp.2001.19.1.1 in S001 (sources/S001.json) and S002 (sources/S002.json)
```

### source-register / dir_neg_dup_id

```text
ERROR sources.duplicate_id: S001 at sources/S001.json and sources/S002.json
ERROR sources.id_mismatch: sources/S002.json holds id 'S001'
```

### source-register / dir_neg_no_header

```text
ERROR sources.header_count: 0 header records
```

### source-register / dir_neg_parse

```text
ERROR sources.parse_error: sources/S001.json: Expecting property name enclosed in double quotes
```

### source-register / dir_pos_clean

```text
(no defect lines)
```

### source-register / dir_warn_title

```text
WARNING sources.similar_title: "tonal pitch space" (2020) in S001 (sources/S001.json) and S002 (sources/S002.json)
```

### source-register / dir_warn_title_strict

```text
WARNING sources.similar_title: "tonal pitch space" (2020) in S001 (sources/S001.json) and S002 (sources/S002.json)
```

### source-register / legacy_dup

```text
ERROR sources.duplicate_id: S004 at lines 85 and 15907
WARNING sources.similar_title: "flushfilebuffers function fileapi h" (living document (page dated 2018-12-05)) in S551 (line 7300) and S709 (line 10347)
WARNING sources.similar_title: "git branch list create or delete branches" (living document) in S656 (line 9267) and S900 (line 13356)
WARNING sources.similar_title: "guidelines for progress controls windows apps" (2026) in S843 (line 12586) and S1065 (line 14921)
WARNING sources.similar_title: "preventing user errors avoiding conscious mistakes" (2015) in S505 (line 6753) and S810 (line 12060)
WARNING sources.similar_title: "prov dm the prov data model" (2013) in S624 (line 8754) and S814 (line 12160)
WARNING sources.similar_title: "terminateprocess function processthreadsapi h" (living document (page dated 2025-12-30)) in S554 (line 7375) and S708 (line 10322)
WARNING sources.similar_title: "text scaling windows apps" (2022) in S694 (line 10095) and S712 (line 10422)
WARNING sources.similar_title: "user control and freedom usability heuristic 3" (2020) in S821 (line 12335) and S903 (line 13428)
WARNING sources.similar_title: "visibility of system status usability heuristic 1" (2018) in S398 (line 4701) and S1064 (line 14896)
WARNING sources.similar_title: "visibility of system status usability heuristic 1" (2018) in S398 (line 4701) and S720 (line 10522)
```

### source-register / legacy_live

```text
WARNING sources.similar_title: "flushfilebuffers function fileapi h" (living document (page dated 2018-12-05)) in S551 (line 7300) and S709 (line 10347)
WARNING sources.similar_title: "git branch list create or delete branches" (living document) in S656 (line 9267) and S900 (line 13356)
WARNING sources.similar_title: "guidelines for progress controls windows apps" (2026) in S843 (line 12586) and S1065 (line 14921)
WARNING sources.similar_title: "preventing user errors avoiding conscious mistakes" (2015) in S505 (line 6753) and S810 (line 12060)
WARNING sources.similar_title: "prov dm the prov data model" (2013) in S624 (line 8754) and S814 (line 12160)
WARNING sources.similar_title: "terminateprocess function processthreadsapi h" (living document (page dated 2025-12-30)) in S554 (line 7375) and S708 (line 10322)
WARNING sources.similar_title: "text scaling windows apps" (2022) in S694 (line 10095) and S712 (line 10422)
WARNING sources.similar_title: "user control and freedom usability heuristic 3" (2020) in S821 (line 12335) and S903 (line 13428)
WARNING sources.similar_title: "visibility of system status usability heuristic 1" (2018) in S398 (line 4701) and S1064 (line 14896)
WARNING sources.similar_title: "visibility of system status usability heuristic 1" (2018) in S398 (line 4701) and S720 (line 10522)
```

### source-register / md_crlf

```text
(no defect lines)
```

### source-register / missing_path

```text
ERROR io: [Errno 2] No such file or directory: '<case>\\nope'
```

### source-register / neg_dup_arxiv

```text
ERROR sources.duplicate_arxiv: 2008.01951 in S001 (line 2) and S002 (line 3)
```

### source-register / neg_dup_doi

```text
ERROR sources.duplicate_doi: 10.1525/mp.2001.19.1.1 in S001 (line 2) and S002 (line 3)
```

### source-register / neg_dup_feature

```text
ERROR sources.duplicate_feature: MG-9 at lines 2 and 3
```

### source-register / neg_dup_id

```text
ERROR sources.duplicate_id: S001 at lines 2 and 3
```

### source-register / neg_joined

```text
ERROR sources.parse_error: sources.jsonl line 2: Extra data at column 122
```

### source-register / neg_md_broken

```text
ERROR register.broken_row: line 3 has 3 cells, header at line 1 has 2
```

### source-register / neg_md_dup_entry

```text
ERROR register.duplicate_entry: S001 at lines 1 and 3
```

### source-register / neg_md_dup_row

```text
ERROR register.duplicate_row: line 4 repeats line 3
```

### source-register / neg_md_field

```text
ERROR register.duplicate_field: S001 field "Decision" at lines 3 and 4
```

### source-register / neg_md_heading

```text
ERROR register.duplicate_heading: "Totals" at lines 1 and 3
```

### source-register / neg_md_row_key

```text
ERROR register.duplicate_row_key: MG-1 at lines 3 and 4 (table at line 1)
```

### source-register / neg_two_headers

```text
ERROR sources.header_count: 2 header records at lines 1, 2
```

### source-register / pos_clean

```text
(no defect lines)
```

### source-register / pos_md

```text
(no defect lines)
```

### source-register / warn_title

```text
WARNING sources.similar_title: "tonal pitch space" (2020) in S001 (line 2) and S002 (line 3)
```

### research-review / current-tree

```text
(no defect lines)
```

### research-review / access_date_malformed

```text
ERROR fields: S300.access_date not YYYY-MM-DD
```

### research-review / clean_copy

```text
(no defect lines)
```

### research-review / clearance_wording_in_a_source

```text
ERROR clearance: S300 contains 'cleared for use'
```

### research-review / clearance_wording_in_review

```text
ERROR clearance: review contains 'non-infringing'
```

### research-review / co-creation_study_only_bibliographic

```text
ERROR cocreation: S326 level 'bibliographic record' not full text/abstract/publisher page
ERROR inventory: S326 level 'full text' differs from register 'bibliographic record'
```

### research-review / decision_cites_unknown_source

```text
ERROR decision: D-301 cites S9999, not a Round 3 source
```

### research-review / decision_owner_out_of_range

```text
ERROR decision: D-301 owner MG-120 outside MG-302..MG-581
```

### research-review / decision_row_d-306_missing

```text
ERROR decision: D-306 (section-3 table row 6) missing
```

### research-review / decision_without_hypothesis

```text
ERROR decision: D-310 test hypothesis missing
```

### research-review / duplicate_urls_inflate_count

```text
ERROR count: 30 distinct verified Round 3 URLs, minimum 40
ERROR plan-source: row 10 source https://doc.qt.io/qt-6.8/qrhiwidget.html not in the Round 3 register
ERROR plan-source: row 11 source https://www.sqlite.org/backup.html not in the Round 3 register
ERROR plan-source: row 11 source https://www.sqlite.org/pragma.html#pragma_synchronous not in the Round 3 register
ERROR plan-source: row 11 source https://www.sqlite.org/wal.html not in the Round 3 register
ERROR plan-source: row 12 source https://learn.microsoft.com/en-us/windows/win32/api/dpapi/nf-dpapi-cryptprotectdata not in the Round 3 register
ERROR plan-source: row 13 source https://platform.claude.com/docs/en/manage-claude/api-and-data-retention not in the Round 3 register
ERROR plan-source: row 9 source https://doc.qt.io/qt-6/qopenglwidget.html not in the Round 3 register
ERROR plan-source: row 9 source https://doc.qt.io/qt-6/qpainter.html not in the Round 3 register
ERROR plan-source: row 9 source https://doc.qt.io/qt-6/qtopengl-2dpainting-example.html not in the Round 3 register
```

### research-review / equivalence_removed

```text
ERROR plan-source: row 3 source https://research.google/pubs/ai-song-contest-human-ai-co-creation-in-songwriting/ not in the Round 3 register
```

### research-review / fewer_than_40_verified

```text
ERROR cocreation: S456 level 'bibliographic record' not full text/abstract/publisher page
ERROR cocreation: S457 level 'bibliographic record' not full text/abstract/publisher page
ERROR count: 39 distinct verified Round 3 URLs, minimum 40
ERROR count: 39 verified Round 3 sources, minimum 40
ERROR inventory: S1000 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S1001 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S1002 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S1003 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S1004 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S1005 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S1006 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S1007 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S1008 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S1009 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S1030 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S1031 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S1032 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S1033 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S1040 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S1041 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S1042 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S1043 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S1060 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S1061 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S1062 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S1063 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S1064 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S1065 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S1100 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S1101 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S1102 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S1103 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S1104 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S1105 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S1106 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S1107 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S1108 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S1109 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S1110 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S1111 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S1112 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S1113 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S1114 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S1115 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S1116 level 'publisher page' differs from register 'bibliographic record'
ERROR inventory: S1117 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S1118 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S1119 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S1120 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S1122 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S1123 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S1124 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S1125 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S1126 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S1127 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S1128 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S1250 level 'full text' differs from register 'bibliographic record'
ERROR inventory: S1251 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S1252 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S1253 level 'full text' differs from register 'bibliographic record'
ERROR inventory: S1254 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S1255 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S1256 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S1257 level 'full text' differs from register 'bibliographic record'
ERROR inventory: S1258 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S364 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S365 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S366 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S367 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S368 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S369 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S370 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S371 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S372 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S373 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S374 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S375 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S376 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S377 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S380 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S381 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S382 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S383 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S384 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S387 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S388 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S389 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S390 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S391 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S392 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S393 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S394 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S395 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S396 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S397 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S398 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S400 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S401 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S402 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S403 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S404 level 'full text' differs from register 'bibliographic record'
ERROR inventory: S405 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S406 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S410 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S411 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S412 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S413 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S414 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S415 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S416 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S417 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S418 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S419 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S420 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S421 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S422 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S423 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S424 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S425 level 'full text' differs from register 'bibliographic record'
ERROR inventory: S426 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S427 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S428 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S429 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S430 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S431 level 'full text' differs from register 'bibliographic record'
ERROR inventory: S432 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S433 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S434 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S435 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S436 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S437 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S438 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S439 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S440 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S441 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S442 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S443 level 'full text' differs from register 'bibliographic record'
ERROR inventory: S444 level 'full text' differs from register 'bibliographic record'
ERROR inventory: S450 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S451 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S452 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S453 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S454 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S456 level 'full text' differs from register 'bibliographic record'
ERROR inventory: S457 level 'full text' differs from register 'bibliographic record'
ERROR inventory: S458 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S459 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S460 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S461 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S463 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S464 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S465 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S470 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S471 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S472 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S473 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S474 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S475 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S476 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S477 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S478 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S480 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S481 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S482 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S483 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S484 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S485 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S490 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S491 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S492 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S493 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S494 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S495 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S496 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S497 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S500 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S501 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S502 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S503 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S504 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S505 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S510 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S513 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S514 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S520 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S521 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S522 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S523 level 'full text' differs from register 'bibliographic record'
ERROR inventory: S524 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S525 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S530 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S531 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S532 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S533 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S534 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S540 level 'full text' differs from register 'bibliographic record'
ERROR inventory: S541 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S542 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S543 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S550 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S551 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S552 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S553 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S554 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S555 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S556 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S557 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S560 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S561 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S562 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S563 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S564 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S565 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S566 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S567 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S568 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S569 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S570 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S571 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S572 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S580 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S581 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S582 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S583 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S584 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S585 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S586 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S590 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S591 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S592 level 'full text' differs from register 'bibliographic record'
ERROR inventory: S593 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S594 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S595 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S596 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S600 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S601 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S602 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S603 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S604 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S605 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S606 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S607 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S608 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S609 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S610 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S611 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S612 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S613 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S614 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S615 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S616 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S617 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S618 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S619 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S620 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S621 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S622 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S623 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S624 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S630 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S631 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S633 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S634 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S640 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S641 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S642 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S643 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S644 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S645 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S646 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S647 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S648 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S649 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S650 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S651 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S652 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S653 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S654 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S655 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S656 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S657 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S660 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S661 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S662 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S663 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S664 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S665 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S666 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S667 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S668 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S669 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S670 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S671 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S672 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S673 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S674 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S675 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S676 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S677 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S678 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S679 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S680 level 'full text' differs from register 'bibliographic record'
ERROR inventory: S682 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S683 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S684 level 'full text' differs from register 'bibliographic record'
ERROR inventory: S685 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S686 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S690 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S691 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S692 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S693 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S694 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S700 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S701 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S702 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S703 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S704 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S705 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S706 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S707 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S708 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S709 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S710 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S711 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S712 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S713 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S714 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S715 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S720 level 'full text' differs from register 'bibliographic record'
ERROR inventory: S721 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S722 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S723 level 'full text' differs from register 'bibliographic record'
ERROR inventory: S724 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S725 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S730 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S731 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S732 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S733 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S734 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S740 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S741 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S742 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S743 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S744 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S745 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S750 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S751 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S752 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S753 level 'publisher page' differs from register 'bibliographic record'
ERROR inventory: S754 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S755 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S756 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S757 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S758 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S759 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S760 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S761 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S762 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S763 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S764 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S765 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S766 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S767 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S768 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S769 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S770 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S771 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S772 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S773 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S774 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S780 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S781 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S782 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S783 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S784 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S785 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S790 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S791 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S792 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S793 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S794 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S800 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S801 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S802 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S803 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S804 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S805 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S806 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S807 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S810 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S811 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S812 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S813 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S814 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S815 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S816 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S817 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S818 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S819 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S820 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S821 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S822 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S823 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S830 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S831 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S832 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S833 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S840 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S841 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S842 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S843 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S844 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S845 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S850 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S851 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S852 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S853 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S854 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S855 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S860 level 'full text' differs from register 'bibliographic record'
ERROR inventory: S861 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S862 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S863 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S864 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S866 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S867 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S870 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S871 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S872 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S873 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S874 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S880 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S881 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S882 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S883 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S884 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S890 level 'full text' differs from register 'bibliographic record'
ERROR inventory: S891 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S892 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S893 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S894 level 'full text' differs from register 'bibliographic record'
ERROR inventory: S900 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S901 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S902 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S903 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S904 level 'full text' differs from register 'bibliographic record'
ERROR inventory: S905 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S906 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S910 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S911 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S912 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S920 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S921 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S922 level 'full text' differs from register 'bibliographic record'
ERROR inventory: S923 level 'abstract' differs from register 'bibliographic record'
ERROR inventory: S924 level 'full text' differs from register 'bibliographic record'
ERROR inventory: S925 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S930 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S931 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S932 level 'full text' differs from register 'bibliographic record'
ERROR inventory: S933 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S940 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S941 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S942 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S970 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S971 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S972 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S990 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S991 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S992 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S993 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S994 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S995 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S996 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S997 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S998 level 'official page' differs from register 'bibliographic record'
ERROR inventory: S999 level 'official page' differs from register 'bibliographic record'
```

### research-review / heading_missing

```text
ERROR sections: heading '## Contradicting evidence' missing
```

### research-review / inventory_level_differs

```text
ERROR inventory: S457 level 'abstract' differs from register 'full text'
```

### research-review / inventory_row_missing

```text
ERROR inventory: S450 not listed in the review inventory
```

### research-review / limit_missing

```text
ERROR fields: S300.limitations missing or empty
```

### research-review / missing_review

```text
ERROR input: [Errno 2] No such file or directory: '<case>\\nope.md'
```

### research-review / no_review_findings

```text
ERROR sections: independent review has no R-nn finding rows
```

### research-review / no_section-6_decision

```text
ERROR decision: no decision for plan section 6
```

### research-review / plan_source_removed__dpapi_

```text
ERROR decision: D-312 cites S454, not a Round 3 source
ERROR decision: D-519 cites S454, not a Round 3 source
ERROR inventory: S454 listed but not a Round 3 source
ERROR plan-source: row 12 source https://learn.microsoft.com/en-us/windows/win32/api/dpapi/nf-dpapi-cryptprotectdata not in the Round 3 register
```

### research-review / review_finding_with_bad_severity

```text
ERROR sections: finding R-03 severity 'trivial' not high/medium/low
```

### research-review / too_few_co-creation_rows

```text
ERROR cocreation: 4 primary co-creation studies, minimum 5
```

### protocol / current-tree

```text
(no defect lines)
```

### protocol / 1_edited_frozen_version

```text
PROTOCOL v1 frozen content changed (sha256 8008b9099f87 != recorded d57b4f8ac497); create a new version instead
```

### protocol / 2_holdout_hash_mismatch

```text
PROTOCOL holdout sha256 a524cb91785d does not match v1 commitment bd2bda83696d
```

### protocol / 3a_holdout_id_leak

```text
PROTOCOL leak docs/lab/engineering/protocol/tuning/leak.md references holdout prompt P035
```

### protocol / 3b_holdout_text_leak

```text
PROTOCOL leak docs/lab/engineering/protocol/tuning/leak2.md contains the text of holdout prompt P033
```

### protocol / 4_unknown_outcome_metric

```text
PROTOCOL v2 outcome O1 unknown metric nope.metric
```

### protocol / 5a_overlap_by_id

```text
PROTOCOL prompts P031 appears in both tuning and holdout
```

### protocol / 5b_overlap_by_text

```text
PROTOCOL prompts text of P001 and P031 appears in both sets
```

### protocol / 6_incomplete_manifest

```text
MANIFEST metric_registry_version missing
```

### protocol / 6b_manifest_unfrozen_or_unknown

```text
MANIFEST arm A9 cannot be resolved without a frozen version
MANIFEST engine_versions must be a non-empty object
MANIFEST outputs[0] needs path and a 64-hex sha256
MANIFEST preregistration_version 9 is not a frozen version
MANIFEST prompt_id P999 unknown
MANIFEST seed must be an integer
MANIFEST source_revision must be a 40-hex commit id
```

### protocol / 6c_valid_manifest

```text
(no defect lines)
```

### protocol / 7a_machine_human_evidence

```text
PROTOCOL human-evidence study S1 must cite a frozen preregistration version
PROTOCOL human-evidence study S1 provenance must be owner-run, got 'model-generated'
```

### protocol / 7b_pending_with_results

```text
PROTOCOL human-evidence status pending but studies are present
PROTOCOL human-evidence study S1 must cite a frozen preregistration version
```

### protocol / ablation_needs_reference_and_changes

```text
PROTOCOL v2 arm A2 ablation needs an existing reference arm and non-empty changes
```

### protocol / clean_passes

```text
(no defect lines)
```

### protocol / empty_prompt

```text
PROTOCOL prompts P004 empty text
```

### protocol / freeze_clean_draft_v2

```text
(no defect lines)
```

### protocol / freeze_refuses_frozen

```text
REFUSED version 1 already frozen; create a new version
```

### protocol / holdout_fraction_too_small

```text
PROTOCOL holdout sha256 d622f7712d59 does not match v1 commitment bd2bda83696d
PROTOCOL prompts holdout fraction 0.11 below 0.25
```

### protocol / missing_analysis_field

```text
PROTOCOL v2 analysis missing correction
```

### protocol / missing_index

```text
error: cannot read <case>\docs\lab\engineering\protocol\index.json: [Errno 2] No such file or directory: '<case>\\docs\\lab\\engineering\\protocol\\index.json'
```

### protocol / new_version_needs_predecessor_and_rationale

```text
PROTOCOL v2 predecessor must be 1
PROTOCOL v2 rationale required for a new version
```

### protocol / study_status_bad_value

```text
PROTOCOL human-study status bad status 'done'
```

### protocol / study_status_blocked_passes

```text
(no defect lines)
```

### protocol / study_status_blocked_with_data

```text
PROTOCOL human-study status 'owner-blocked' must report 0 participants, 0 ratings and no results
```

### protocol / study_status_blocked_with_results

```text
PROTOCOL human-study status 'owner-blocked' must report 0 participants, 0 ratings and no results
```

### protocol / study_status_collected_while_pending

```text
PROTOCOL human-study status 'collected' but human-evidence is not collected (owner-run studies only)
PROTOCOL human-study status contradicts pending human evidence
```

### protocol / too_few_prompts

```text
PROTOCOL prompts need at least 40 prompts, have 30
```

