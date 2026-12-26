# Research: MG-4998

## R1 Where the text is chosen
- Decision: in the window (`storeCandidates`), not in the core.
- Rationale: the core already returns `ws.store.io` and counts one request (firstStoreFails); only the window's text is
  wrong. Changing the core error would change MG-4400's recorded behaviour.
- Alternatives: a new core error code for "sent but unstored" (rejected: wider change, same information).

## R2 Counting arrived answers
- Decision: wrap `onAnswer` in the window's seam lambda and count calls before passing them on.
- Rationale: an answer handed over is one that came back; a request with no hand-over before the failure did not.
- Alternatives: infer from the error message (rejected: fragile).

## R3 Create button
- Decision: unchanged (spec clarification).

## R4 The plural case
- Decision: tested by slot severalSentStoreFails (T004a): earlier answers refused without being stored, the last one's
  store fails. If MG-4400's unfinished path takes it, the plural is MG-4400's text and this research note says so after
  the test log.
