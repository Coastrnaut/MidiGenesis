# Research: Argument node C18

## D1 Final wording
- **Decision**: one or two sentences distilled from `lit/C18.json` revised_claim: a shared album plan can encode and
  check explicit cross-track constraints (palette, transformed motifs, user-chosen order, duplication thresholds)
  that are measurable properties of real collections; it does not establish perceived album coherence, and no arc
  template is validated.
- **Rationale**: spec Clarifications; RQ18 blocked means no tested capability.
- **Alternatives**: the full revised claim (rejected: too long for the node budget).

## D2 Strongest counterargument
- **Decision**: claim-level counterargument in `lit/C18.json`: coherence may come mostly from production and performer
  identity (Kim et al.) and order effects are small or absent (Neto et al. 2025 random-control result; Kell and
  Tzanetakis key result), so constraint satisfaction does not establish perceived coherence. Response: concede
  perceived coherence; the claim is narrowed to encoding and checking.
- **Rationale**: defeats R1 and R3 if true, the most of any register entry; has music evidence.
- **Alternatives**: R4 detector unreliability (SSIMuse, FAD), rejected: it limits only R4 and is already answered by
  reporting detector error.

## D3 Experiments field
- **Decision**: "No X1-X7 run includes an album-level plan; RQ18 is blocked (no album layer in the product). X6 found
  `melody.motif_recurrence` invariant to tempo, velocity and transposition and lower after a pitch shuffle in 24/24
  pieces, within single pieces only."
- **Rationale**: `experiments.md` §1 and X6 table; `preregistration.json` blocked arm reason.

## D4 Edges
- **Decision**: depends on C01 (typed plan as the place where album constraints live); depends on C15 (motif plans and
  theme-recurrence measures); depends on C19 (similarity screening and its limits); qualified by C13 (metrics are
  diagnostics). C14 only if its revised claim supports trading consistency against diversity; otherwise dropped in
  the trace.
- **Rationale**: provisional P1 → P2 dependency plus reason-level dependencies; checked against revised claims read in
  Phase A (C01, C13, C14, C15, C19).

## D5 Pending links
- **Decision**: none cited as support; at most one "pending re-review" mention where it changes a concession (Choi et
  al. for R4's within-collection transfer, or Vall et al. for R3).
- **Rationale**: lead decision: closure counts only reviewed links.

## D6 Order of work
- **Decision**: write the node only after RP-106..RP-109 implement, from the final `lit/C18.json` and matrix.
