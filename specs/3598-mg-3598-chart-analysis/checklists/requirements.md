# Specification Quality Checklist: MG-3598 Read-only chart analysis

**Created**: 2026-12-15 (after the code landed) | **Feature**: [spec.md](../spec.md)

Each item was checked against spec.md as it stands. Re-evaluated 2026-12-15 after the spec rewrite and tasks T006, T007.

## Content Quality

- [x] Focused on user value (a musician inspects a supplied chart before editing it)
- [x] Product-facing names only (CLI command, MCP tool, schema and profile names are product-facing under CLAUDE.md)
- [x] All mandatory sections completed (user scenarios with Given/When/Then, FR-001..011, SC-001..004, edge cases)
- [x] Written for non-technical readers. The Terms section explains lead lane, top line, step, stepwise share, possible broken chord, weight profile, composite, coverage, unknown, loop drift, fingerprint and reference overlap

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain
- [x] Requirements are testable (each contract item has a check in the Verification list)
- [x] Success criteria are measurable (byte equality, named refusal codes, counts over the 400 charts, under 1 second per chart)
- [x] Edge cases are identified (empty, percussion-only, unavailable metrics, malformed references)
- [x] Scope is clearly bounded (no provider, generation, grading, project write or implicit reference library)
- [x] Dependencies and assumptions identified (chart reader, expansion and score conversion, metric engine, key estimate, composite and profiles, section cut, fingerprint screen, guarded file read, MCP registry, the corpus location)

## Feature Readiness

- [x] All requirements have clear acceptance criteria (the Verification table gives an expected outcome and a test per item)
- [x] Feature meets its Verification list: the CLI success path is `cli.studio.chart_analyze` (T007); the 400-chart run is the development run in C:/GIT/MidiGenesis-tmp/f6-corpus with README.txt and SHA256SUMS, and `mgl.chart_analysis_planted_corpus` (T006). The new tests have not yet passed in a recorded gate
