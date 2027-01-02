# Research: MG-4918

## R1. Where the options are checked

- Decision: the library checks them (src/generators/edit.cpp, the start of the region regeneration); the CLI only reads
  the values and passes them on.
- Rationale: one place for the rule; the variant panel (orchestration variant jobs) already passes the same members to
  the same spec, so all routes agree.
- Alternatives considered: checking in the CLI first (two copies of the rule, could drift).

## R2. Codes kept by the CLI

- Decision: `refusal()` in studio_part.cpp keeps `regen.bad_register` and `regen.context_conflict`, as it keeps
  `regen.context_required` and `regen.context_section` (MG-3852), with "; nothing was written".
- Rationale: FR-003; a script can tell a bad register from a wrong track.
- Alternatives considered: leaving them as `studio.validation.part` (loses the cause).

## R3. How a register value is read

- Decision: as a whole number with the command's `wholeNumber` (up to 6 digits); anything else is
  `studio.validation.part`; a number above 127 reaches the library and is `regen.bad_register`.
- Rationale: same as `--context-section`; the library owns the range.

## R4. How equality is shown

- Decision: the core check compares the event hash of `composeAlternatives` (one version, seed 7) with
  `edit::regenerateRegion` on a copy with the same spec, for motif only, register only and both, and checks that the
  register request differs from the context arm alone (so a dropped option is caught). The CLI test checks the same
  difference through the real binary, repeatability, the refusals and that a plain request has no new members.
- Rationale: the lead's decision ("equal event hashes as the test"); matches MG-3852.
