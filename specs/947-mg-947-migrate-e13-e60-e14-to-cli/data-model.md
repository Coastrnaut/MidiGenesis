# Data model: MG-947

## steps.json (mg.entry.steps/1, shared D2) per entry

- E13: `root`, `absent` (paths), `census_call`, `read_call`, `audit_call` (MG-909 call numbers or null), `figures`
  (object or null), `no_binaries`.
- E60: `root`, `cases_ok`, `workspaces`: [{song, import: {exit, envelope_none}, cases: [{case, info_call,
  snapshot_call, snapshot: {path, sha256} or null, intervening_call, target_call}]}], `no_binaries`.
- E14: `root`, `help_call`, `cells`: [{cell, runs: [{call, out: {path, sha256} or null}]}], `no_binaries`.

## Rows (outputs, as the old scripts)

- E13 provider-class row: provider, class, calls, with_result, cap_stops, refusals, malformed, usage_incomplete,
  stop_reasons (sorted), labels (sorted), by_source, cap_share.
- E60 case row: case, workspace, class, note_rank, status, committed, exit, error_code, refused (cases-result.json).
- E14 cell row: cell, exit, state, label, calls, documented, violations, repeats_identical, budget_reserved, form_check.

## Validation

- Recorded reads: MG-909 refusal order; kept files: sha256 match or `kept_file.hash_mismatch`.
- Required studio keys: exit 5 `entry.validation.missing_key` naming key and file (contract key census).
