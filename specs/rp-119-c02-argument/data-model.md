# Data model: Argument node C02

Base: `specs/rp-002-argument-nodes/data-model.md` and the parent contract
`specs/rp-002-argument-nodes/contracts/argument-node.md`. Refreshed 2026-12-03 to match the delivered node (the
earlier `## C02` heading and "Final wording"/"Counterargument" labels are superseded; spec.md Clarifications,
"Checklist review 2026-12-03").

- **Claim node C02** (`docs/lab/paper/argument-nodes/C02.md`): sibling-node heading
  `### C02 (RP-119) - Hierarchical plans for long-form structure`, then six bullet lines with bold labels in order:
  1. **Claim (final):** the revised claim (from `lit/C02.json` revised_claim, after RP-139 and the review rounds).
  2. **Warrant:** "C02, because" R1-R4, with the joint entailment.
  3. **Qualifiers:** scope limits: association not causation, trained generators, few unreplicated studies,
     the lead-sheet upper layer of R1's one whole-song study, one-study clauses of R3, R4's acceptance-plus-retries
     gain.
  4. **Strongest counterargument:** the objection that would defeat the most reasons (since RP-139, the red team's),
     followed in the same line by **Response:** with the rebuttal and/or concession.
  5. **Experiments:** X id, actual result, bearing (supports, limits or none), never quality; states that no X
     compares plan-driven with flat generation.
  6. **Edges:** list of {to claim, relation: supports | depends on | qualifies | qualified by | relates to,
     justification}; asymmetries with other nodes are listed under Open items for the lead.

  Outside the six fields (excluded from the word count), in this order:
  - **Sources (outside the six fields).**: the matrix rows, counterarguments entries, experiments.md sections and
    `lit/C02.json` / `lit/redteam-C02.json` parts the node traces to.
  - **Red-team answers (RP-139; outside the six fields; ...)**: per finding, the answer type (a rebuttal, b narrower
    wording, c concession, d drop) and the action.
  - **Open items (outside the six fields).**: review-round outcomes applied, edge asymmetries left to the lead,
    unread sources, experiments that would answer the red team.
  - **Check:** the lead adversarial check status.
- **Trace row** (scratch only, not committed): sentence id → source (matrix work_key, counterarguments or red-team
  entry, X section, or revised claim).

Constraints: the six field lines total 275 words or fewer (target 250), counted by the RP-002 rule (six field lines,
bold labels included; heading, bullet markers, notes and Check excluded; dated note 2026-12-03, T042: replaces the
`wc -w` count between the heading and the **Sources** note, which counted the six bullet markers: 269 vs 263); a merged-but-unreviewed link is marked "(provisional)" and is never the
sole support of a statement.
