# Research: MG-2601

- Decision: ridge regression with penalty 1.0 on standardized features, intercept unpenalized.
  Rationale: few takes (8..32) and correlated features; a fixed penalty keeps the solve unique and deterministic.
  Alternatives: ordinary least squares (singular with few takes), fitting Bradley-Terry with features directly (more
  code, needs the comparison list; the strengths already summarize it).
- Decision: prediction interval pred +/- 1.96 sqrt(s^2 + x'Cx), C = s^2 (X'X + P)^-1 with P = diag(0, 1, ..., 1).
  Rationale: the standard ridge approximation; positive width whenever s > 0. When s is 0 (perfect fit) the interval
  uses the mean MG-632 standard error of the takes as s, so it never has zero width.
  Alternatives: bootstrap (random, slower).
- Decision: order file parsed from its JSON with the factory schema string `mg.factory.order/1` checked locally (no
  dependency on src/ai). Rationale: mg_core analysis must not link the ai module; the format is small.
- Decision: bindings matched by take id and the order file's `position` value. Rationale: list order is not meaningful
  (clarification 3); the planted fault uses list order.
