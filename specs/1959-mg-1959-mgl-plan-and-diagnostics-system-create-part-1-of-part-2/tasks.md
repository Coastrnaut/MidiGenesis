# Tasks: MGL STYLE and the brief genre check (MG-1959)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/mgl-style-and-brief.md

## Phase 1: Setup

- [ ] T001 Add fixtures tests/fixtures/mgl/mg1959/: brief_lofi.json (`{"hints": {"genre": "lofi"}}`), brief_none.json (`{"hints": {}}`), style_lofi.mgl (STYLE LOFI), style_metal.mgl (STYLE METAL), genre_rock.mgl (a GENRE preset id other than the brief's), plain.mgl (neither field)

## Phase 2: Foundational (STYLE in the language)

- [ ] T002 Add `std::optional<std::string> style` to Document in include/midigenesis/mgl/ast.h ("1-32 characters of [a-z0-9_] after lower-casing; at most one per document")
- [ ] T003 Parse `STYLE <word>` once per document (duplicate = `mgl.parse.duplicate_statement`) in src/mgl/parser.cpp, stored lower case
- [ ] T004 [P] JSON field `style` read/write in src/mgl/ast_json.cpp; schema property in src/mgl/schema.cpp; schema revision 8 in include/midigenesis/mgl/schema.h
- [ ] T005 [P] Canonical format after GENRE in src/mgl/format.cpp
- [ ] T006 Semantic check `mgl.sem.bad_style` (error) in src/mgl/semantic.cpp for a word outside 1-32 of [a-z0-9_]
- [ ] T007 Grammar production `style` and statement alternative in src/mgl/grammar_export.cpp, grammar revision 6 in include/midigenesis/mgl/grammar_export.h; coverage row in src/mgl/coverage.cpp; example/fuzz entries in src/mgl/examples.cpp and src/mgl/grammar_fuzz.cpp where GENRE has them
- [ ] T008 Register `mgl.sem.bad_style`, `mgl.sem.brief_genre_mismatch`, `mgl.sem.brief_style_mismatch`, `mgl.sem.brief_no_genre`, `mgl.sem.brief_unstated` in src/mgl/diagnostic_registry.cpp and census seeds in src/mgl/diagnostic_census.cpp

## Phase 3: User Story 1 - validate --brief refuses a contradiction (P1)

**Independent test**: `mgl.genre_style_field`

- [ ] T009 [US1] Move `briefGenre` from src/cli/main.cpp to src/cli/brief_options.{h,cpp} as `mg::cli::briefGenre`; `analyze --brief` keeps its output
- [ ] T010 [US1] Add `checkPlanAgainstBrief(const Document&, const std::optional<std::string>& briefGenre)` to include/midigenesis/mgl/semantic.h and src/mgl/semantic.cpp (research R4, R6); add `--brief FILE` to `mgl validate` in src/cli/mgl_cli.cpp: unreadable brief exit 3; append the brief diagnostics (matching rule of research R4) to the validation diagnostics before printing, so text, `--json` and `--lint` show and count them; mismatches exit 5
- [ ] T011 [US1] Add tests/cli/mgl_genre_style.cmake and register CTest `mgl.genre_style_field` in tests/mgl/CMakeLists.txt: lofi brief + STYLE LOFI exit 0; STYLE METAL exit 5 with `mgl.sem.brief_style_mismatch`; GENRE contradicting exit 5 with `mgl.sem.brief_genre_mismatch`; brief without genre note `mgl.sem.brief_no_genre`; plain plan note `mgl.sem.brief_unstated`; missing brief exit 3

## Phase 4: User Story 2 - STYLE is recorded with the song (P2)

- [ ] T012 [US2] Compile: metadata `mgl.style` and the unrealized note as for GENRE in src/mgl/compiler.cpp
- [ ] T013 [US2] Extend tests/cli/mgl_genre_style.cmake: STYLE plan compiles to the same MIDI bytes as without STYLE and the project keeps `mgl.style`; duplicate STYLE refused; `STYLE bad-word` refused with `mgl.sem.bad_style`

## Phase 5: Polish

- [ ] T014 Regenerate with their writers: docs/mgl/grammar/mgl-1.grammar.json, mgl-1.ebnf, mgl-1.grammar.schema.json, docs/mgl/mgl-1.schema.json, resources/mgl/diagnostics.json and its manifest digest, coverage matrix, model reference, MCP interop expectations and host pins that carry the revisions
- [ ] T015 Frozen grammar copy tests/r6/mgl/versions/grammar/mgl-1.r6.grammar.json with its record (additive) in tests/r6/mgl/versions-v3/manifest.json; corpus document tests/r6/mgl/versions/docs/r8-example-style.mgl (revision 8) recorded with `r6_mgl_versions record`
- [ ] T016 Docs: STYLE and `--brief` in docs/mgl/grammar.md and docs/mgl/README.md; versioning.md current revisions (grammar 6, schema 8), revision 8 corpus line and a "Recorded behaviour changes" row
- [ ] T017 Build and run `mgl.genre_style_field`, `mgl.genre.kept_and_checked`, MGL unit/schema/grammar/coverage/census tests and `core.r6_mgl_version_corpus` through the token

## Dependencies

T001 first; T002-T008 before US1/US2; T009 before T010 before T011; T012 before T013; T014-T017 last.
US1 and US2 share only the foundational phase. MVP: Phases 1-3.
