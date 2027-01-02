# Research: MG-5031

- Decision: add findings; leave the formula alone. Rationale: the rate is a frozen version-1 value with a recorded baseline. Alternative:
  pair by part in the rate; that metric exists already as voice.parallel_perfect_rate_v2.
- Decision: report under the same rule names, with a mark. Rationale: for a reader it is the same fault. Alternative: a new rule name; the
  merge warnings and the report would each need a new case.
- Decision: only when the same number of notes sounds at both onsets. Rationale: the rate skips the other places, and a part that enters
  or rests is another question.
- Checked on the notes of the 24 reference songs (both seeds that the tests use): main-12 has 8 such places, for example D5 to A3 over
  D3 to A2 at tick 2880; no other song has one. The build has to confirm it.
