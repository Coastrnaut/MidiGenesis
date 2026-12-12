# Chore: batch ledger edits (`allocate --from-tsv`, `amend-acceptance`, `note`)

Lead tooling chore of 2026-12-12, branch `chore/mg-ledger-batch-amend`. It has no MG id: it changes only the ledger
tool and its tests, so this note stands in for a `specs/` folder.

## Why

The owner's full review needs about 1,700 ledger edits. Each `mg_ledger allocate --apply` or `set` call loads the
whole ledger (about 6 MB), checks it twice and writes it again. Run one by one, the edits take 3 to 4 hours.

## What

- `mg_ledger allocate --from-tsv FILE [--apply]` reads one entry per row (tab-separated: key, name,
  slug, deps, scope, acceptance, note, and an optional phase that defaults to `Backlog`). It loads the ledger once,
  gives every row its id, checks every row and writes once. It prints `key<TAB>id` for each row.
- `mg_ledger amend-acceptance --from-tsv FILE [--apply]` reads rows of mg_id, mode (`add` or `replace`), ac_text and
  note. `add` appends ` | ac_text` to the record's acceptance and `replace` sets it. The note is added to the
  record's notes.
- `mg_ledger note --from-tsv FILE [--apply]` reads rows of id and note. Each row does what `mg_ledger set ID <its
  current state> --note NOTE` does today: it appends the note, fills `started_utc` from the bind when it is empty and
  sets `updated_utc`. Passed ids are allowed. The state and every other field stay as they are.
- Without `--apply`, all three commands are dry runs and write nothing.

## Rules

- **Same result as single calls.** A batch writes exactly what the same rows given one at a time to `allocate
  --apply` would write: the same ids in order, the same `ledger.json` and `docs/lab/engineering/backlog/plan.md`,
  and no other file. Since MG-3434 (one consolidated backlog) allocate raises the ledger's `backlog` count and writes
  no round manifest; `--manifest` is a usage error. A row may name an id given to an earlier row as a
  dependency. The single command shares the same check and plan-text code and behaves as before.
- **UTF-8 only.** A file with a line that is not valid UTF-8 (for example one saved as Windows-1252) is refused with
  the line number, and nothing is written.
- **Two runs at once.** Every command that writes the ledger takes one lock per ledger before it loads, so a second run
  waits (up to 10 minutes) and then works on the new ledger. The system frees the lock when a run ends, also after a
  crash. If the system cannot create the lock at all, the run says so at once. Just before every attempt to put a new
  file in place, the plan or the ledger is checked again. If another program changed it, the run refuses and leaves that
  text alone.
- **After a crash.** The ledger and the plan are always the old or the new file, never a part. If a run ended between
  the plan and the ledger, or a merge dropped the new records, `validate` and `allocate` report "plan ids without a
  ledger record" with the ids. They first wait for a run that is still writing and read both files again. To repair it,
  run `validate` again. If the message stays, look for a commit that has the records and restore them from it. Delete
  the entries from the plan file, and allocate them again, only when no commit has the records.
- **A fixed time is announced.** `MG_LEDGER_NOW` is for tests. A run that uses it prints a warning on stderr.
- **Dry runs check the same things.** Each dry run calls the validator, so it refuses what `--apply` would refuse.
- **All or nothing.** Any bad row (wrong field count, bad slug, unknown dependency, unknown id, bad mode, empty note,
  or a new validator problem) refuses the whole batch, and nothing is written.
- **Passed features stay closed.** `amend-acceptance` refuses a passed id and any id recorded on a gate (evidence or
  source_revision set), because a change to a passed feature is a new id (cycle-time rule 8). It never changes the
  state. It changes only the record's `acceptance` and `notes`. Allocated plan entries are never edited, so the record's notes say where an acceptance text came from.

## Tests

CTest `governance.ledger_batch` (`tests/ledger_cpp/planning/batch.cmake`) runs on copies of this checkout's
ledger and plan:

- Five rows given to one batch give the same files, byte for byte, as five single allocates, raise the backlog count
  by five and leave the round block and every round manifest (4, 5, 6 and 8) unchanged. The rows include
  a phase change and a dependency on an earlier row.
- The dry run, a batch with one bad row and a usage error write nothing.
- Three rows given to `note` (a passed id twice and an open id) give a ledger byte for byte equal to three single
  `set ID <state> --note` calls. The passed id keeps its state. An unknown id refuses the batch with nothing written.
- `amend-acceptance` refuses a passed id, a gate-recorded id and an unknown id. One bad row leaves the good rows
  unwritten. A good batch changes only `acceptance` and `notes`.
- A 500-row allocate and a 500-row amend are timed and the times are written to `timing.log` in the test's scratch
  folder. The target is under 30 s each; the test logs the times and does not fail on them.

CTest `governance.ledger_crash_safety` (`tests/ledger_cpp/planning/crash.cmake`) starts three writers at once, plants a
failed save and crashes, and tries the repair. On Windows it also holds the ledger and the plan open in another program,
which changes them while the write is being tried again; that change must stay. The switches that plant them (`MG_LEDGER_TEST_FAULT`,
`MG_LEDGER_TEST_RACE_FROM`, `MG_PLAN_TEST_RACE_FROM`) are refused unless the file's folder holds a file named
`mg_ledger_test_copy`, so they cannot touch the real ledger or plan.

The test uses copies of the live ledger rather than a small fixture, because allocation needs the real Round 8 plan
and append declaration. The existing `governance.r8_ledger_backlog` test does the same.
