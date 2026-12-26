# Research (MG-4929)

## R1: where merges are made

- Decision: the shared merge action and the merge window.
- Rationale: `song.merge`, `midigenesis_ws merge` and `studio branch merge` all call `runMergeAction`; the window stages and commits by itself.
  MG-1621's converge report says the window reaches the shared action; it does not (amendment there).

## R2: which part of a promotion's report

- Decision: the newer notes only.
- Rationale: a merge names stale parts itself (MG-3050), and MG-4737 FR-008 keeps that report as it is.

## R3: the second reading of the head

- Decision: closed here. The AI panel gives the version it checked to the import, and the store compares it under its lock. The script
  compares the version of the bridge through which it stores.
- Rationale: one comparison each; the store's own check then covers the whole time.
- The AI new song window and the propose probe write into a song that was just made, so they keep the head they read.
