# Tasks: MGL name validation (MG-1970)

**Input**: specs/1970-mg-1970-mgl-plan-and-diagnostics-system-guard-part-2-of--part-4/ (plan.md, spec.md, research.md, data-model.md, contracts/name-rules.md)

**Tests**: requested by the ledger acceptance (`mgl.name_validation`).

**Feature CTest regex**: `^(mgl\.name_validation|core\.r6_mgl_(version_corpus|migration_registry))$`, plus the touched areas
`^(cli\.mgl_|mcp\.|workspace\.)` and `^governance\.(interface_index|r6_test_honesty)$`.

**Planted faults** (each must fail `mgl.name_validation`; run once by hand, record in research.md, revert):
- F1: check names only, not the title → the U+200B title is stored.
- F2: drop the parent comparison → an old song with an existing reserved name cannot be edited.
- F3: compare reserved names without case → a track named `rhythm` is refused.
- F4: run the commit check after the write → the revision advances on refusal.

## Phase 1: Setup

- [X] T001 Create planted plans in tests/fixtures/mgl/mg1970/: zwsp_title.mgl (title "Night\u200BDrive" as UTF-8), only_invisible_title.mgl (title of three U+200B), mixed_title.mgl (U+200E and U+FEFF), reserved_track.mgl (track `SECTION`), lower_words.mgl (tracks `rhythm`, `key`, `note`), reserved_json.json (JSON form, track `id:3`)

## Phase 2: Foundational

- [X] T002 Create include/midigenesis/mgl/name_rules.h (`NameFinding {code, kind, name, codePoints, location, path}`, `nameFindings(const Document& doc, const Document* parent)`, `invisibleCodePoints()`, `codePointName(char32_t)`) and src/mgl/name_rules.cpp with the exact lists of contracts/name-rules.md (invisible list "U+0000..U+0008, U+000B..U+001F, U+007F..U+009F, U+00AD, U+034F, U+061C, U+115F, U+1160, U+17B4, U+17B5, U+180E, U+200B..U+200F, U+202A..U+202E, U+2060..U+2064, U+2066..U+206F, U+3164, U+FE00..U+FE0F, U+FEFF, U+FFA0, U+E0000..U+E007F"; reserved = `mgl::keywords()` exact upper case plus names starting with `id:`); re-run `cmake --preset windows-msvc-ninja`
- [X] T003 Register `mgl.name.invisible_code_point` ("invisible code point") and `mgl.name.reserved` ("reserved name") in src/mgl/diagnostic_registry.cpp
- [X] T004 Create tests/mgl/name_validation_check.cpp (prints "name_validation_check: OK") and register `mgl.name_validation` in tests/mgl/CMakeLists.txt (`mg_test_program(mg_core_tests name_validation_check ...)`, link mg_workspace and mg_core, PASS_REGULAR_EXPRESSION, TIMEOUT 300); add the honesty entry in tests/r6/end_user_paths/honesty-reasons.json and, if the core filter drops it, a row in tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 3: User Story 1 - A hidden character in a title is refused (P1) MVP

**Independent test**: `mgl.name_validation` (title cases)

- [X] T005 [US1] In src/mgl/editor.cpp `mgl::checkPlan`, append `nameFindings(doc, nullptr)` as warnings (validation ok and exit codes unchanged)
- [X] T006 [US1] In src/mgl/fixits.cpp attach a text-form fix (MG-750) to `mgl.name.invisible_code_point` that deletes each listed code point in the title
- [X] T007 [US1] In src/workspace/plan_bridge.cpp `compilePlan`, after `orch::wb::loadPlan` succeeds and before `compiledEnvelope`, parse the head plan (`planViewOf(bridge.head().envelope).planText`, none when empty) as parent, call `nameFindings`, and on any finding return `R::fail("ws.plan.name", ...)` naming U+XXXX, the code point name and the column; nothing is written
- [X] T008 [US1] Title cases in tests/mgl/name_validation_check.cpp: zwsp_title is refused at commit with U+200B named and the head token unchanged; checkPlan gives a warning with a fix; only_invisible_title names the first code point and the count; mixed_title gives one finding per kind; a song whose head title already holds U+200B accepts a commit with the same title

## Phase 4: User Story 2 - A reserved name is refused by name (P1)

**Independent test**: `mgl.name_validation` (name cases)

- [X] T009 [US2] Name cases in tests/mgl/name_validation_check.cpp: reserved_track is refused with `SECTION` and "track" named and nothing changes; lower_words gives no finding; reserved_json refuses `id:3`; a head that already has track `SECTION` accepts a commit that keeps it
- [X] T010 [US2] Confirm every entry kind (track, section, theme, phrase, harmony, patch) is walked in src/mgl/name_rules.cpp with one planted case each in tests/mgl/name_validation_check.cpp

## Phase 5: Polish

- [ ] T011 Run `core.r6_mgl_version_corpus` and `core.r6_mgl_migration_registry` unchanged; record in research.md that no corpus document has a finding (or list the warnings if any) (2026-12-30: mgl.name_validation now counts the findings over every corpus plan that loads; syntax checked, not built. By reading, two are expected: `r1-reference-plan-loose` and `r1-json-reference-plan`, the same plan in both forms, have a section named THEME. The spec's assumption that no corpus plan has such a name is wrong there. Open until a gate has run it and research.md lists them.)
- [ ] T012 Run planted faults F1-F4, record the failing test in research.md, revert
- [x] T013 (gate 30, run 20261230T205951Z at 1071ab1513, C:/GIT/MidiGenesis-tmp/evidence-backup-g30/test-product.log, sha256 cd67b8a57e: mgl.name_validation no. 5380, core.r6_mgl_version_corpus no. 427, core.r6_mgl_migration_registry no. 428, governance.interface_index no. 877 and governance.r6_test_honesty no. 4626 Passed; touched areas: cli.mgl_* 106, mcp.* 68 and workspace.* 14 Passed; mcp.export_musicxml_xsd skipped) Run the feature regex and the touched-area tests through the test token

## Dependencies

T001-T004 before stories; T005-T007 before T008; US2 needs T002 and T007; T011-T013 last.

## Parallel examples

T001 with T003. T006 with T007 (different files).

## Implementation strategy

US1 and US2 share the module and the commit check; deliver both together (one small feature, about 2 hours).

## Phase 6: Convergence

- [x] T014 (done by amendments/001.md, the kind doesn't apply; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34.md, sha256 dcea685408, read at fa8b25def2; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt) Resolve the "patch" entry kind of FR-002: patches have no own name (PatchStmt), so either record in an amendment that the kind does not apply, or walk and test the name a patch introduces per FR-002 / SC-002 (partial)
