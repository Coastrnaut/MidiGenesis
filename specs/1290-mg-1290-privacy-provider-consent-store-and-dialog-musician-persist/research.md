# Research: MG-1290

## R1 Where the answer lives
Decision: a separate list in the same per-user store, bound to project id + consent anchor + origin. Rationale: one
store of record (MG-896), the anchor rule already stops a re-minted project id inheriting a song's answers. Alternatives:
inside the provider grant (MG-2530's `rights`), rejected: that is exactly the mixing the acceptance forbids; in the song
file, rejected: a portable archive would carry an answer the next person never gave.

## R2 Schema id
Decision: keep mg.consent.store/1 and write the list only when not empty. Rationale: older files keep their bytes and
older builds still read grants (load checks only `grants` and `imports`, consent_store.cpp:226). Cost: an older build
rewriting the file drops the answers (plan Complexity Tracking).

## R3 Source of the origin
Decision: `ai::sendrights::materialOf` on the head composition, in the CLI. Rationale: the same rule as MG-3449; mg_core
workspace need not link the ai library.

## R4 Planted faults
- F1 (send scope as proof of rights): a planted view rule that reports `answer: "yes"` whenever a song grant exists; the
  check records mock consent with no rights answer and expects `not_answered` -> the planted rule fails the check.
- F2 (asks but drops the answer): a planted writer that returns ok without calling update; the check reopens the store
  and expects the answer -> fails. The window question's own drop fault is
  planted in tests/gui/test_send_rights.cpp.
