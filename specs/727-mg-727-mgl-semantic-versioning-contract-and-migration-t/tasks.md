# Tasks: MGL semantic versioning contract and migration test corpus (MG-727, R6-171)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/version-checks.md
**Tests**: test-first (named tests core.r6_mgl_version_corpus, governance.r6_mgl_grammar_diff,
core.r6_mgl_migration_registry registered and red before the corpus and the check exist).

## Phase 1: Setup

- [X] T001 Register core.r6_mgl_version_corpus and core.r6_mgl_migration_registry (mg_core_tests program r6_mgl_versions, PASS_REGULAR_EXPRESSION `r6_mgl_version_corpus: OK` / `r6_mgl_migration_registry: OK`) in tests/core/CMakeLists.txt, and governance.r6_mgl_grammar_diff (CHECK mgl-grammar-diff, PASS `mgl grammar diff: OK`) in tests/repo_check/batches/mg-727.cmake with its record tests/repo_check/parity/mg-727.json; stub programs; count check = 3 and red

## Phase 2: Foundational

- [X] T002 Copy the corpus documents byte-exact with `git show <commit>:<path>` into tests/r6/mgl/versions/docs/ (revision 1 at e45221709, revision 2 at d18cb523e, revision 3 at 0d10e3065, current at HEAD, legacy at e45221709), write the two example plans (revision 2 override THEME, revision 3 FOLLOW HARMONY SNAP) and the two future-version documents; mark the folder `-text` in .gitattributes
- [X] T003 Write tests/r6/mgl/versions/manifest.json (schema "mg.mgl.versions/1", major 1, schema_revision 3, grammar_revision 1; entries with id "[a-z0-9-]+" unique, revision, origin {kind git|example|synthetic, commit, path}, file, file_sha256, form, seed 1) and freeze docs/mgl/grammar/mgl-1.grammar.json as tests/r6/mgl/versions/grammar/mgl-1.r1.grammar.json with its grammar record (classification "initial")

## Phase 3: User Story 1 - Old plans keep their outcome (P1)

Independent test: `ctest -R ^core\.r6_mgl_version_corpus$`.

- [X] T004 [US1] Write tests/r6/mgl/versions/version_checks.h: manifest loading, outcome computation (parseText or migrateJson+fromJson; compile seed 1; SMF export version 3 SHA-256; error codes), comparison returning `MISMATCH <id> <field>` lines, revision coverage and known-breaks rule
- [X] T005 [US1] Write tests/r6/mgl/versions/version_corpus.cpp modes `corpus` (with planted cases: changed smf_sha256, migrations, refusal code, file bytes, missing current revision) and `record`; run `record` once and review every expect block
- [X] T006 [US1] Add the pins-manifest rule for tests/r6/mgl/versions/** in tests/fixtures/pins-manifest.json and regenerate the pins with cmake/goldens_update.cmake

## Phase 4: User Story 2 - Grammar changes are classified (P1)

Independent test: `ctest -R ^governance\.r6_mgl_grammar_diff$` and governance.r6_repo_check_helpers.

- [X] T007 [US2] Write the self-test cases first in tools/repo_check/checks/mgl_grammar_diff.cpp (removed enum value breaking, added production additive, note change editorial, change without bump, missing snapshot, wrong recorded classification)
- [X] T008 [US2] Implement classify() per spec FR-006 and the run and `--old/--new` modes in tools/repo_check/checks/mgl_grammar_diff.cpp

## Phase 5: User Story 3 - No silent migration (P1)

Independent test: `ctest -R ^core\.r6_mgl_migration_registry$`.

- [X] T009 [US3] Add mode `registry` to tests/r6/mgl/versions/version_corpus.cpp: chain 0..kMglVersion with unique names, every name in docs/mgl/grammar/versioning.md, migrated entries' applied steps equal recorded and count equal version distance; planted silent entry, registry gap, newer version

## Phase 6: Polish

- [X] T010 Write docs/mgl/grammar/versioning.md (contract, classification rules, registry table, corpus table, known breaks, update procedure) and tests/r6/mgl/versions/README.md
- [X] T011 Build (agent preset, build token), count check = 3, run the three tests and `^(governance|docs)\.`; evidence under .autonomy/evidence/MG-727/; checklists 0 unchecked

## Dependencies

T001 -> T002 -> T003 -> (T004 -> T005 -> T006), (T007 -> T008), T009 after T005; T010 before T009 passes; T011 last.
Parallel: T007/T008 (tools/) with T004/T005 (tests/r6/).

## Implementation strategy

MVP = US1 (the corpus replays); then US2 and US3; polish.
