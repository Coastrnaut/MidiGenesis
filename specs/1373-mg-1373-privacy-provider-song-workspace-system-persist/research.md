# Research: A reply saved before a crash is recovered without a resend (MG-1373)

Facts read from the worktree head (feat/spec-ahead-1).

## R1 - Where the crash window is

- **Factory runner**: record `sending` written before the send (factory_run.cpp:717, "FR-005: no record, no send");
  reply saved (~741), joined text saved (~753), record rewritten (~794). A crash between ~741 and ~794 leaves a valid
  saved reply and a `sending` record. The existing drill "kill-reply" (tests/core_standalone/factory_drills_check.cpp:360-375)
  plants exactly this with `failWriteAt = 2` and asserts cell 1 is not resent and gets a `recovery.json`.
- **Workspace request journal** (include/midigenesis/workspace/request_journal.h:5-10): `recordReceipt` stores the
  validated result and the attempt outcome in one store transaction; `recover()` marks dispatched attempts without a
  candidate uncertain and never dispatches. There is no moment with a durable reply and no checkpoint, so the journal is
  unchanged; its crash rule is covered by its existing tests.
- **Decision**: the feature lives in the factory run folder.

## R2 - Receipt placement and atomicity

- **Decision**: write `reply-receipt.json` with `saveJson` (atomic) after the join block and before `rec["class"]`;
  only for `oc.cls == "ok"`. It records `state` `held` when the turns could not be joined (code
  `factory.seam_unresolved`), else `replied`.
- **Rationale**: the receipt then implies that `reply.txt` (and `joined.txt` when named) were already saved; a crash
  between the reply and the receipt leaves no receipt and takes the old route (FR-007).
- **Alternatives**: rewriting the record twice (rejected: the record's "sending" state is what recovery keys on, and
  MG-3675 FR-005 keeps the record as written); putting the hash in `reply.txt`'s name (rejected: readers expect the name).

## R3 - Identity checks

- **Decision**: in this order, the first failure is the reason: `receipt_unreadable` (missing schema or unreadable),
  `run_id` (receipt vs record `run_id`, absent = absent; and vs `run-id.json`'s `run_id` when that file exists), `cell`,
  `attempt`, `request_hash` (vs record `request_sha256`), `reply_hash` (sha256 of `reply.txt`; missing file fails),
  `joined_hash` (only when the receipt names one), `route` (`route_actual` and `mock` vs the record).
- **Rationale**: these are the fields the record already carries before the send (factory_run.cpp:702-711), so a stale
  copy from another run, song, attempt or request cannot match.

## R4 - Spend booking

- **Decision**: unchanged arithmetic. `spendSoFar` counts any record without a settled budget at `cellWorstUsdEq`; a
  recovery never touches the record, so the attempt stays at the bound. Every recovery note says `"spend":
  "unknown_at_bound"`. The receipt's usage is informational.
- **Rationale**: the after-send usage reading (MG-3675 FR-004) never ran for a crashed attempt, so the real cost is not
  known; counting it at the bound keeps caps safe.

## R5 - Readers of recovery notes

- `cellStates` (factory_run.cpp:430-435) copies `state`, `class`, `code`, `next_action` from the note when the record is
  `sending`. Tests reading notes: factory_drills_check.cpp:348-352 (kill-send: state uncertain, code runner_gone — still
  true) and :371 (kill-reply: only existence — still true, its message text is updated); factory_watch_check.cpp:127.
  Added keys do not break value checks. MG-1333's end check (spec ahead) reads recovered attempts and the receipt.
- **Decision**: add keys; update the kill-reply drill's message to say "recovered, not resent".

## R6 - The receipt-unsaved seam

- **Decision**: `RunOptions::failReceiptWrite` (test only, default false) makes the receipt write fail; the runner logs
  `receipt_unsaved` and continues to the record rewrite.
