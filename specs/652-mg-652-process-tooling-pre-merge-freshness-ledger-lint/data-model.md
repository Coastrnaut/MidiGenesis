# Data model: MG-652

- Ledger record (read-only here): `id`, `state`, `source_revision`, `spec_path`, `attempts`, `checks[].run_id`, `notes[]`,
  `started_utc`, optional `wording_note {note, source_revision, blobs{spec.md, plan.md}, utc}`.
- Start record `{spec_dir}/started.json`: `{"id": "MG-NNN", "started_utc": "<ISO-8601 UTC>"}`; written once; read by
  `ledger.py set|record|lint`.
- Amendment `specs/<feature>/amendments/NNN.md`: three-digit number; valid only when a `notes` entry contains
  `amendments/NNN.md`.
- Finding: `<CODE> <feature-id|-> <path|detail>`; codes STALE, UNTICKED, REOPEN-NO-REASON, ATTEMPT-NO-GATE,
  FROZEN-DRIFT, AMENDMENT-UNREFERENCED, NO-START, NO-REVISION, GENERATED-DRIFT.
- Test-name snapshot `tests/r6/process/test-names-before-split.txt`: one name per line, sorted, recorded from the Release
  configuration right before the split.
- State transitions checked: pass -> {pending, in_progress, blocked, failed} needs a new note; attempts n -> n+k needs a
  new run id.
