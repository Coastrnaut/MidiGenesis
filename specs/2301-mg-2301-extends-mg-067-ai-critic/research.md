# Research: MG-2301

## Decision 1: enforce at the keep step of the durable loop

- Decision: after the MG-219 round is measured and before it is kept, compare the notes starting in each exception bar
  of the base with those of the would-be kept version; any difference rolls the round back.
- Rationale: the round record is where the ask lives; no change to the critic (MG-216), the revision roles (MG-217) or
  the iteration (MG-219), so their passed tests and outputs stay unchanged.
- Alternatives: lock the exception notes for the revision (rejected: lock flags would need stripping from candidates and
  change what the critic reports as locked); drop findings in exception bars (rejected: FR-007, nothing hidden).

## Decision 2: note comparison

- Decision: per track (by track id), the sorted list of notes whose start lies in
  [barToTick(bar - 1), barToTick(bar - 1 + bars)) must be equal (all note fields).
- Rationale: the critic localizes by note start; full equality catches pitch, timing, velocity, additions and removals.

## Decision 3: serialisation

- Decision: `exceptions: [{bar, bars, reason}]` in the round record only when non-empty; read when present.
- Rationale: byte identity of old records (FR-005).

## Decision 4: resume

- Decision: when recorded rounds exist, `config.exceptions` must equal the first record's list, else
  `orch.critique.options` before anything is written.

## Decision 5: planted fault

- Decision: the check's bar oracle is applied to the candidates of the same loop run without exceptions (the passed
  MG-374 behaviour); it must report a changed exception bar.
