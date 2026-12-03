# Research: Argument node C02

## R1. Final wording

- **Decision**: Start from the revised claim in `lit/C02.json` and shorten it to one sentence of about 40 words or
  fewer. Draft: "Explicit hierarchical structure (a whole-song form or lead-sheet layer, given motifs, boundary
  timelines) is associated with better measured or rated long-form structural control in symbolic generation than flat
  or prompt-only generation; gains are not universal." The scope limits move to qualifiers.
- **Rationale**: The field budget is about 250 words; the qualifiers carry the limits.

## R2. Warrant

- **Decision**: Use the form "C02, because":
  - R1: a whole-song upper layer is associated with better whole-song structure;
  - R2: given motifs with named operations make recurrence controllable and measurable;
  - R3: explicit boundary positions restore cadential marking;
  - R4: an external validator catches plan errors the LLM misses.

  Jointly they cover the form, the material, the boundaries and plan correctness, the four places a long-form plan
  can fail.

## R3. Strongest counterargument

- **Decision**: "Structure can be learned implicitly" (counterarguments.md C02-R1 and C02-R2 entries: Museformer, Yin
  et al. 2023 parity, ChatMusician repeat signs; Jazz Transformer and Museformer-extension null results). If true, it
  defeats R1 and R2 and weakens R3, which is the most reasons of any entry.
- **Rebuttal/concession**:
  - Rebuttal: the claim is about *explicit control* (named, checkable targets), not about the only route to
    repetition. Yin et al.'s parity is limited to 30 s spans, and Museformer's prior is itself a fixed structural
    assumption.
  - Concession: labels given to flat generators did not help, the evidence is associative across trained models, and
    most hierarchies are copied from real songs.
- **Alternatives considered**: Self-Refine as the counterargument (it only defeats R4).

## R4. Bearing experiments

- **Decision**:
  - X6: motif_recurrence fell 24 of 24 and phrase_development fell 19 of 24 under pitch shuffle. These are construct
    checks only, and they bear on R2's "measurable".
  - X1: a fixed plan compiles identically (60 of 60 MGL pairs), so the plan is a stable target.
  - X2: structured briefs reached the requested preset 24 of 24 vs prose 6 of 24 (post hoc). Scored attributes were
    at ceiling, and adherence for LLM plans was not shown.
  - None compares hierarchical with flat generation, and none is listening or quality evidence.
- **Rationale**: Parent FR-005; spec clarification.

## R5. Edges

- **Decision**:
  - depends on C01: the typed plan is where the hierarchy lives and is checked (R4);
  - supports C17: section-level plans for full-song brief adherence;
  - supports C15: explicit motifs and harmonic context;
  - relates to C03: procedural engines realise plan layers without training;
  - qualified by C13: structure metrics are diagnostics.

  Each edge is flagged "to confirm" against the provisional P1 → P2 dependency.
- **Alternatives considered**: C16 (rhythm/expression). It is not a C02 edge; it is not motif-related in the current
  wording.

## Round 5 results (review-round5-C02, 2026-12-03)

- Node R3 warrant 'an explicit timeline made boundaries audible'; R4 red-team line 'detailed feedback in Blocksworld'; Open items round 5; 274 words in the six fields (wc -w between title and **Sources**). Claim-level review_response and wording_log entry in lit/C02.json. Edge asymmetries left to the lead.

- Design-file refresh (2026-12-03): contracts/c02-node.md, data-model.md and quickstart.md refreshed to match delivery: heading `### C02 (RP-119) - ...`, labels Claim (final), Warrant, Qualifiers, Strongest counterargument (with Response), Experiments, Edges; words counted between the heading and **Sources**, bold labels included.
