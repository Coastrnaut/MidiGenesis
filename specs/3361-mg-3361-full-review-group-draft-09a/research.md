# Research: MG-3361

## R1 What to compare for a replay
- Decision: plan hash (sha256 of the reviewed plan text compiled), seed and build (version plus executable sha256).
- Rationale: these three decide the compiled notes; the MIDI hash is a result, compared by the test (AC-1), not an
  input of the label.
- Alternatives: compare MIDI bytes to label (would hide drift, which MG-3372 reports).

## R2 Regenerate as an option of create
- Decision: `--regenerate` on `studio song create` with `--resume`.
- Rationale: the flow, its draft branch, consent and output rules already live there; a new command would repeat
  them.
- Alternatives: a new `studio song regenerate` command (more catalog surface, same work).

## R3 Trial labels (AC-3)
- Decision: split. One brief maps to one draft branch `song-<sha12>`; two trials of one prompt need a label in the
  branch name and the flow record, and status across branches.
