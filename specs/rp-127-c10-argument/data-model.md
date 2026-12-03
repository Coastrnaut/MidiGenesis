# Data model: Argument node C10

Base: `specs/rp-002-argument-nodes/data-model.md`.

- **Claim node C10** (`docs/lab/paper/argument-nodes/C10.md`): heading `## C10`, then six bold-labelled fields in order:
  1. **Final wording**: one sentence.
  2. **Warrant**: "C10, because" R1-R4, with the joint entailment.
  3. **Qualifiers**: scope limits: design rationale, not a measured MidiGenesis reduction; no privacy guarantee;
     reduction chiefly to non-provider parties and on declined or offline runs; local serving loopback-bound; all
     evidence non-music.
  4. **Counterargument**: the register entry, plus rebuttal and/or concession.
  5. **Experiments**: X id or arm, actual result, bearing (feasibility, none, deferred), never disclosure or quality
     evidence.
  6. **Edges**: list of {to claim, relation: supports | depends on | qualifies | qualified by | related to, justification,
     status: confirmed | flagged for the lead}.

  The fields are followed by a **Sources** note (excluded from the word count) naming the matrix rows, the
  counterarguments entries and the experiments.md sections.
- **Trace row** (scratch only, not committed): sentence id → source (matrix work_key, counterarguments line, or X
  section).

Constraints: the six fields total 275 words or fewer; a merged-but-unreviewed link is marked "(provisional)" and is
never the sole support of a statement.
