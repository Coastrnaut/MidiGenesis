# Tasks: The evidence bundle schema's lineage query shape names its real fields (MG-3927)

**Input**: spec.md, plan.md, data-model.md, contracts/lineage-query-shape.md, quickstart.md

## Phase 1: User Story 1 - Each result matches exactly its own shape (P1)

**Independent test**: `evidence.bundle_schema_shapes`.

- [x] T001 [US1] Give `lineage_query` `"required": ["id", "complete", "missing", "chain"]`, `"additionalProperties": false` and the properties id string, complete boolean, missing ["string", "null"], chain array of objects, in tools/evidence/record-schemas.json
- [x] T002 [P] [US1] Add the check (BSS-000 fixture run, BSS-001 six shapes, BSS-010/011 each of the six commands ran and matched exactly one shape, BSS-020 {"hello":1} none, BSS-021 write without content_root none, BSS-030 no unknown keyword) in tests/evidence/bundle_schema_shapes/bundle_schema_shapes.cpp
- [x] T003 [US1] Register program `bundle_schema_shapes` and test `evidence.bundle_schema_shapes` (labels evidence, timeout 600) in tests/r6/experiments.cmake

## Phase 2: Polish

- [x] T004 Build mg_core_tests, mg_evidence, midigenesis and midigenesis_studio_core through the build token (-j 5)
- [x] T005 Run `evidence.bundle_schema_shapes`, `evidence.r7_bundle`, `governance.r6_bundle_(canonical|verify|volatile_split)` and `ai.untrusted_text_boundary` (the other reader of record-schemas.json) through the test token; all pass
  Run 2027-01-01 on gate 41's build (766eb9cfae), all passed: C:/GIT/MidiGenesis-tmp/closeout/g41c/mg3927-t005.log, sha256 bda60d11b4af.
- [x] T006 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB4.md, sha256 96d7854de8, read at cd0451833d: converge.md is there) Run /speckit-converge against spec.md and record the result in this file

## Dependencies

T001-T003 are in the WIP commit; T004 needs them; T005 needs T004; T006 needs T005. Code tasks are ticked only after T005 passes.

## Phase 3: Convergence

- [x] T007 Bring `evidence.bundle_schema_shapes` into the gate's product run (drop the `full` label or add an equivalent product-guard test) so FR-001..FR-005 and SC-001..SC-003 have a passed gate test, per FR-005 (partial)
  Note (builder, 2026-12-31, not run yet): the test is named in MG_GATE_JOINED_TESTS of tests/gate_scope.cmake, so the next gate runs it. It took 0.3 to 1.0 s in earlier runs.
- [x] T008 Three planted lineage query answers in tests/evidence/bundle_schema_shapes/bundle_schema_shapes.cpp: an extra field matches no shape (BSS-022), an incomplete answer matches exactly one (BSS-023), `complete` as text matches none (BSS-024); per FR-001, FR-002 (written 2026-12-31, not run yet)
