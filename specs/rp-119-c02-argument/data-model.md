# Data model: Argument node C02

Base: `specs/rp-002-argument-nodes/data-model.md`.

- **Claim node C02** (`docs/lab/paper/argument-nodes/C02.md`): heading `## C02`, then six bold-labelled fields in order:
  1. **Final wording**: one sentence.
  2. **Warrant**: "C02, because" R1-R4, with the joint entailment.
  3. **Qualifiers**: scope limits: association not causation, trained models, copied hierarchies, lead-sheet upper
     layer, non-music R4.
  4. **Counterargument**: the register entry, plus rebuttal and/or concession.
  5. **Experiments**: X id, actual result, bearing (supports, limits or none), never quality.
  6. **Edges**: list of {to claim, relation: supports | depends on | qualifies | qualified by, justification,
     status: to confirm}.

  The fields are followed by a **Sources** note (excluded from the word count) naming the matrix rows, the
  counterarguments entries and the experiments.md sections.
- **Trace row** (scratch only, not committed): sentence id → source (matrix work_key, counterarguments line, or X
  section).

Constraints: the six fields total 275 words or fewer; a merged-but-unreviewed link is marked "(provisional)" and is
never the sole support of a statement.
