# Contract: fullsong records and resume (`real_validation fullsong`)

## Checkpoint settings refusals (exit 2, before any chain, ledger, workspace or song file is touched)

| code | when |
|---|---|
| `real.checkpoint_settings_mismatch` | a recorded setting differs; the message names the first differing field |
| `real.checkpoint_settings_missing` | the file has content but no settings line first |
| `real.checkpoint_settings_invalid` | the first line is torn or unreadable, or a second settings line exists |

The checkpoint file is byte-unchanged on every refusal.

## Kill hook

`--kill-send N --kill-ms M` is a fullsong option only with `--mock yes` (exit 2 otherwise, `real.option_conflict`).

## Record

`result.json` gains `generation` and `final` (data-model.md); stop codes in `generation.error`: `real.song_cap`,
`budget.credit_gate`, `real.uncertain`, the wire guard's halt reason, `real.song_not_kept`. Exit 3 when a song could not
be kept. All earlier fields unchanged.

## Tests

| CTest | slot | covers |
|---|---|---|
| `fullsong.fsc_resume` | resume | US1, FR-001..FR-003, FR-008a (kill hook) |
| `fullsong.fsc_result_fields` | result_fields | US2, FR-004, FR-005 |
| `fullsong.fsc_kept_song` | kept_song | US3, FR-006, FR-007 |
| `fullsong.fsc_qualify_mock` | qualify_mock | US4 mock, FR-008 |
| `fullsong.fsc_qualify_local` | qualify_local | US4 local, FR-008 (skip 77 unless `MG1134_LOCAL_QUALIFY=1` and a loopback server answers) |
