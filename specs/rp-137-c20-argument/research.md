# Research: Argument node C20 (Phase 0)

## D1 Final wording

- Decision: start from the revised claim in `lit/C20.json` and shorten: "An openly documented platform with pinned
  artifacts, fixed interfaces and recorded evidence can make its deterministic offline results (seeded generation,
  MGL compilation, export, metrics) repeatable and auditable; LLM-dependent outputs are recorded, not reproduced."
  Adjust to RP-114..RP-117 outcomes and red-team verdicts.
- Rationale: "hybrid" in the base wording would imply the LLM half is reproducible (counterarguments.md C20; Atil et
  al. preprint).

## D2 Warrant structure

- Decision: R1 removes the measured leading failure source (Trisovic, Pimentel, Samuel); R2 lets a component's effect
  be isolated (mir_eval, Musgrave); R3 makes reported negative results narrow what may be claimed (Ferrari Dacrema,
  Melis, Musgrave); R4 lets outsiders inspect derivation (Pineau, Raji, Raff). Together: repeat (R1), compare (R2),
  delimit (R3), inspect (R4) = an instrument's minimum.
- Note: Musgrave et al. supports both R2 and R3; it is counted once in the warrant's evidence weight (stated in trace).

## D3 Strongest counterargument

- Decision: register lead entry (openness necessary not sufficient), conceded through scope, rebutted for the residual
  by X1 and R1; replaced if a red-team finding is stronger.

## D4 Experiments

- Decision: X1 72/72 and 60/60 byte-identical, one machine, fixed build, no perturbation; X7 negative result reported
  (R3 instance); X5 explanation corrected from re-captured warnings with the pinned binary (R4 instance); deviations 8
  and 9 conceded as own-trail gaps. Not cited: X2, X3, X4, X6.

## D5 Edges

- Decision: depends on C01 (C01-R3); supported by C09 (auditability); qualifies C11; related to C19 (per-work
  provenance) and C14 (X7); pillar P4 with C07, C08. C03 "depends on C20" checked and flagged if unclear.

## D6 RP-157 handling

- Decision: answer table in `trace.md` with columns finding id, reason, verdict, answer type (rebut/narrow/concede/drop),
  evidence, where answered. Absent findings → check line "awaiting RP-157" and status "implemented, blocked on RP-157".
