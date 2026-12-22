# Research: MG-2287

- Decision: deletion-based minimal conflict set (the standard "deletion filter" for minimal unsatisfiable subsets;
  Chinneck & Dravnieks 1991 style, textbook). Rationale: few named constraints (at most 5), each test is one exact check.
  Alternative: QuickXplain (rejected: no gain at 5 constraints).
- Decision: exact DFS rather than the beam for feasibility. Rationale: the beam can lose lines; a refusal must not blame
  constraints when a line exists.
- Decision: repeat pattern as per-position source index. Rationale: expresses repeated figures and ties without MGL syntax.
