# Research: Argument node C05

No NEEDS CLARIFICATION remained; decisions record defaults.

## D1 Final wording source

- Decision: condense the revised claim in `lit/C05.json` to at most 60 words, keeping: "can"; evidence from text and
  code agents; untested for musical tools (softened only if CSyMR is counted after re-review); reversal for non-local
  edits; unreliable step attribution.
- Alternatives considered: keep the original short claim (rejected: overstates the evidence).

## D2 Warrant structure

- Decision: R1 (observations replace guessed facts: ReAct, CRITIC, Toolformer) + R3 (checks reject invalid proposals:
  SWE-agent guardrail, Self-Debug, Kamoi) remove two sources of unsupported diagnoses; R2 (bounded edits are
  mechanically applicable: SWE-agent, SWE-bench) makes proposals checkable; R4 (traces allow classification:
  ReAct, MAST, Who&When) lets the remaining errors be found. Together: fewer unsupported diagnoses survive to an
  accepted revision.

## D3 Strongest counterargument

- Decision: count reasons each register entry would defeat if true:
  - "tools add failure modes / do not prevent hallucinated or invalid actions" (ReAct search errors; ToolBeHonest,
    tau-bench if merged): R1, R3 (2) and the claim directly;
  - "gains come from extra information" (Kamoi Sec 5.1): R1, R3 (2);
  - "strict formats lower quality" / "diffs lose for non-local edits": R2 (1);
  - "attribution unreliable" (Who&When): R4 (1).
  Tie between the first two; neither has music evidence, so the tie-break goes to the one bearing on the claim itself:
  tool failure modes. Response: partial concession (typed registry rejects unknown tools and validates proposals, but
  misreading results is not prevented; measure per model, especially local Qwen).

## D4 Experiments

- X4: 80/80 refusals per fault class (stale, locked, invalid; invalid class 24/80 if only semantic codes count), no AI
  actor, single process: bears on R3's system-specific part only.
- RQ05 tool-grounded diagnosis arm: blocked (needs provider calls) — no experiment tests the core claim.
- P1a: Claude 31 and 36 role tool calls, Qwen 0; one run per cell, not confirmatory.
- X1-X3, X5-X7: do not bear.

## D5 Edges

- C05 depends on C07 (tool proposals are safe only because edits are transactional); C05 depends on C13 (diagnoses rest
  on metrics that are diagnostics, not quality); member of P3 with C04, C06.
