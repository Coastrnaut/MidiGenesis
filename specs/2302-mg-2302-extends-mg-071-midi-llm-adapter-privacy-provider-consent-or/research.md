# Research: MG-2302

## R1 Which run record?
- Decision: the phrase outcome record of `generatePhraseWithModel` (MG-066), the live text-to-MIDI model route.
- Rationale: the MG-071 adapter backend was removed by MG-138; the phrase route is where a model writes MIDI notes and where a
  mock provider's notes are applied today with only `engine = "mock"`.
- Alternatives: the proof-E run record (`mg.proof_e.run/1`, MG-3602) already has `mock` and `real_model` fields and belongs to
  another feature; the planner (`requestPlan`) writes no notes.

## R2 Where does the mark go?
- Decision: new record fields, not a log line, so existing log assertions are unchanged.

## R3 New schema literal?
- Decision: none (no JSON schema added), so the interface index is unchanged.
