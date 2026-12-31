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
- Finding (read 2026-12-26, src/orchestration/contextual_actions.cpp:800-845): a refused answer is kept
  (keepRefused raises `refused`), and the first failed store stops further requests (onAnswer returns the error). So
  "nothing kept" after a store failure means the failure came at the first answer: one request. Earlier refused answers
  make the action take MG-4400's unfinished path, whose text already counts the requests. Through a store failure the
  plural form cannot be reached today.
- Decision: no slot severalSentStoreFails. The plural wording stays in the code for a failed reply after several requests
  (onRequest counted N, nothing kept); it is not tested and is named here as a limitation.

## R5 Today's main (2026-12-31; replaces R2 and R4)
- Since MG-4448 an answer that can't be stored is handed to the window (`unfinished_`, `answerWaits()`), so R2's count isn't needed.
- Several requests can now end with nothing stored: refused answers are kept, and a later answer or the action's end meets a full disk (tests refusedBeforeUnstored, onlyRefusedEndNotRecorded). The plural is tested there.
- The number is `ContextProviderReply::requests` ("requests really sent"), not the count of started ones: MG-4740's last check can stop a started request before it leaves.
