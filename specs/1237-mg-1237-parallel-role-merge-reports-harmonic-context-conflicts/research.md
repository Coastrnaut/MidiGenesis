# Research: MG-1237

## Decision 1: where the rule lives
- Decision: in the single writer of `runParallelBatch`, after the overlap rule and before the combined-draft check.
- Rationale: that is where merge decisions are already made in plan order; workers stay compute-only.
- Alternatives: a post-batch report pass (rejected: stale results would already be merged into the draft).

## Decision 2: what "harmonic context" means for note-patch results
- Decision: results of harmony/form roles (or a job's explicit declaration) change harmonic context over the bars
  their footprint touches (note cells and chord bars). Role results cannot edit chord events directly (MG-362 patches
  are note patches), so a harmony change in a batch is a change to a harmony part's notes.
- Alternatives: pitch-class analysis of every result (rejected: needs a chord estimate per bar, fragile, and AC-1 is
  about who changed the harmony, not whether the new notes clash).

## Decision 3: percussion exemption
- Decision: a dependent result whose footprint touches only tracks on the GM percussion channel is never stale.
- Rationale: AC-2 asks for no flagging of unrelated pairs; drums do not depend on chords.

## Decision 4: digest stability
- Decision: add `kind` and `context_bars` to a job's digest object only for `context_stale` conflicts.
- Rationale: digests of every existing batch stay byte-identical (MG-375 reports reference them).
