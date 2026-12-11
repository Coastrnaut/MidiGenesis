# Data model: MG-1097

## OwnerTaskRecord (tools/release/templates/owner_task.json)
- `schema` "mg.owner_task/1"; `task_id` one of AC01..AC05; `candidate` 40-hex; `time_min` number; `help` text;
  `kept_material` text; `frustration` text; `next_change` text; `outcome` completed | partial | declined.
- Binding: recorder owner; status `human_observed` when outcome completed or partial, `not_run` with "owner declined"
  when declined.

## HostReport (tools/release/templates/host_report.json)
- `schema` "mg.host_report/1"; `host` REAPER | Ableton Live; `host_version`; `os` (Ableton must be Windows);
  `smf_export_version` (must be 3); `steps` {import, edit, export, reimport} each ok | failed | skipped; `candidate`.
- Binding: recorder owner, kind host_report under midi_daw; any failed step gives `blocker`; version != 3 gives
  rejection (not human_observed).

## StarterReview (tools/release/templates/starter_review.json)
- `schema` "mg.starter_review/1"; `candidate`; `entries[]` {path, sha256, mg_version, seed, import_steps, verdict
  approved | rejected, note}.
- Rules: entries == installed sample list (by path); digest mismatch gives stale; a missing or rejected entry gives
  `blocker` naming the file.

## TechnicalBinding (per area)
- area, kind product_run, source log path(s), status from the log's result, attempts, rerun flag; offline_first_song
  uses the MG-1096 record (`journey.status` passed gives technical_pass).

## QualificationSummary (.autonomy/evidence/MG-1097/<sha>/summary.txt)
- header: candidate SHA, evaluation exit code; sections `qualified`, `technical only`, `missing human or host`,
  `unsupported scope`, `blocker`; each line `<area> <status> <reason>`; final line `qualification: areas=15 sha=<sha>`.

## ExpectedStatus (tests/governance/r8/qualification/expected_status.tsv)
- columns: set, area, expected_status, expected_reason_fragment (hand-written, reviewer not the author).
