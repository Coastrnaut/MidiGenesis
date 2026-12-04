# Tasks: MG-271 Prompt and structure adherence

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Declare `SectionRequest`, `StructureRequest`, `AdherenceRegion`, `StructureAdherenceItem`, `StructureAdherenceReport`, `evaluateStructureAdherence`, `structureRequestFromPlan`, `structureRequestFromCompose` in include/midigenesis/analysis/structure_adherence.h (FR-001, FR-002, FR-004)

## Phase 2: Foundational

- [X] T002 Add `metric_tool adherence <fixture>` (fixed request per contracts/structure-adherence-api.md; JSON with request, items, regions, counts, score) in tests/tools/metric_tool.cpp (FR-006)

## Phase 3: User Story 1 - Section adherence with exact regions (P1)

**Independent test**: research.md worked fixture: exactly the 9 listed unsatisfied items with their regions and categories (hard 6, soft 3); a satisfying piece scores 1.

- [X] T003 [US1] Write failing tests `plantedViolations` (every expected item, region and category of the research.md fixture; no other unsatisfied item), `satisfiedPiece`, `regionsUseExclusiveEndBar`, `keyChangeSatisfies` (a key change at bar 4 makes the declared-key item satisfied) in tests/unit/test_structure_adherence.cpp (FR-001, FR-002, FR-003, SC-001)
- [X] T004 [P] [US1] Add the adherence section (sections from the dump, densities, roles per section, pitch-class exclusions, regions) to tests/oracles/metric_family_oracle.py, comparing with `metric_tool adherence` on c_major_song and reference_trance (FR-006)

## Phase 4: User Story 2 - Plans and compose requests (P1)

- [X] T005 [US2] Write failing tests `fromPlan` (sections label/bars/energy, first-section key, planned roles) and `composedPieceHasNoHardViolation` (composeSong with explicit sections and key; 0 hard violations) in tests/unit/test_structure_adherence.cpp (FR-004, SC-002)

## Phase 5: User Story 3 - Exclusions and errors (P2)

- [X] T006 [US3] Write failing tests `songExclusions` (excluded role and pitch classes: one item per offending track with note ids and bar range; drums ignored for pitch classes), `missingSection`, `badRequest` ("adherence.bad_request" for energy outside 0..1, bars < 1, pitch class outside 0..11, tolerance < 0, duration <= 0), `readOnly` (JSON of the composition unchanged), `promptAdherenceUnchanged` (MG-084 result on a fixed case) in tests/unit/test_structure_adherence.cpp (FR-005, FR-007)
- [X] T007 Record the failing build to .autonomy/evidence/MG-271/red-phase-build.log
- [X] T008 Implement src/analysis/structure_adherence.cpp per spec Clarifications (constraint ids and categories, relative energy with tolerance 0.25, regions with exclusive end bar, declared/estimated key with scale families, tagged motif return, MG-084 duration rule and weights, validation)

## Phase 6: Polish

- [X] T009 Add the structure adherence section to docs/metrics/round2-families.md
- [X] T010 Run native gates (Debug, Release, core-only) incl. governance.protocol, core.metric_baseline, benchmark.round1_baseline, oracle.metric_families; save logs under .autonomy/evidence/MG-271/ (FR-006, FR-007, SC-003)
- [X] T011 Commit `feat(mg-271): ...` without attribution trailers

## Dependencies

T001 -> T002 -> tests T003/T005/T006 -> T007 red build -> T008 -> polish.

## Parallel opportunities

T004 alongside T003.

## Implementation strategy

MVP = US1 section adherence with regions; then plan/compose conversion; then exclusions and errors.

## Phase 7: Convergence

- [X] T012 Add test `durationLabelAndNoNotes` (requested 30 s on a 12 s piece: hard song.duration violation over the whole song; label mismatch: soft section.label violation; sections without any note: soft energy item "no notes" and soft key estimate "no pitched notes") in tests/unit/test_structure_adherence.cpp per spec Clarifications (partial)
- [X] T013 Add test `fromComposeRoles` (compose request roles become song required roles without duplicates; no key requested -> no key item) in tests/unit/test_structure_adherence.cpp per FR-004 (partial)

## Follow-up (defect fix, 2026-12-03)

- [X] T014 Research reported that `section.key_estimate` copied the whole composition and filtered only notes, so the Krumhansl-Schmuckler estimator's final-chord emphasis (bin of the song's last chord root x1.25) read the song's last chord for every section, and the estimate partly read the declared chord map. Fix: `estimateKey` gained `KeyEvidence::NotesOnly` (default unchanged); structure adherence keeps only the section's own chords and estimates from notes only; MG-084 `promptAdherence` reports its estimated key from notes only; the item text reads "estimated from notes". Tests `keyEstimateReadsSectionNotesOnly` (tests/unit/test_structure_adherence.cpp) and `keyEstimateNotesOnlyIgnoresChords` (tests/unit/test_analysis.cpp); red/green logs in .autonomy/evidence/MG-271/fix-key-estimate-*.log. spec.md/plan.md are not edited (gated evidence): the Clarification "a copy holding only the notes starting in the section" already describes the fixed behaviour.

## Follow-up (research mismatch item 11a, 2026-12-03; defect fix, no Spec Kit run)

- [X] F001 Product route for `promptAdherence` (MG-084) and `evaluateStructureAdherence` (MG-271), which were reachable
  only from test tools: brief parser and `midigenesis.adherence/1` document (`src/analysis/brief_adherence.cpp`), CLI verb
  `midigenesis adherence FILE (--brief BRIEF.json|BRIEF.mgl | --prompt TEXT)` and read-only MCP tool `evaluate.adherence`
  (built-in registry, 76 tool contracts). Tests `core.brief_adherence`, `cli.adherence`; evidence
  .autonomy/evidence/MG-271/fix-11a-red.log and fix-11a-green.log. spec.md/plan.md unchanged (stale-evidence rule).
