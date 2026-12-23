# Research: where the number belongs, and what keeps old bytes

## R1 Why the sentence is missing

- Finding: the sentence is made by the counted-metre text, which fills the slot `<<METRE>>`. The two harness sheets
  have `<<BRIEF>>`, `<<FORMAT>>` and `<<EXAMPLE>>` only (`resources/factory/guides/harness-funk-prompt.md`,
  `harness-industrial-prompt-pool.md`). The short create request is the brief text alone. Both therefore carry
  `Tempo: 88 bpm (felt)` and the guide's "quarter notes per minute", and never the product 132.
- The six fresh sheets have the slot and were right already.

## R2 Decision: put the number into the brief text

- Rationale: the brief is in every request, so one change covers all sheets, also future ones. No sheet hash changes.
- Alternatives: a `<<METRE>>` slot in the harness sheets (changes the wording Music compares, forbidden here); a text
  added at assembly only when the slot is missing (the short create request has no assembly; and the text would depend
  on two things).

## R3 Decision: the version is stored in the brief

- Runs, reruns and interleaves read the pool again, assemble again and compare with the hash the plan pinned. If the
  program decided the text, an update would break every approved plan over a pool with a compound brief.
- Stored in the brief, the version enters the brief hash, the pool hash and each request hash. A new text can only
  reach a plan through a new pool file, and that plan has another hash and needs its own approval.
- Alternatives: a new brief schema `mg.factory.brief/2` (would change every 4/4 brief too); an option of `factory plan`
  (a person could forget it, and a rerun would need it again).

## R4 Decision: absent means the old text, for ever

- A pool written before this change can't say which text it wants. Absent must stay the old one, so that its plans run.
- An older program that reads a new pool leaves the field out of its hash, finds a mismatch and refuses. That is safe.

## R5 Decision: rounding

- 1.5 times an odd tempo ends in .5. The fresh sheets round halves up (101 gives 152). The same number is used, so that
  a sheet with both texts never contradicts itself. The error is at most a third of a felt beat per minute.

## R6 Decision: compare with the built song, not the TEMPO line

- The header TEMPO is only one way to set the first speed: a tempo line in bar 1 of the first section and a MAP line
  override it. The built song's first tempo and metre events are what the listener hears. The event stores microseconds
  per quarter; the speed is read back rounded to a hundredth, which is exact for whole numbers in the allowed range.
- A 4/4 chart with triplets at the felt number is right and gets no remark, because its first metre isn't compound.

## R7 Decision: a remark never holds

- A hold would stop songs that are in people's hands, and the ledger asks for a remark. It is not in `reasons`, so the
  state and the exit code can't change.
- The re-proof compares every field of a record. It is therefore told what the archive knew: an archive without a remark
  is proved without a known request, one with a remark with the same numbers.

## Limits

Whether the line changes what models write isn't known. Research measures it on the next paid set.
