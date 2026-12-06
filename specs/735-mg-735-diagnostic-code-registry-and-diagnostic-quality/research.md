# Research: Diagnostic code registry and diagnostic-quality census (MG-735)

- Decision: score diagnostics on four mechanical fields (registered code, locator near the seeded span, message names
  the offending text, hint present). Rationale: Traver 2010 (doi:10.1155/2010/602570) and Becker et al. 2016/2019
  (doi:10.1080/08993408.2016.1225464, doi:10.1145/3344429.3372508) identify location, specificity and actionable
  guidance as the measurable properties of compiler error messages; a mechanical test avoids judgement. Alternatives: a
  rubric scored by a reader (rejected: no human step in Round 6).
- Decision: Wilson score interval (95%). Rationale: well-behaved for small n and rates near 0 or 1. Alternative: Wald
  interval (rejected: degenerate at 0 and 1).
- Decision: registry as a static C++ table verified by a source scan. Rationale: one source of truth in the Qt-free core,
  usable by later features (fix-its, taxonomy mining). Alternative: generate the registry from the sources (rejected:
  message templates and stages are not recoverable reliably from code text).
- Decision: reuse the MG-726 invalid mode as part of the seed set. Rationale: labelled grammar-level mutations already
  exist; hand-written seeds cover the codes the generator cannot produce.
