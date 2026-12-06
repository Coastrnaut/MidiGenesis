# Research: E05

- Decision: one check command, `studio plan lint`, for parse, semantic validation and lint. Rationale: it reports all
  three sources with located diagnostics in one call (diagnostic `source` parse|validation|lint|compile), as the paper's
  C05 check does. Alternative: separate parse-only and validate calls (rejected: no separate studio commands exist).
- Decision: patch path = `studio plan apply --replace --dry-run --input <song>`. Rationale: the path that applies a
  plan to a song; the dry run writes nothing, so items stay independent. Alternative: a persistent project per item
  (rejected: slower, same refusal path).
- Decision: edit classes chosen and pre-run on the slot build (all 24 songs per class): every invalid rule is rejected
  and every valid rule accepted on the development build, except that `METER 4/0` ends in `studio.internal` (exit 1),
  a product finding reported to the lead. The rules are frozen in contracts/e05-classes.md before the run of record.
- Decision: `stats.binomial_exact` (MG-721 API) for the exact p; Wilson from `stats.wilson`. MDE computed with the
  binomial pmf from math.comb in the analysis (not a statistics method call, a design figure).
