# Research: MG-5012

## R1 Where the check goes
- Decision: after every existing refusal and after both texts are built, just before the writes.
- Rationale: FR-006 keeps all refusals in their order; the comparison needs the exact bytes this run would write.
- Alternatives: checking at the top (cannot compare bytes yet, would refuse a harmless repeat).

## R2 Same result again
- Decision: byte equality of both files means success with `written: false`, no write.
- Rationale: ruling 363 "refuse when either file exists and differs"; a repeat is not a difference. Not rewriting keeps the
  file times.

## R3 Both or neither
- Decision (revised 2026-12-26, judge finding and the merge with MG-4917): write the pair with MG-4917's shared
  `writeFilesTogether` (each file prepared in full beside its target, then put in place in order; on failure the earlier
  content comes back and new files are removed; the message says the truth). A test-only switch makes a named file's
  put-in-place fail (`listen.unblind_write_together`).
- Rationale: the first version wrote straight into the final file, so a full disk could leave a cut-off file, and the
  next run then refused it as "a different result".
- The earlier limitation (no test for a failing second write) is closed.

## R4 The new name
- Decision: `--save-as NAME` / `save_as`, NAME `[A-Za-z0-9_-]{1,40}`, not `results` or `counts`; files `results-NAME.csv`
  and `counts-NAME.json`.
- Rationale: names stay inside the key folder (no separators, no `..`), and a plain-name collision is impossible.

## R5 Exit status
- Decision: `studio.output.exists` (MG-4917's code, lead 2026-12-26) exits 7 like `listen.sheet_changed`; a bad NAME is `listen.usage` (exit 2 as today's
  usage refusal).
