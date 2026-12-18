# Tasks: E43 validity_levels.json new fixture version after MG-1253

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md

## Phase 1: Setup

- [ ] T001 Create tests/evidence/mg3586_e43_fixture/mg3586_e43_fixture.cmake with inputs ROOT, GIT, WORK, MODE (check|planted), MANIFEST, FIXTURE, OLD_COMMIT (default 3c7357583) and a fail helper printing "mg3586_e43_fixture: FAIL <field>: ..."

## Phase 2: User Story 1 - the new version is registered beside the old one (P1)

Independent test: check mode on the committed folder passes FR-001..FR-003.

- [ ] T002 [US1] In tests/evidence/mg3586_e43_fixture/mg3586_e43_fixture.cmake: FR-001 manifest `files."validity_levels.json"` equals the LF sha256 of the fixture; FR-002 a `superseded."validity_levels.json"` entry with sha256 23440ee8c0d20968ae0f85241e9766621d96bc19cca2afc7518f06d495e0091e, until "MG-3586" and a non-empty reason
- [ ] T003 [US1] In the same script: FR-003 `git cat-file -e OLD_COMMIT^{commit}` (else "history missing"), `git show OLD_COMMIT:<fixture path>` into WORK, its LF sha256 equals the superseded digest

## Phase 3: User Story 2 - no published number moved (P1)

Independent test: check mode passes FR-004 on the committed fixture.

- [ ] T004 [US2] In the same script: FR-004 last `result.columns` item is "form.section_exact_repeat_share" and is removed; each `result.pieces[i].values` last item is 0 and is removed; `result.song.repetition."form.section_exact_repeat_share"` is six zeros and is removed; `result.manifest.metric_registry_size` 133 set to 132; `relation_declarations_sha256` 28294001af452a482ff0f7c16c66deab817f8d6311d156b2cff4ab928858c487 set to dbace90dc1c7c08ea409428ffebc68a4c4c944900eac19c1f3efaa4393d0a478; `string(JSON EQUAL)` with the old version; prints "mg3586_e43_fixture: OK"

## Phase 4: Polish and checks

- [ ] T005 Planted mode in the same script (FR-006): manifest with a zero pin (files), manifest without the superseded list (superseded), OLD_COMMIT=3d9cdfea9 (old_version), fixture with piece 0's first value changed (only_mg1253); each must fail naming its field; prints "mg3586_e43_fixture_planted: OK (4 of 4)"
- [ ] T006 Register evidence.mg3586_e43_fixture and evidence.mg3586_e43_fixture_planted in tests/evidence/CMakeLists.txt (label evidence, exit-code judged)
- [ ] T007 Reconfigure; run the two tests; run `ctest --preset agent-ninja-product`; record results in specs/3586-mg-3586-e43-validity-levels-fixture-v2/quickstart.md; confirm `git diff 08098016e -- tests/evidence/entries/e43` is empty (FR-005)

## Dependencies

T001 -> T002, T003 -> T004 -> T005 -> T006 -> T007 (one file; no parallel tasks). MVP: User Story 1 (T001-T003).
