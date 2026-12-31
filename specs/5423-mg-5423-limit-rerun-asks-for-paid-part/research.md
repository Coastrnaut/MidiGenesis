# Research: factory rerun asks for a paid part (MG-5423)

Read in the code on 2026-12-31 (feat/unlanded-u6, 5491219947). No outside source is needed.

## R1 Where the number of answers comes from

- Decision: `CellState::usageLimit` of MG-4745 (`usageLimitOf`): -1 not known, 0 refused before an answer, more: that many answers.
- Rationale: `factory status` and the studio's question already use it, and it reads older records too.
- Alternative: read `limit_answers` from the record. Rejected: older records don't have it, and status and the check could disagree.

## R2 One rule for page and runner

- Decision: `limitNeedsYes(const CellState&)`, true when a limit stopped the last try and the number isn't 0. The page's own condition is replaced by it.
- Alternative: the same condition written twice. Rejected: that is how the two came apart.

## R3 One check for both questions

- Decision: the function of MG-4409 is widened and renamed to `checkSecondPayment`; `RunOptions::acceptUncertain` stays as the yes for both.
- Rationale: the two looks, `--detach` and the dry run already call it, so nothing can be forgotten. MG-4409 isn't on main, so no caller outside this branch exists.
- Alternative: a second option field. Rejected: the person gives one yes, and every caller would have to set both.

## R4 Which refusal speaks

- A song is never both: with a limit on record the song has a known end. When a record is uncertain and names a limit all the same, the limit speaks, as on the page.
- A stored, complete answer speaks before both (MG-1373), as in MG-4409.

## R5 Existing reruns in tests that meet the new refusal

- core.factory_run: the four limit runs rerun a song with 0 answers; they stay without a yes and prove FR-006.
- test_factory_panel: the songs with 1 and with unknown answers are answered No; the Yes is new.
