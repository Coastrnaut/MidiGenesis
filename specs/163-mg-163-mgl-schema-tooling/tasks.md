# Tasks: MG-163 MGL schema tooling

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/schema-tooling.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Create docs/mgl/ (generated schema and model reference destination) and tests/unit/test_mgl_schema.cpp (FR-008)

## Phase 2: Foundational

- [X] T002 Declare `kMglSchemaId` ("urn:midigenesis:mgl:1"), `kMglSchemaRevision` (1), `kMglSchemaSha256` (64 lowercase hex), `mglJsonSchema()`, `mglSchemaText()`, `validateJsonSchema(schema, value, maxDiagnostics = 100)` in include/midigenesis/mgl/schema.h (FR-001, FR-002)
- [X] T003 Declare `ModelExample{id, purpose, text}`, `modelExamples()` ("≥ 8"), `modelReference()`, `kModelReferenceSha256` in include/midigenesis/mgl/examples.h (FR-005, FR-007)
- [X] T004 Write failing tests: tests/unit/test_mgl_schema.cpp (validator keyword cases incl. unsupported keyword; schema pin and determinism; soundness over every valid JSON/text fixture under tests/fixtures/mgl and a maximal plan; rejection of schema-level invalid fixtures with paths; pattern agreement corpus vs isIdentifier/isPitchName/isPitchClassName/isChordSymbol/isRomanNumeral/Duration::parse/parseBeat; examples: ≥ 8, parse, preview ok, compile seed 1 twice identical, format equals text, JSON validates and reloads; reference pin), CTest `cli.mgl_schema_drift`, `cli.mgl_examples_drift`, `cli.mgl_schema_usage` in tests/CMakeLists.txt, MG-163 step in tests/core_standalone/mgl_check.cpp; record the red build to .autonomy/evidence/MG-163/red-phase-build.log

## Phase 3: User Story 1 - Pinned JSON Schema (P1)

- [X] T005 [US1] Implement the subset validator (`mgl.jsonschema.*`, schema recursion ≤ 128 steps) and the schema field table/`$defs` (closed objects, required, enums, patterns, recursive harmony bar) in src/mgl/schema.cpp; set the pinned hash (FR-001..FR-004, FR-009)

## Phase 4: User Story 2 - Model-facing examples (P1)

- [X] T006 [US2] Write at least 8 original canonical examples (sections, numerals/cadences/modulation, themes/transforms, phrases, tracks with engines and overrides, exact-note patches, meter/tempo changes, pickup) and `modelReference()` in src/mgl/examples.cpp; set the pinned hash (FR-005..FR-007)

## Phase 5: User Story 3 - CLI export (P2)

- [X] T007 [US3] Add `mgl schema [--out FILE]` and `mgl examples [--out FILE]` to src/cli/mgl_cli.cpp (usage text, atomic write) (FR-008)
- [X] T008 [US3] Generate docs/mgl/mgl-1.schema.json and docs/mgl/model-reference.md with the CLI (FR-008)

## Phase 6: Polish

- [X] T009 [P] Append §9.12 (schema tooling, no syntax change) to specs/147-mg-147-mgl-design-contract/contracts/mgl-ast-v1.md (FR-010)
- [X] T010 Run Debug/Release/core gates; store raw logs with exit codes and test counts in .autonomy/evidence/MG-163/ (SC-004)

## Dependencies

T002-T003 → T004 (red) → US1 (T005) → US2 (T006, needs the validator) → US3 (T007-T008) → Polish.

## Parallel Examples

T009 alongside any implementation task. T005 (schema.cpp) and T006 (examples.cpp) touch different files; T006's tests need T005.

## Implementation Strategy

MVP = US1 + US2 (pinned schema; compiler-proven examples); US3 adds the export and drift checks.

## Phase 7: Convergence

- [X] T011 Validate a text plan with 8 nested harmony repeat groups (parser maximum) against the schema in tests/unit/test_mgl_schema.cpp per Spec Edge Cases (partial)

## Follow-up (2026-12-03, paper/code mismatch item 23)

- [x] F001 The generated model reference (src/mgl/examples.cpp, docs/mgl/model-reference.md) states BPM, TENSION,
  harmony LOCK and PATCH CLEAR. At the lead's request TENSION (0.5 neutral) and CADENCE (shapes the goal bar's final
  chord) are described as realised by the TENSION/CADENCE fix (branch fix/r5-tension-cadence); only VOICING is
  described as having no effect. Re-pinned with reasons: kModelReferenceSha256, the composed plan.system pins v1..v3
  and the v3 size budget (12,800 -> 13,300 bytes) in songwriter_guide_check.cpp, and the mgl-guide resource SHA-256
  and size in two MCP interop goldens. Checked by core.mgl_standalone (keyword needles), cli.mgl_examples_drift and
  core.songwriter_guide. Evidence: .autonomy/evidence/MG-163/fix-item23-model-reference-{red,green}.log.
  spec.md and plan.md are left as gated.
