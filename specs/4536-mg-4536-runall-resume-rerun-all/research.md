# Research: MG-4536

## R1 Where the choice comes from on resume
- Decision: read `rerun_all` from `<run folder>/plan.json` before `plan()` is called, after the preflight and the
  spend-stream lock (runall.cpp:304-325), and plan with that value.
- Rationale: plan.json is the stopped run's own record of its plan (runall.cpp:186 writes `rerun_all`); the journal's
  plan stage output hash is over these bytes, so equal bytes mean the plan stage and every entry are reused.
- Alternatives: allow `--resume --rerun-all` (rejected: the operator could resume with a different choice and lose
  work the other way; FR-006 keeps exit 2); store the choice in the journal (rejected: a new record kind changes
  MG-950's journal format).

## R2 Refusal
- Decision: exit 7, code `evidence.refused.plan_unreadable`, message naming plan.json, raised before the journal is
  opened and before `.tmp` removal.
- Rationale: matches other run-all refusals (`evidence.refused.skipped_record`, exit 7); nothing is removed.
- Missing field: false (runs written before the field existed could not be resumed with rerun_all anyway).

## R3 Registry change
- Decision: unchanged (MG-971 JRS-013: plan stage inputs differ, every stage re-runs, exit 0). The journal tests of
  tests/r6/pipeline/resume are not registered on this branch, so the new test checks this case itself.

## R4 Stop point
- `killPoint(event:stage)` fires before the journal record is written (journal.cpp:165). Entries of one wave start
  together and their `done` records are appended in order, so stopping at `done:E82` leaves `done:E81` written and
  E82 unfinished. The index of that point is read from an uninterrupted reference run (`--test-pause-at 0`).
