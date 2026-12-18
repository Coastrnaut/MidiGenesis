# Data model: MG-3610 · F03 baseline evidence

All records are private files (see plan.md); this describes their shape only.

## Title row (cohort.csv, one per ID, 200 rows)

| Field group | Fields |
|---|---|
| Identity | id, title, installed_version (V2 or V3), lead_track, credit |
| Installed | installed_source_sha256, credited_midi_sha256, disk_hash_ok, installed_chart, installed_midi, baseline_status |
| Parent | parent_id, parent_version, parent_source_sha256, parent_midi_sha256 |
| Study | study_member, study parent and target source/MIDI digests, study_chart |
| Overlay | overlay, overlay take source/MIDI digests, overlay_chart, overlay_midi |
| Groups | timing_group, fixed_timing_max_span126, control |
| Renders | ck01_render, ck02_render, ck03_render, ck03_1_project, previous_v3_midi_sha256, ck03_render_kind |
| Checkpoint 03.1 | ck03_rpp_midi_items_sha256, ck03_1_rpp_midi_items_sha256, ck03_1_status |
| Unknowns | unknowns (always contains "sound evidence unknown") |

Rules: id unique; id sets of installed200, baselines and assignments equal; study ⊂ V2; overlay ⊂ study; controls are
the V3 titles and never a study parent; ck03_1_status never names a parent or install.

## Check record (checks.json)

rows, duplicates, id_sets_equal, v3 list, v2 count, study14 list, study_inside_v2, beyond_study_v2, overlay4, controls,
timing groups, render counts, ck03_1_render_folder_exists, mismatches, missing_files, field_issues.

## Strict recheck row (v3-check.md, v3-check-128.md)

id, lead, CHART V3, CHART delta, MIDI V2→V3 and delta, coverage/basis, known-term sets, attack counts, onset shifts,
chunk structure, bytes outside authorised spans, strict verdict, V3.1 comparison; decision-128 verdict
(creditable, creditable-pending-receipts, blocked) with reasons.

## State of a title at F03

`installed (V2|V3)` → `reported qualifier (V3 only, earlier receipt)` → `rechecked: creditable | pending receipts |
blocked`. F03 changes no state on disk; later items move titles only with new verified evidence.
