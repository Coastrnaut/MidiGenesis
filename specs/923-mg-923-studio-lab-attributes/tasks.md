# Tasks: `studio lab attributes` (MG-923)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/lab-attributes-cli.md, quickstart.md
**Tests**: required by the spec (SC-005: `core.r7_lab_attributes`, `cli.r7_lab_attributes`).

## Phase 1: Setup

- [ ] T001 Add core.r7_lab_attributes and cli.r7_lab_attributes to tests/r7/analysis_outputs/analysis_outputs.cmake (the G4 file already included once)

## Phase 2: Foundational

- [ ] T002 Port corpus.key_met (fullmatch `<A-G>[#b]? major|minor`, family rule, church-mode scale sets; unknown mode -> error lab.attributes.mode), Python truthiness and float() helpers to src/analysis/brief_adherence.cpp, declared as attributeKeyMet in include/midigenesis/analysis/brief_adherence.h with kLabNeutralPlan and kLabAttributesSchema

## Phase 3: User Story 1 - judge a realised song (P1)

**Goal**: verdicts equal e56/e57/e63. **Independent test**: `cli.r7_lab_attributes` oracle cases.

- [ ] T003 [US1] Port corpus.brief_targets (briefTargetsFromAttributes) and the e56/e57/e63 rules (labAttributeVerdicts: rows in rule order, share, all_met, tempo_pass, metre_pass, realised, e56 declared verdicts) to src/analysis/brief_adherence.cpp
- [ ] T004 [US1] Command `lab attributes` (--mode required, --score through the opened song, --brief, --plan or the neutral plan, adherenceInstrumentJson on the snapshot, inputs as file name and sha256; catalog row with exit codes 0 1 2 3 4 5, closed param schema with brief and mode required, output schema, side effect read, base revision none, example) in src/cli/studio_lab_attributes.cpp; register in src/cli/studio_core.h and src/cli/studio_commands.cpp
- [ ] T005 [US1] Core test: key_met on hand-written cases with hand-computed answers (sharps, flats, families, every church mode, unparsable keys, no tonic), each rule on planted adherence documents shaped as the real one, brief_targets and brief_attrs conversions, in tests/r7/analysis_outputs/lab_attributes_check.cpp registered as core.r7_lab_attributes
- [ ] T006 [US1] Equivalence: synthetic sidecar and brief-targets documents in tests/fixtures/r7/lab_attributes/; realise 3 genre fixtures at seed 1 with the real `studio snapshot`, capture real `studio adherence` documents (neutral plan; genre plan with the row's brief_targets), run the unchanged corpus/e56/e57/e63 functions on every (song, row, rule) case and at least 50 key_met pairs (SC-002), with at least 10 synthetic rows covering every edge case (SC-001), store tests/fixtures/r7/lab_attributes/oracle.json with the SMF sha256, and record the per-field comparison (tuning sidecar rows included in the report only) in specs/923-mg-923-studio-lab-attributes/equivalence.md
- [ ] T007 [US1] CLI test: snapshot, stale check against the oracle sha256, key-presence check of every field the verdicts read in real `studio adherence` output (FR-014), `studio lab attributes` on midigenesis_ws (twice) and midigenesis_studio_core compared with the oracle, in tests/r7/analysis_outputs/lab_attributes_cli.cmake registered as cli.r7_lab_attributes

## Phase 4: User Story 2 - brief forms (P2)

- [ ] T008 [US2] Port e63 brief_attrs (attributesFromBriefTargets) in src/analysis/brief_adherence.cpp and the row choice (sidecar + --prompt-id, single row, brief_targets.v1) in src/cli/studio_lab_attributes.cpp; CLI cases for one-prompt sidecar, several prompts without id (2), unknown id (5) and a brief-targets document in tests/r7/analysis_outputs/lab_attributes_cli.cmake

## Phase 5: User Story 3 - refusals (P2)

- [ ] T009 [US3] CLI cases: no --mode / bad mode (2), no --score (2), no --brief (2), e56 without --plan (2), non-JSON brief (4), wrong brief form (5), invalid plan (5) in tests/r7/analysis_outputs/lab_attributes_cli.cmake

## Phase 6: Polish

- [ ] T010 Regenerate the command catalog, studio action audit and studio client api block with `cmake -DREASON=... -DCLASS=catalogs -P cmake/goldens_update.cmake` (never by hand)
- [ ] T011 Confirm scripts/experiments is unchanged in the branch diff (FR-015) and the command writes nothing and opens no connection (FR-010); build Release, run `ctest -R "^(core\.r7_lab_attributes|cli\.r7_lab_attributes)$"`; the full Release ctest runs once for the group after the final `git merge main`

## Requirement coverage

FR-001 T004; FR-002 T004, T007; FR-003 T002, T005, T006; FR-004..FR-007 T003, T005, T006, T007; FR-008 T004, T010; FR-009 T004, T007;
FR-010 T011; FR-011 T002, T003; FR-012 T005-T007; FR-013 T006; FR-014 T007; FR-015 T011. SC-001 T006, T007; SC-002 T005, T006;
SC-003 T007; SC-004 T008, T009; SC-005 T011.

## Dependencies

T002 before T003; T003 before T004-T005; T004 before T006-T009; T010 after T004; T011 last.

## Parallel opportunities

T005 with T006 (different files).

## Implementation strategy

MVP = US1 (T001-T007); US2 and US3 add brief forms and refusal cases; polish regenerates catalogs.
