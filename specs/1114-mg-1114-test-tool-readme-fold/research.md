# Research: MG-1114

## R1 Prose or test input
- Decision: count record 1's rule (MG-1099 FR-013) plus the folder words `fixtures`, `planted`, `expected`, `golden`,
  `recorded`, `data` and "passed to a checker as input".
- Rationale: same rule as the count, so the fold and the count agree.

## R2 Readers at design time
- Finding: `tests/cli/studio/docs/docs.cmake` and `tests/cli/studio/core/studio_core_check.cpp` read
  `docs/cli/README.md` (public reference, MG-1113's scope, not a test README); `tests/cli/studio/corpus/corpus_cli.cmake`
  writes a planted `README.md` (test input). No test README reader found at the design base.

## R3 Provenance check without reading manual/
- Decision: CTest checks the fold table and the tree; the docs CI adapter checks section bodies.
- Rationale: CLAUDE.md (owner 2026-12-09): documentation is never a build or test step and no test reads `manual/`.
- Alternatives: a CTest test reading `manual/` (rejected: violates the docs rule).

## R4 Licence-bearing SOURCE files
- Decision: provenance facts folded verbatim; if a licence requires the notice beside the file, it stays as a
  non-prose notice data file and is listed.
