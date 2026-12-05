# MG-862 (R6-280) parity record

Old: the Python script (`python -I scripts/...`). New: the `mg_repo_check` subcommand (`--root` the repository). Run by `.autonomy/evidence/MG-862/parity_run.py` on the branch before the Python files were deleted. Defect lines: every output line except per-check `agree` lines and `== <run>` headers, compared sorted. `Same output` compares all output lines sorted (stdout and stderr). `Bytes equal` compares the files the write modes produced. The Python scripts run with `-X utf8` so their console output is UTF-8 (without it Windows prints non-ASCII defect text in the console code page, an output-encoding difference, not a verdict difference).

Result: 70/70 cases equal (exit, defect lines, full output and written bytes).

## metric-validity-table (replaces scripts/metric_validity_table.py)

| Case | Old exit | New exit | Old defects | New defects | Same defect lines | Same output | Bytes equal |
|---|---|---|---|---|---|---|---|
| current-tree | 0 | 0 | 1 | 1 | yes | yes | - |
| write-bytes | 0 | 0 | 1 | 1 | yes | yes | yes (1310 bytes) |
| write-bytes-real-registry | 0 | 0 | 1 | 1 | yes | yes | yes (44785 bytes) |
| clean | 1 | 1 | 2 | 2 | yes | yes | - |
| missing_table | 1 | 1 | 2 | 2 | yes | yes | - |
| row_removed | 1 | 1 | 2 | 2 | yes | yes | - |
| status_changed_in_table | 1 | 1 | 2 | 2 | yes | yes | - |
| crlf_table_passes | 1 | 1 | 2 | 2 | yes | yes | - |
| metric_added_without_regenerating | 1 | 1 | 2 | 2 | yes | yes | - |
| card_missing | 1 | 1 | 2 | 2 | yes | yes | - |
| card_field_blank | 1 | 1 | 2 | 2 | yes | yes | - |
| bad_status | 1 | 1 | 2 | 2 | yes | yes | - |
| checked_without_cited_check | 1 | 1 | 2 | 2 | yes | yes | - |
| bad_interpretation | 1 | 1 | 2 | 2 | yes | yes | - |
| stale_long_unicode_line | 1 | 1 | 2 | 2 | yes | yes | - |
| write_refused | 1 | 1 | 1 | 1 | yes | yes | - |

### metric-validity-table / current-tree

Old defect lines:
```text
metric validity table: OK (118 metrics, 5 checked, 0 literature-only, 113 unchecked; 7 self-checks detected)
```
New defect lines:
```text
metric validity table: OK (118 metrics, 5 checked, 0 literature-only, 113 unchecked; 7 self-checks detected)
```
Old last line: `metric validity table: OK (118 metrics, 5 checked, 0 literature-only, 113 unchecked; 7 self-checks detected)`  
New last line: `metric validity table: OK (118 metrics, 5 checked, 0 literature-only, 113 unchecked; 7 self-checks detected)`

### metric-validity-table / write-bytes

Old defect lines:
```text
metric validity table: wrote docs/lab/engineering/rounds/round6/metric-validity.md (4 metrics)
```
New defect lines:
```text
metric validity table: wrote docs/lab/engineering/rounds/round6/metric-validity.md (4 metrics)
```
Old last line: `metric validity table: wrote docs/lab/engineering/rounds/round6/metric-validity.md (4 metrics)`  
New last line: `metric validity table: wrote docs/lab/engineering/rounds/round6/metric-validity.md (4 metrics)`

### metric-validity-table / write-bytes-real-registry

Old defect lines:
```text
committed table
```
New defect lines:
```text
committed table
```
Old last line: `committed table`  
New last line: `committed table`

### metric-validity-table / clean

Old defect lines:
```text
metric validity table: FAILED (1 problem(s))
self-check not detected: status changed in the table (got [])
```
New defect lines:
```text
metric validity table: FAILED (1 problem(s))
self-check not detected: status changed in the table (got [])
```
Old last line: `metric validity table: FAILED (1 problem(s))`  
New last line: `metric validity table: FAILED (1 problem(s))`

### metric-validity-table / missing_table

Old defect lines:
```text
docs/lab/engineering/rounds/round6/metric-validity.md is missing; run python -I scripts/metric_validity_table.py write
metric validity table: FAILED (1 problem(s))
```
New defect lines:
```text
docs/lab/engineering/rounds/round6/metric-validity.md is missing; run python -I scripts/metric_validity_table.py write
metric validity table: FAILED (1 problem(s))
```
Old last line: `metric validity table: FAILED (1 problem(s))`  
New last line: `metric validity table: FAILED (1 problem(s))`

### metric-validity-table / row_removed

Old defect lines:
```text
docs/lab/engineering/rounds/round6/metric-validity.md is stale (line 11: expected [| 1 | `a.one` | fam/a | c1 | checked | docs/lab/paper/experiments.md X6 | k1 | diagnostic, not quality |] committed [| 2 | `a.two` | fam | c2/line é | unchecked | none | k2 | diagnostic, not quality |]); run python -I scripts/metric_validity_table.py write
metric validity table: FAILED (1 problem(s))
```
New defect lines:
```text
docs/lab/engineering/rounds/round6/metric-validity.md is stale (line 11: expected [| 1 | `a.one` | fam/a | c1 | checked | docs/lab/paper/experiments.md X6 | k1 | diagnostic, not quality |] committed [| 2 | `a.two` | fam | c2/line é | unchecked | none | k2 | diagnostic, not quality |]); run python -I scripts/metric_validity_table.py write
metric validity table: FAILED (1 problem(s))
```
Old last line: `metric validity table: FAILED (1 problem(s))`  
New last line: `metric validity table: FAILED (1 problem(s))`

### metric-validity-table / status_changed_in_table

Old defect lines:
```text
docs/lab/engineering/rounds/round6/metric-validity.md is stale (line 14: expected [| 4 | `a.four` | x | c4 | literature-only | docs/lab/paper/claims.md | k4 | diagnostic, not quality |] committed [| 4 | `a.four` | x | c4 | unchecked | docs/lab/paper/claims.md | k4 | diagnostic, not quality |]); run python -I scripts/metric_validity_table.py write
metric validity table: FAILED (1 problem(s))
```
New defect lines:
```text
docs/lab/engineering/rounds/round6/metric-validity.md is stale (line 14: expected [| 4 | `a.four` | x | c4 | literature-only | docs/lab/paper/claims.md | k4 | diagnostic, not quality |] committed [| 4 | `a.four` | x | c4 | unchecked | docs/lab/paper/claims.md | k4 | diagnostic, not quality |]); run python -I scripts/metric_validity_table.py write
metric validity table: FAILED (1 problem(s))
```
Old last line: `metric validity table: FAILED (1 problem(s))`  
New last line: `metric validity table: FAILED (1 problem(s))`

### metric-validity-table / crlf_table_passes

Old defect lines:
```text
metric validity table: FAILED (1 problem(s))
self-check not detected: status changed in the table (got [])
```
New defect lines:
```text
metric validity table: FAILED (1 problem(s))
self-check not detected: status changed in the table (got [])
```
Old last line: `metric validity table: FAILED (1 problem(s))`  
New last line: `metric validity table: FAILED (1 problem(s))`

### metric-validity-table / metric_added_without_regenerating

Old defect lines:
```text
docs/lab/engineering/rounds/round6/metric-validity.md is stale (line 7: expected [Registered metrics: **5**; checked: **1**; literature-only: **2**; unchecked: **2**.] committed [Registered metrics: **4**; checked: **1**; literature-only: **1**; unchecked: **2**.]); run python -I scripts/metric_validity_table.py write
metric validity table: FAILED (1 problem(s))
```
New defect lines:
```text
docs/lab/engineering/rounds/round6/metric-validity.md is stale (line 7: expected [Registered metrics: **5**; checked: **1**; literature-only: **2**; unchecked: **2**.] committed [Registered metrics: **4**; checked: **1**; literature-only: **1**; unchecked: **2**.]); run python -I scripts/metric_validity_table.py write
metric validity table: FAILED (1 problem(s))
```
Old last line: `metric validity table: FAILED (1 problem(s))`  
New last line: `metric validity table: FAILED (1 problem(s))`

### metric-validity-table / card_missing

Old defect lines:
```text
a.one: card missing
metric validity table: FAILED (1 problem(s))
```
New defect lines:
```text
a.one: card missing
metric validity table: FAILED (1 problem(s))
```
Old last line: `metric validity table: FAILED (1 problem(s))`  
New last line: `metric validity table: FAILED (1 problem(s))`

### metric-validity-table / card_field_blank

Old defect lines:
```text
a.two: card missing known_failure_modes
metric validity table: FAILED (1 problem(s))
```
New defect lines:
```text
a.two: card missing known_failure_modes
metric validity table: FAILED (1 problem(s))
```
Old last line: `metric validity table: FAILED (1 problem(s))`  
New last line: `metric validity table: FAILED (1 problem(s))`

### metric-validity-table / bad_status

Old defect lines:
```text
a.two: card bad evidence status 'maybe'
metric validity table: FAILED (1 problem(s))
```
New defect lines:
```text
a.two: card bad evidence status 'maybe'
metric validity table: FAILED (1 problem(s))
```
Old last line: `metric validity table: FAILED (1 problem(s))`  
New last line: `metric validity table: FAILED (1 problem(s))`

### metric-validity-table / checked_without_cited_check

Old defect lines:
```text
a.one: card checked without a cited docs/lab/paper check
metric validity table: FAILED (1 problem(s))
```
New defect lines:
```text
a.one: card checked without a cited docs/lab/paper check
metric validity table: FAILED (1 problem(s))
```
Old last line: `metric validity table: FAILED (1 problem(s))`  
New last line: `metric validity table: FAILED (1 problem(s))`

### metric-validity-table / bad_interpretation

Old defect lines:
```text
a.three: card bad interpretation
metric validity table: FAILED (1 problem(s))
```
New defect lines:
```text
a.three: card bad interpretation
metric validity table: FAILED (1 problem(s))
```
Old last line: `metric validity table: FAILED (1 problem(s))`  
New last line: `metric validity table: FAILED (1 problem(s))`

### metric-validity-table / stale_long_unicode_line

Old defect lines:
```text
docs/lab/engineering/rounds/round6/metric-validity.md is stale (line 12: expected [| 2 | `a.two` | fam | éééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééé] committed [| 2 | `a.two` | fam | c2/line é | unchecked | none | k2 | diagnostic, not quality |]); run python -I scripts/metric_validity_table.py write
metric validity table: FAILED (1 problem(s))
```
New defect lines:
```text
docs/lab/engineering/rounds/round6/metric-validity.md is stale (line 12: expected [| 2 | `a.two` | fam | éééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééééé] committed [| 2 | `a.two` | fam | c2/line é | unchecked | none | k2 | diagnostic, not quality |]); run python -I scripts/metric_validity_table.py write
metric validity table: FAILED (1 problem(s))
```
Old last line: `metric validity table: FAILED (1 problem(s))`  
New last line: `metric validity table: FAILED (1 problem(s))`

### metric-validity-table / write_refused

Old defect lines:
```text
a.one: card missing
```
New defect lines:
```text
a.one: card missing
```
Old last line: `a.one: card missing`  
New last line: `a.one: card missing`

## role-toolsets-doc (replaces scripts/role_toolsets_doc.py)

| Case | Old exit | New exit | Old defects | New defects | Same defect lines | Same output | Bytes equal |
|---|---|---|---|---|---|---|---|
| current-tree | 0 | 0 | 1 | 1 | yes | yes | - |
| write-bytes | 0 | 0 | 1 | 1 | yes | yes | yes (10747 bytes) |
| clean | 0 | 0 | 1 | 1 | yes | yes | - |
| stale_doc | 1 | 1 | 1 | 1 | yes | yes | - |
| missing_doc | 1 | 1 | 1 | 1 | yes | yes | - |
| provider_role_without_rationale | 1 | 1 | 1 | 1 | yes | yes | - |
| offline_role_with_tools | 1 | 1 | 1 | 1 | yes | yes | - |
| rationale_for_unknown_role | 1 | 1 | 1 | 1 | yes | yes | - |

### role-toolsets-doc / current-tree

Old defect lines:
```text
role toolsets doc: OK
```
New defect lines:
```text
role toolsets doc: OK
```
Old last line: `role toolsets doc: OK`  
New last line: `role toolsets doc: OK`

### role-toolsets-doc / write-bytes

Old defect lines:
```text
wrote C:\Users\rpanc\AppData\Local\Temp\mg862_parity_jderxmsk\rtd\write-bytes\X\role-toolsets.md
```
New defect lines:
```text
wrote C:\Users\rpanc\AppData\Local\Temp\mg862_parity_jderxmsk\rtd\write-bytes\X\role-toolsets.md
```
Old last line: `wrote C:\Users\rpanc\AppData\Local\Temp\mg862_parity_jderxmsk\rtd\write-bytes\X\role-toolsets.md`  
New last line: `wrote C:\Users\rpanc\AppData\Local\Temp\mg862_parity_jderxmsk\rtd\write-bytes\X\role-toolsets.md`

### role-toolsets-doc / clean

Old defect lines:
```text
role toolsets doc: OK
```
New defect lines:
```text
role toolsets doc: OK
```
Old last line: `role toolsets doc: OK`  
New last line: `role toolsets doc: OK`

### role-toolsets-doc / stale_doc

Old defect lines:
```text
FAIL: C:\Users\rpanc\AppData\Local\Temp\mg862_parity_jderxmsk\rtd\stale_doc\X\role-toolsets.md is stale; run `python -I scripts/role_toolsets_doc.py write --exe ...`
```
New defect lines:
```text
FAIL: C:\Users\rpanc\AppData\Local\Temp\mg862_parity_jderxmsk\rtd\stale_doc\X\role-toolsets.md is stale; run `python -I scripts/role_toolsets_doc.py write --exe ...`
```
Old last line: `FAIL: C:\Users\rpanc\AppData\Local\Temp\mg862_parity_jderxmsk\rtd\stale_doc\X\role-toolsets.md is stale; run `python -I scripts/role_toolsets_doc.py write --exe ...``  
New last line: `FAIL: C:\Users\rpanc\AppData\Local\Temp\mg862_parity_jderxmsk\rtd\stale_doc\X\role-toolsets.md is stale; run `python -I scripts/role_toolsets_doc.py write --exe ...``

### role-toolsets-doc / missing_doc

Old defect lines:
```text
FAIL: C:\Users\rpanc\AppData\Local\Temp\mg862_parity_jderxmsk\rtd\missing_doc\X\role-toolsets.md unreadable ([Errno 2] No such file or directory: 'C:\\Users\\rpanc\\AppData\\Local\\Temp\\mg862_parity_jderxmsk\\rtd\\missing_doc\\X\\role-toolsets.md')
```
New defect lines:
```text
FAIL: C:\Users\rpanc\AppData\Local\Temp\mg862_parity_jderxmsk\rtd\missing_doc\X\role-toolsets.md unreadable ([Errno 2] No such file or directory: 'C:\\Users\\rpanc\\AppData\\Local\\Temp\\mg862_parity_jderxmsk\\rtd\\missing_doc\\X\\role-toolsets.md')
```
Old last line: `FAIL: C:\Users\rpanc\AppData\Local\Temp\mg862_parity_jderxmsk\rtd\missing_doc\X\role-toolsets.md unreadable ([Errno 2] No such file or directory: 'C:\\Users\\rpanc\\AppData\\Local\\Temp\\mg862_parity_jderxmsk\\rtd\\missing_doc\\X\\role-toolsets.md')`  
New last line: `FAIL: C:\Users\rpanc\AppData\Local\Temp\mg862_parity_jderxmsk\rtd\missing_doc\X\role-toolsets.md unreadable ([Errno 2] No such file or directory: 'C:\\Users\\rpanc\\AppData\\Local\\Temp\\mg862_parity_jderxmsk\\rtd\\missing_doc\\X\\role-toolsets.md')`

### role-toolsets-doc / provider_role_without_rationale

Old defect lines:
```text
FAIL: newbie: no rationale
```
New defect lines:
```text
FAIL: newbie: no rationale
```
Old last line: `FAIL: newbie: no rationale`  
New last line: `FAIL: newbie: no rationale`

### role-toolsets-doc / offline_role_with_tools

Old defect lines:
```text
FAIL: revision_specialist: offline role with tools
```
New defect lines:
```text
FAIL: revision_specialist: offline role with tools
```
Old last line: `FAIL: revision_specialist: offline role with tools`  
New last line: `FAIL: revision_specialist: offline role with tools`

### role-toolsets-doc / rationale_for_unknown_role

Old defect lines:
```text
FAIL: orchestrator: rationale for an unknown role
```
New defect lines:
```text
FAIL: orchestrator: rationale for an unknown role
```
Old last line: `FAIL: orchestrator: rationale for an unknown role`  
New last line: `FAIL: orchestrator: rationale for an unknown role`

## daw-reaper-reports (replaces scripts/daw/reaper_report_compare.py, tests/oracles/smf_reader_independent.py)

| Case | Old exit | New exit | Old defects | New defects | Same defect lines | Same output | Bytes equal |
|---|---|---|---|---|---|---|---|
| current-tree | 0 | 0 | 129 | 129 | yes | yes | - |
| current-tree-reaper-20261201T2020Z | 0 | 0 | 97 | 97 | yes | yes | - |
| current-tree-reaper-20261201T2140Z | 0 | 0 | 31 | 31 | yes | yes | - |
| write-bytes | 0 | 0 | 5 | 5 | yes | yes | yes (9637 bytes) |
| note_count_changed | 1 | 1 | 6 | 6 | yes | yes | - |
| pitch_changed | 1 | 1 | 6 | 6 | yes | yes | - |
| first_note_moved | 1 | 1 | 6 | 6 | yes | yes | - |
| seconds_moved | 1 | 1 | 6 | 6 | yes | yes | - |
| channels_changed | 1 | 1 | 6 | 6 | yes | yes | - |
| program_changed | 1 | 1 | 6 | 6 | yes | yes | - |
| controller_changed | 1 | 1 | 6 | 6 | yes | yes | - |
| pitch_bend_count | 1 | 1 | 6 | 6 | yes | yes | - |
| tempo_changed | 1 | 1 | 6 | 6 | yes | yes | - |
| meter_changed | 1 | 1 | 6 | 6 | yes | yes | - |
| extra_time_signature | 1 | 1 | 6 | 6 | yes | yes | - |
| marker_renamed | 1 | 1 | 6 | 6 | yes | yes | - |
| region_ignored | 0 | 0 | 5 | 5 | yes | yes | - |
| track_renamed | 1 | 1 | 6 | 6 | yes | yes | - |
| empty_track_added | 1 | 1 | 6 | 6 | yes | yes | - |
| item_end_info | 0 | 0 | 5 | 5 | yes | yes | - |
| sha_mismatch | 1 | 1 | 5 | 5 | yes | yes | - |
| missing_report | 1 | 1 | 5 | 5 | yes | yes | - |
| stale_comparison | 1 | 1 | 6 | 6 | yes | yes | - |
| crlf_comparison_passes | 1 | 1 | 6 | 6 | yes | yes | - |
| v1_known_finding_accepted | 0 | 0 | 12 | 12 | yes | yes | - |
| v2_finding_differs | 1 | 1 | 7 | 7 | yes | yes | - |
| newest_run_version_1 | 1 | 1 | 7 | 7 | yes | yes | - |
| no_run_directories | 1 | 1 | 1 | 1 | yes | yes | - |

### daw-reaper-reports / current-tree

129 old / 129 new defect lines (digests f98b22de4fb98a15 / f98b22de4fb98a15); first 10 old lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-tempo-meter__full_composition.mid: same_key_overlaps info - lead: 2 same-key overlapping note pairs in the file; pad: 18 same-key overlapping note pairs in the file
bundle-tempo-meter__tracks__01_drums.mid: item_end info - drums: item ends at 80 QN, End Of Track at 84.0 QN
bundle-tempo-meter__tracks__01_drums.mid: item_end info - drums: item ends at 80 QN, End Of Track at 84.0 QN
bundle-tempo-meter__tracks__01_drums.mid: track_names finding - track names REAPER ['Tempo meter check'] vs file ['drums']
bundle-tempo-meter__tracks__02_bass.mid: item_end info - bass: item ends at 80 QN, End Of Track at 84.0 QN
bundle-tempo-meter__tracks__02_bass.mid: item_end info - bass: item ends at 80 QN, End Of Track at 84.0 QN
bundle-tempo-meter__tracks__02_bass.mid: track_names finding - track names REAPER ['Tempo meter check'] vs file ['bass']
bundle-tempo-meter__tracks__03_lead.mid: item_end info - lead: item ends at 81 QN, End Of Track at 84.0 QN
```
Old last line: `daw_reaper_reports: OK`  
New last line: `daw_reaper_reports: OK`

### daw-reaper-reports / current-tree-reaper-20261201T2020Z

97 old / 97 new defect lines (digests 5c6770954a8ab77d / 5c6770954a8ab77d); first 10 old lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-tempo-meter__full_composition.mid: same_key_overlaps info - lead: 2 same-key overlapping note pairs in the file; pad: 18 same-key overlapping note pairs in the file
bundle-tempo-meter__tracks__01_drums.mid: item_end info - drums: item ends at 80 QN, End Of Track at 84.0 QN
bundle-tempo-meter__tracks__01_drums.mid: track_names finding - track names REAPER ['Tempo meter check'] vs file ['drums']
bundle-tempo-meter__tracks__02_bass.mid: item_end info - bass: item ends at 80 QN, End Of Track at 84.0 QN
bundle-tempo-meter__tracks__02_bass.mid: track_names finding - track names REAPER ['Tempo meter check'] vs file ['bass']
bundle-tempo-meter__tracks__03_lead.mid: item_end info - lead: item ends at 81 QN, End Of Track at 84.0 QN
bundle-tempo-meter__tracks__03_lead.mid: same_key_overlaps info - lead: 2 same-key overlapping note pairs in the file
bundle-tempo-meter__tracks__03_lead.mid: track_names finding - track names REAPER ['Tempo meter check'] vs file ['lead']
bundle-tempo-meter__tracks__04_pad.mid: same_key_overlaps info - pad: 18 same-key overlapping note pairs in the file
```
Old last line: `reaper reports: files=41 smf_export_version=1 unexplained_disagreements=0 recorded_findings=41`  
New last line: `reaper reports: files=41 smf_export_version=1 unexplained_disagreements=0 recorded_findings=41`

### daw-reaper-reports / current-tree-reaper-20261201T2140Z

Old defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-tempo-meter__tracks__01_drums.mid: item_end info - drums: item ends at 80 QN, End Of Track at 84.0 QN
bundle-tempo-meter__tracks__02_bass.mid: item_end info - bass: item ends at 80 QN, End Of Track at 84.0 QN
bundle-tempo-meter__tracks__03_lead.mid: item_end info - lead: item ends at 81 QN, End Of Track at 84.0 QN
bundle-tempo-meter__tracks__05_arpeggio.mid: item_end info - arpeggio: item ends at 80 QN, End Of Track at 84.0 QN
bundle-tempo-meter__tracks__06_chords.mid: item_end info - chords: item ends at 80 QN, End Of Track at 84.0 QN
bundle-trance-104__full_composition.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
bundle-trance-104__tracks__01_drums.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
bundle-trance-104__tracks__03_piano.mid: item_end info - piano: item ends at 577 QN, End Of Track at 640.0 QN
bundle-trance-104__tracks__04_lead.mid: item_end info - lead: item ends at 576 QN, End Of Track at 640.0 QN
bundle-trance-104__tracks__05_strings.mid: item_end info - strings: item ends at 576 QN, End Of Track at 640.0 QN
bundle-trance-104__tracks__07_arpeggio.mid: item_end info - arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
dnb-11.mid: item_end info - bass: item ends at 384 QN, End Of Track at 448.0 QN; lead: item ends at 381 QN, End Of Track at 448.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
prod-synthwave-default__prod-synthwave-default.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
prod-synthwave-keyswitch-lanes__prod-synthwave-keyswitch-lanes.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
prod-synthwave-keyswitch-lanes__stems__01-drums.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN
prod-synthwave-keyswitch-lanes__stems__02-bass.mid: item_end info - bass: item ends at 80 QN, End Of Track at 96.0 QN
prod-synthwave-keyswitch-lanes__stems__03-lead.mid: item_end info - lead: item ends at 81 QN, End Of Track at 96.0 QN
prod-synthwave-keyswitch-lanes__stems__05-arpeggio.mid: item_end info - arpeggio: item ends at 80 QN, End Of Track at 96.0 QN
prod-synthwave-keyswitch-lanes__stems__06-chords.mid: item_end info - chords: item ends at 80 QN, End Of Track at 96.0 QN
prod-tempo-meter__prod-tempo-meter.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
prod-tempo-meter__stems__01-drums.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN
prod-tempo-meter__stems__02-bass.mid: item_end info - bass: item ends at 80 QN, End Of Track at 96.0 QN
prod-tempo-meter__stems__03-lead.mid: item_end info - lead: item ends at 81 QN, End Of Track at 96.0 QN
prod-tempo-meter__stems__05-arpeggio.mid: item_end info - arpeggio: item ends at 80 QN, End Of Track at 96.0 QN
prod-tempo-meter__stems__06-chords.mid: item_end info - chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=41 smf_export_version=2 unexplained_disagreements=0 recorded_findings=0
synthwave-295.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
New defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-tempo-meter__tracks__01_drums.mid: item_end info - drums: item ends at 80 QN, End Of Track at 84.0 QN
bundle-tempo-meter__tracks__02_bass.mid: item_end info - bass: item ends at 80 QN, End Of Track at 84.0 QN
bundle-tempo-meter__tracks__03_lead.mid: item_end info - lead: item ends at 81 QN, End Of Track at 84.0 QN
bundle-tempo-meter__tracks__05_arpeggio.mid: item_end info - arpeggio: item ends at 80 QN, End Of Track at 84.0 QN
bundle-tempo-meter__tracks__06_chords.mid: item_end info - chords: item ends at 80 QN, End Of Track at 84.0 QN
bundle-trance-104__full_composition.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
bundle-trance-104__tracks__01_drums.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
bundle-trance-104__tracks__03_piano.mid: item_end info - piano: item ends at 577 QN, End Of Track at 640.0 QN
bundle-trance-104__tracks__04_lead.mid: item_end info - lead: item ends at 576 QN, End Of Track at 640.0 QN
bundle-trance-104__tracks__05_strings.mid: item_end info - strings: item ends at 576 QN, End Of Track at 640.0 QN
bundle-trance-104__tracks__07_arpeggio.mid: item_end info - arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
dnb-11.mid: item_end info - bass: item ends at 384 QN, End Of Track at 448.0 QN; lead: item ends at 381 QN, End Of Track at 448.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
prod-synthwave-default__prod-synthwave-default.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
prod-synthwave-keyswitch-lanes__prod-synthwave-keyswitch-lanes.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
prod-synthwave-keyswitch-lanes__stems__01-drums.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN
prod-synthwave-keyswitch-lanes__stems__02-bass.mid: item_end info - bass: item ends at 80 QN, End Of Track at 96.0 QN
prod-synthwave-keyswitch-lanes__stems__03-lead.mid: item_end info - lead: item ends at 81 QN, End Of Track at 96.0 QN
prod-synthwave-keyswitch-lanes__stems__05-arpeggio.mid: item_end info - arpeggio: item ends at 80 QN, End Of Track at 96.0 QN
prod-synthwave-keyswitch-lanes__stems__06-chords.mid: item_end info - chords: item ends at 80 QN, End Of Track at 96.0 QN
prod-tempo-meter__prod-tempo-meter.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
prod-tempo-meter__stems__01-drums.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN
prod-tempo-meter__stems__02-bass.mid: item_end info - bass: item ends at 80 QN, End Of Track at 96.0 QN
prod-tempo-meter__stems__03-lead.mid: item_end info - lead: item ends at 81 QN, End Of Track at 96.0 QN
prod-tempo-meter__stems__05-arpeggio.mid: item_end info - arpeggio: item ends at 80 QN, End Of Track at 96.0 QN
prod-tempo-meter__stems__06-chords.mid: item_end info - chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=41 smf_export_version=2 unexplained_disagreements=0 recorded_findings=0
synthwave-295.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
Old last line: `reaper reports: files=41 smf_export_version=2 unexplained_disagreements=0 recorded_findings=0`  
New last line: `reaper reports: files=41 smf_export_version=2 unexplained_disagreements=0 recorded_findings=0`

### daw-reaper-reports / write-bytes

Old defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=0 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
New defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=0 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
Old last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=0 recorded_findings=0`  
New last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=0 recorded_findings=0`

### daw-reaper-reports / note_count_changed

Old defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-tempo-meter__full_composition.mid: note_counts DIFFER - drums: notes REAPER 223 vs file 222
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
New defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-tempo-meter__full_composition.mid: note_counts DIFFER - drums: notes REAPER 223 vs file 222
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
Old last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0`  
New last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0`

### daw-reaper-reports / pitch_changed

Old defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
bundle-trance-104__tracks__02_bass.mid: pitch_range DIFFER - bass: pitch range REAPER 33..127 vs file 33..55
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
New defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
bundle-trance-104__tracks__02_bass.mid: pitch_range DIFFER - bass: pitch range REAPER 33..127 vs file 33..55
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
Old last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0`  
New last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0`

### daw-reaper-reports / first_note_moved

Old defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: first_note DIFFER - bass: first_note_qn REAPER 0.5 vs file 0.0020833333333333333
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
New defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: first_note DIFFER - bass: first_note_qn REAPER 0.5 vs file 0.0020833333333333333
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
Old last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0`  
New last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0`

### daw-reaper-reports / seconds_moved

Old defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
bundle-trance-104__tracks__02_bass.mid: last_note_end_sec DIFFER - bass: last_note_end_sec REAPER 1.25 vs file 269.9912109375
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
New defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
bundle-trance-104__tracks__02_bass.mid: last_note_end_sec DIFFER - bass: last_note_end_sec REAPER 1.25 vs file 269.9912109375
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
Old last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0`  
New last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0`

### daw-reaper-reports / channels_changed

Old defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
bundle-trance-104__tracks__02_bass.mid: note_channels DIFFER - bass: note channels REAPER [1, 3] vs file [0]
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
New defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
bundle-trance-104__tracks__02_bass.mid: note_channels DIFFER - bass: note channels REAPER [1, 3] vs file [0]
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
Old last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0`  
New last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0`

### daw-reaper-reports / program_changed

Old defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: programs DIFFER - drums: programs REAPER [(0, 0, 99)] vs file []
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
New defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: programs DIFFER - drums: programs REAPER [(0, 0, 99)] vs file []
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
Old last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0`  
New last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0`

### daw-reaper-reports / controller_changed

Old defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: controllers DIFFER - bass: CC20 REAPER count/first/last 1/0/1 vs file 1/0/0
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
New defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: controllers DIFFER - bass: CC20 REAPER count/first/last 1/0/1 vs file 1/0/0
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
Old last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0`  
New last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0`

### daw-reaper-reports / pitch_bend_count

Old defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: controllers DIFFER - drums: pitch_bend REAPER 3 vs file 0
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
New defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: controllers DIFFER - drums: pitch_bend REAPER 3 vs file 0
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
Old last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0`  
New last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0`

### daw-reaper-reports / tempo_changed

Old defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-tempo-meter__full_composition.mid: tempo DIFFER - REAPER marker at 0 QN has 102 BPM, file has 100.000000
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
New defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-tempo-meter__full_composition.mid: tempo DIFFER - REAPER marker at 0 QN has 102 BPM, file has 100.000000
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
Old last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0`  
New last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0`

### daw-reaper-reports / meter_changed

Old defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-tempo-meter__full_composition.mid: tempo DIFFER - meter at 0.0 QN REAPER 7/4 vs file 4/4
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
New defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-tempo-meter__full_composition.mid: tempo DIFFER - meter at 0.0 QN REAPER 7/4 vs file 4/4
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
Old last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0`  
New last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0`

### daw-reaper-reports / extra_time_signature

Old defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-tempo-meter__full_composition.mid: tempo DIFFER - REAPER time signature 5/8 at 3.5 QN not in the file
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
New defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-tempo-meter__full_composition.mid: tempo DIFFER - REAPER time signature 5/8 at 3.5 QN not in the file
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
Old last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0`  
New last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0`

### daw-reaper-reports / marker_renamed

Old defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-tempo-meter__full_composition.mid: markers DIFFER - markers REAPER [(0, 'Renamed'), (16, 'verse'), (48, 'chorus'), (72, 'outro')] vs file [(0.0, 'intro'), (16.0, 'verse'), (48.0, 'chorus'), (72.0, 'outro')]
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
New defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-tempo-meter__full_composition.mid: markers DIFFER - markers REAPER [(0, 'Renamed'), (16, 'verse'), (48, 'chorus'), (72, 'outro')] vs file [(0.0, 'intro'), (16.0, 'verse'), (48.0, 'chorus'), (72.0, 'outro')]
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
Old last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0`  
New last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0`

### daw-reaper-reports / region_ignored

Old defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=0 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
New defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=0 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
Old last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=0 recorded_findings=0`  
New last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=0 recorded_findings=0`

### daw-reaper-reports / track_renamed

Old defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-tempo-meter__full_composition.mid: track_names DIFFER - track names REAPER ['other', 'bass', 'lead', 'pad', 'arpeggio', 'chords'] vs file ['drums', 'bass', 'lead', 'pad', 'arpeggio', 'chords']
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
New defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-tempo-meter__full_composition.mid: track_names DIFFER - track names REAPER ['other', 'bass', 'lead', 'pad', 'arpeggio', 'chords'] vs file ['drums', 'bass', 'lead', 'pad', 'arpeggio', 'chords']
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
Old last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0`  
New last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0`

### daw-reaper-reports / empty_track_added

Old defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-tempo-meter__full_composition.mid: track_count DIFFER - empty REAPER tracks: ['empty']
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
New defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-tempo-meter__full_composition.mid: track_count DIFFER - empty REAPER tracks: ['empty']
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
Old last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0`  
New last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0`

### daw-reaper-reports / item_end_info

Old defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 12 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=0 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
New defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 12 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=0 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
Old last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=0 recorded_findings=0`  
New last line: `reaper reports: files=4 smf_export_version=2 unexplained_disagreements=0 recorded_findings=0`

### daw-reaper-reports / sha_mismatch

Old defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: input sha256 differs from manifest
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=3 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
New defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: input sha256 differs from manifest
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=3 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
Old last line: `reaper reports: files=3 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0`  
New last line: `reaper reports: files=3 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0`

### daw-reaper-reports / missing_report

Old defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: no REAPER report
reaper reports: files=3 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
New defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: no REAPER report
reaper reports: files=3 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
Old last line: `reaper reports: files=3 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0`  
New last line: `reaper reports: files=3 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0`

### daw-reaper-reports / stale_comparison

Old defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
comparison.json differs from the recomputed comparison
daw_reaper_reports: FAILED
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
New defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
comparison.json differs from the recomputed comparison
daw_reaper_reports: FAILED
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
Old last line: `daw_reaper_reports: FAILED`  
New last line: `daw_reaper_reports: FAILED`

### daw-reaper-reports / crlf_comparison_passes

Old defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
comparison.json differs from the recomputed comparison
daw_reaper_reports: FAILED
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
New defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
comparison.json differs from the recomputed comparison
daw_reaper_reports: FAILED
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
Old last line: `daw_reaper_reports: FAILED`  
New last line: `daw_reaper_reports: FAILED`

### daw-reaper-reports / v1_known_finding_accepted

Old defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
bundle-trance-104__tracks__02_bass.mid: track_names finding - track names REAPER ['trance-104'] vs file ['bass']
daw_reaper_reports: OK
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=1 unexplained_disagreements=0 recorded_findings=1
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=0 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
New defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
bundle-trance-104__tracks__02_bass.mid: track_names finding - track names REAPER ['trance-104'] vs file ['bass']
daw_reaper_reports: OK
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=1 unexplained_disagreements=0 recorded_findings=1
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=0 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
Old last line: `daw_reaper_reports: OK`  
New last line: `daw_reaper_reports: OK`

### daw-reaper-reports / v2_finding_differs

Old defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
bundle-trance-104__tracks__02_bass.mid: track_names DIFFER - track names REAPER ['trance-104'] vs file ['bass']
daw_reaper_reports: FAILED
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
New defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
bundle-trance-104__tracks__02_bass.mid: track_names DIFFER - track names REAPER ['trance-104'] vs file ['bass']
daw_reaper_reports: FAILED
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=2 unexplained_disagreements=1 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
Old last line: `daw_reaper_reports: FAILED`  
New last line: `daw_reaper_reports: FAILED`

### daw-reaper-reports / newest_run_version_1

Old defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
daw_reaper_reports: FAILED
newest run reaper-1 imports SMF export version 1; version 2 required
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=1 unexplained_disagreements=0 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
New defect lines:
```text
bundle-tempo-meter__full_composition.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
bundle-trance-104__tracks__02_bass.mid: item_end info - bass: item ends at 576 QN, End Of Track at 640.0 QN
daw_reaper_reports: FAILED
newest run reaper-1 imports SMF export version 1; version 2 required
prod-synthwave-cc-basic__prod-synthwave-cc-basic.mid: item_end info - drums: item ends at 80 QN, End Of Track at 96.0 QN; bass: item ends at 80 QN, End Of Track at 96.0 QN; lead: item ends at 81 QN, End Of Track at 96.0 QN; arpeggio: item ends at 80 QN, End Of Track at 96.0 QN; chords: item ends at 80 QN, End Of Track at 96.0 QN
reaper reports: files=4 smf_export_version=1 unexplained_disagreements=0 recorded_findings=0
trance-104.mid: item_end info - drums: item ends at 576 QN, End Of Track at 640.0 QN; bass: item ends at 576 QN, End Of Track at 640.0 QN; piano: item ends at 577 QN, End Of Track at 640.0 QN; lead: item ends at 576 QN, End Of Track at 640.0 QN; strings: item ends at 576 QN, End Of Track at 640.0 QN; arpeggio: item ends at 576 QN, End Of Track at 640.0 QN
```
Old last line: `daw_reaper_reports: FAILED`  
New last line: `daw_reaper_reports: FAILED`

### daw-reaper-reports / no_run_directories

Old defect lines:
```text
no REAPER run directories under C:\Users\rpanc\AppData\Local\Temp\mg862_parity_jderxmsk\reaper\no_runs
```
New defect lines:
```text
no REAPER run directories under C:\Users\rpanc\AppData\Local\Temp\mg862_parity_jderxmsk\reaper\no_runs
```
Old last line: `no REAPER run directories under C:\Users\rpanc\AppData\Local\Temp\mg862_parity_jderxmsk\reaper\no_runs`  
New last line: `no REAPER run directories under C:\Users\rpanc\AppData\Local\Temp\mg862_parity_jderxmsk\reaper\no_runs`

## daw-ableton-reports (replaces scripts/daw/ableton_report_compare.py)

| Case | Old exit | New exit | Old defects | New defects | Same defect lines | Same output | Bytes equal |
|---|---|---|---|---|---|---|---|
| current-tree | 0 | 0 | 2 | 2 | yes | yes | - |
| write-bytes | 0 | 0 | 1 | 1 | yes | yes | yes (7168 bytes) |
| note_changed | 1 | 1 | 2 | 2 | yes | yes | - |
| note_moved | 1 | 1 | 2 | 2 | yes | yes | - |
| note_count_changed | 1 | 1 | 2 | 2 | yes | yes | - |
| velocity_float_rounds | 0 | 0 | 1 | 1 | yes | yes | - |
| muted_note | 1 | 1 | 2 | 2 | yes | yes | - |
| tempo_changed | 0 | 0 | 2 | 2 | yes | yes | - |
| signature_changed | 0 | 0 | 2 | 2 | yes | yes | - |
| load_error | 1 | 1 | 2 | 2 | yes | yes | - |
| track_renamed_info | 0 | 0 | 2 | 2 | yes | yes | - |
| two_clips | 1 | 1 | 2 | 2 | yes | yes | - |
| track_missing | 1 | 1 | 5 | 5 | yes | yes | - |
| missing_comparison | 1 | 1 | 2 | 2 | yes | yes | - |
| stale_comparison | 1 | 1 | 2 | 2 | yes | yes | - |
| pending_run | 0 | 0 | 2 | 2 | yes | yes | - |
| missing_report | 1 | 1 | 2 | 2 | yes | yes | - |
| no_run_directories | 1 | 1 | 1 | 1 | yes | yes | - |

### daw-ableton-reports / current-tree

Old defect lines:
```text
ableton-20261202T0110Z: no Live reports (run pending)
daw_ableton_reports: OK
```
New defect lines:
```text
ableton-20261202T0110Z: no Live reports (run pending)
daw_ableton_reports: OK
```
Old last line: `daw_ableton_reports: OK`  
New last line: `daw_ableton_reports: OK`

### daw-ableton-reports / write-bytes

Old defect lines:
```text
ableton reports: files=3 unexplained_disagreements=0
```
New defect lines:
```text
ableton reports: files=3 unexplained_disagreements=0
```
Old last line: `ableton reports: files=3 unexplained_disagreements=0`  
New last line: `ableton reports: files=3 unexplained_disagreements=0`

### daw-ableton-reports / note_changed

Old defect lines:
```text
ableton reports: files=3 unexplained_disagreements=1
bundle-tempo-meter__full_composition.mid [session]: notes DIFFER - drums: 37 notes differ, first Live [36, 18.0, 0.125, 103] vs file [36, 16.0, 0.125, 102]
```
New defect lines:
```text
ableton reports: files=3 unexplained_disagreements=1
bundle-tempo-meter__full_composition.mid [session]: notes DIFFER - drums: 37 notes differ, first Live [36, 18.0, 0.125, 103] vs file [36, 16.0, 0.125, 102]
```
Old last line: `ableton reports: files=3 unexplained_disagreements=1`  
New last line: `ableton reports: files=3 unexplained_disagreements=1`

### daw-ableton-reports / note_moved

Old defect lines:
```text
ableton reports: files=3 unexplained_disagreements=1
bundle-tempo-meter__full_composition.mid [session]: notes DIFFER - drums: 1 notes differ, first Live [50, 78.5, 0.125, 87] vs file [50, 78.25, 0.125, 87]
```
New defect lines:
```text
ableton reports: files=3 unexplained_disagreements=1
bundle-tempo-meter__full_composition.mid [session]: notes DIFFER - drums: 1 notes differ, first Live [50, 78.5, 0.125, 87] vs file [50, 78.25, 0.125, 87]
```
Old last line: `ableton reports: files=3 unexplained_disagreements=1`  
New last line: `ableton reports: files=3 unexplained_disagreements=1`

### daw-ableton-reports / note_count_changed

Old defect lines:
```text
ableton reports: files=3 unexplained_disagreements=1
bundle-tempo-meter__full_composition.mid [session]: note_counts DIFFER - drums: notes Live 221 vs file 222
```
New defect lines:
```text
ableton reports: files=3 unexplained_disagreements=1
bundle-tempo-meter__full_composition.mid [session]: note_counts DIFFER - drums: notes Live 221 vs file 222
```
Old last line: `ableton reports: files=3 unexplained_disagreements=1`  
New last line: `ableton reports: files=3 unexplained_disagreements=1`

### daw-ableton-reports / velocity_float_rounds

Old defect lines:
```text
ableton reports: files=3 unexplained_disagreements=0
```
New defect lines:
```text
ableton reports: files=3 unexplained_disagreements=0
```
Old last line: `ableton reports: files=3 unexplained_disagreements=0`  
New last line: `ableton reports: files=3 unexplained_disagreements=0`

### daw-ableton-reports / muted_note

Old defect lines:
```text
ableton reports: files=3 unexplained_disagreements=1
bundle-tempo-meter__full_composition.mid [session]: muted DIFFER - drums: 1 muted notes
```
New defect lines:
```text
ableton reports: files=3 unexplained_disagreements=1
bundle-tempo-meter__full_composition.mid [session]: muted DIFFER - drums: 1 muted notes
```
Old last line: `ableton reports: files=3 unexplained_disagreements=1`  
New last line: `ableton reports: files=3 unexplained_disagreements=1`

### daw-ableton-reports / tempo_changed

Old defect lines:
```text
ableton reports: files=3 unexplained_disagreements=0
bundle-tempo-meter__full_composition.mid [arrangement]: tempo info - song tempo after load 87.5 (before 120.0) vs file's first tempo 100.000000 (2 tempo events)
```
New defect lines:
```text
ableton reports: files=3 unexplained_disagreements=0
bundle-tempo-meter__full_composition.mid [arrangement]: tempo info - song tempo after load 87.5 (before 120.0) vs file's first tempo 100.000000 (2 tempo events)
```
Old last line: `ableton reports: files=3 unexplained_disagreements=0`  
New last line: `ableton reports: files=3 unexplained_disagreements=0`

### daw-ableton-reports / signature_changed

Old defect lines:
```text
ableton reports: files=3 unexplained_disagreements=0
bundle-tempo-meter__full_composition.mid [session]: meter info - song signature after load [6, 8] vs file's first meter [4, 4] (2 meter events)
```
New defect lines:
```text
ableton reports: files=3 unexplained_disagreements=0
bundle-tempo-meter__full_composition.mid [session]: meter info - song signature after load [6, 8] vs file's first meter [4, 4] (2 meter events)
```
Old last line: `ableton reports: files=3 unexplained_disagreements=0`  
New last line: `ableton reports: files=3 unexplained_disagreements=0`

### daw-ableton-reports / load_error

Old defect lines:
```text
ableton reports: files=3 unexplained_disagreements=1
bundle-tempo-meter__full_composition.mid [session]: load DIFFER - browser item not found
```
New defect lines:
```text
ableton reports: files=3 unexplained_disagreements=1
bundle-tempo-meter__full_composition.mid [session]: load DIFFER - browser item not found
```
Old last line: `ableton reports: files=3 unexplained_disagreements=1`  
New last line: `ableton reports: files=3 unexplained_disagreements=1`

### daw-ableton-reports / track_renamed_info

Old defect lines:
```text
ableton reports: files=3 unexplained_disagreements=0
bundle-tempo-meter__full_composition.mid [session]: track_names info - Live ['Renamed', 'bass', 'lead', 'pad', 'arpeggio', 'chords'] vs file ['drums', 'bass', 'lead', 'pad', 'arpeggio', 'chords']
```
New defect lines:
```text
ableton reports: files=3 unexplained_disagreements=0
bundle-tempo-meter__full_composition.mid [session]: track_names info - Live ['Renamed', 'bass', 'lead', 'pad', 'arpeggio', 'chords'] vs file ['drums', 'bass', 'lead', 'pad', 'arpeggio', 'chords']
```
Old last line: `ableton reports: files=3 unexplained_disagreements=0`  
New last line: `ableton reports: files=3 unexplained_disagreements=0`

### daw-ableton-reports / two_clips

Old defect lines:
```text
ableton reports: files=3 unexplained_disagreements=1
bundle-tempo-meter__full_composition.mid [session]: track_count DIFFER - drums: 2 MIDI clips (expected 1)
```
New defect lines:
```text
ableton reports: files=3 unexplained_disagreements=1
bundle-tempo-meter__full_composition.mid [session]: track_count DIFFER - drums: 2 MIDI clips (expected 1)
```
Old last line: `ableton reports: files=3 unexplained_disagreements=1`  
New last line: `ableton reports: files=3 unexplained_disagreements=1`

### daw-ableton-reports / track_missing

Old defect lines:
```text
ableton reports: files=3 unexplained_disagreements=3
bundle-tempo-meter__full_composition.mid [session]: note_counts DIFFER - drums: notes Live 160 vs file 222; bass: notes Live 114 vs file 160; lead: notes Live 48 vs file 114; pad: notes Live 256 vs file 48; arpeggio: notes Live 240 vs file 256
bundle-tempo-meter__full_composition.mid [session]: notes DIFFER - drums: 160 notes differ, first Live [33, 25.00625, 0.46875, 97] vs file [36, 16.0, 0.125, 102]; bass: 114 notes differ, first Live [67, 1.497917, 0.472917, 90] vs file [33, 25.00625, 0.46875, 97]; lead: 48 notes differ, first Live [48, 24.00625, 7.8875, 59] vs file [67, 1.497917, 0.472917, 90]; pad: 48 notes differ, first Live [60, 31.239583, 0.175, 72] vs file [48, 24.00625, 7.8875, 59]; arpeggio: 240 notes differ, first Live [48, 24.252083, 0.372917, 72] vs file [60, 31.239583, 0.175, 72]
bundle-tempo-meter__full_composition.mid [session]: track_count DIFFER - Live has 5 tracks with MIDI clips, file has 6 tracks with notes
bundle-tempo-meter__full_composition.mid [session]: track_names info - Live ['bass', 'lead', 'pad', 'arpeggio', 'chords'] vs file ['drums', 'bass', 'lead', 'pad', 'arpeggio', 'chords']
```
New defect lines:
```text
ableton reports: files=3 unexplained_disagreements=3
bundle-tempo-meter__full_composition.mid [session]: note_counts DIFFER - drums: notes Live 160 vs file 222; bass: notes Live 114 vs file 160; lead: notes Live 48 vs file 114; pad: notes Live 256 vs file 48; arpeggio: notes Live 240 vs file 256
bundle-tempo-meter__full_composition.mid [session]: notes DIFFER - drums: 160 notes differ, first Live [33, 25.00625, 0.46875, 97] vs file [36, 16.0, 0.125, 102]; bass: 114 notes differ, first Live [67, 1.497917, 0.472917, 90] vs file [33, 25.00625, 0.46875, 97]; lead: 48 notes differ, first Live [48, 24.00625, 7.8875, 59] vs file [67, 1.497917, 0.472917, 90]; pad: 48 notes differ, first Live [60, 31.239583, 0.175, 72] vs file [48, 24.00625, 7.8875, 59]; arpeggio: 240 notes differ, first Live [48, 24.252083, 0.372917, 72] vs file [60, 31.239583, 0.175, 72]
bundle-tempo-meter__full_composition.mid [session]: track_count DIFFER - Live has 5 tracks with MIDI clips, file has 6 tracks with notes
bundle-tempo-meter__full_composition.mid [session]: track_names info - Live ['bass', 'lead', 'pad', 'arpeggio', 'chords'] vs file ['drums', 'bass', 'lead', 'pad', 'arpeggio', 'chords']
```
Old last line: `ableton reports: files=3 unexplained_disagreements=3`  
New last line: `ableton reports: files=3 unexplained_disagreements=3`

### daw-ableton-reports / missing_comparison

Old defect lines:
```text
comparison.json missing
daw_ableton_reports: FAILED
```
New defect lines:
```text
comparison.json missing
daw_ableton_reports: FAILED
```
Old last line: `daw_ableton_reports: FAILED`  
New last line: `daw_ableton_reports: FAILED`

### daw-ableton-reports / stale_comparison

Old defect lines:
```text
comparison.json differs from the recomputed comparison
daw_ableton_reports: FAILED
```
New defect lines:
```text
comparison.json differs from the recomputed comparison
daw_ableton_reports: FAILED
```
Old last line: `daw_ableton_reports: FAILED`  
New last line: `daw_ableton_reports: FAILED`

### daw-ableton-reports / pending_run

Old defect lines:
```text
ableton-a: no Live reports (run pending)
daw_ableton_reports: OK
```
New defect lines:
```text
ableton-a: no Live reports (run pending)
daw_ableton_reports: OK
```
Old last line: `daw_ableton_reports: OK`  
New last line: `daw_ableton_reports: OK`

### daw-ableton-reports / missing_report

Old defect lines:
```text
ableton reports: files=2 unexplained_disagreements=1
bundle-trance-104__tracks__02_bass.mid: no Live report
```
New defect lines:
```text
ableton reports: files=2 unexplained_disagreements=1
bundle-trance-104__tracks__02_bass.mid: no Live report
```
Old last line: `ableton reports: files=2 unexplained_disagreements=1`  
New last line: `ableton reports: files=2 unexplained_disagreements=1`

### daw-ableton-reports / no_run_directories

Old defect lines:
```text
no Ableton run directories under C:\Users\rpanc\AppData\Local\Temp\mg862_parity_jderxmsk\abl\no_runs
```
New defect lines:
```text
no Ableton run directories under C:\Users\rpanc\AppData\Local\Temp\mg862_parity_jderxmsk\abl\no_runs
```
Old last line: `no Ableton run directories under C:\Users\rpanc\AppData\Local\Temp\mg862_parity_jderxmsk\abl\no_runs`  
New last line: `no Ableton run directories under C:\Users\rpanc\AppData\Local\Temp\mg862_parity_jderxmsk\abl\no_runs`

