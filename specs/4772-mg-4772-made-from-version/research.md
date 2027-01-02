# Research (MG-4772)

## R1: refuse or show a difference

- Decision: refuse, and put the difference in the refusal.
- Rationale: on these routes storing *is* replacing. The caller can send the same content without the argument when the loss is wanted.
- Alternative considered: store as a draft and let the promotion show it (MG-4737). That is what happens without the argument on the two
  assistant routes; with it, the sender has said enough to stop earlier.

## R2: how the version is named

- Decision: by the token that every read hands out (`w1-<number>-<hash>`, albums `a<number>-<hash>`); `rev_...` ids are taken too, because
  `studio` commands speak of versions by id.
- Rationale: a token names a version uniquely and the caller has it anyway.
- Alternative considered: writing the version into the score text. Rejected by the lead (12-25): it changes public text and hashes.

## R3: where the version is looked for

- Decision: in the first-parent history of the branch the content goes to, at most 1000 versions (the service's own limit), or in all album
  revisions. Not found means refused.
- Rationale: a version of another branch is not one the content of this branch grew from.

## R4: when two versions count as the same

- Decision: equal content hashes of the whole stored version.
- Rationale: covers undo and restore. A version that differs only in a lock counts as different; the refusal then names no notes.

## R5: order of the refusals

- Decision: an old token first (as today), then the made-from version.
- Rationale: existing callers and tests see the same code in the same case; the advice "read the song again" is the same.

## R6: routes without this argument

- `song.propose` with a candidate of a session: the program knows the version (MG-3953). `chart.patch` names it in the patch file.
- `midigenesis_ws reimport`: `--origin` of MG-4766.
- `midigenesis_ws import --into` starts a new branch and replaces nothing.
