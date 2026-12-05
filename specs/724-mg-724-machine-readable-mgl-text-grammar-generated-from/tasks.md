# Tasks: Machine-readable MGL text grammar generated from the parser

**Input**: Design documents from `specs/724-mg-724-machine-readable-mgl-text-grammar-generated-from/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/grammar-format.md, quickstart.md

**Tests**: required (preamble S5, constitution V): each named test is written first and fails before the code it guards.
Named tests: `core.r6_mgl_grammar_export`, `core.r6_mgl_grammar_conformance`, `governance.r6_mgl_grammar_fresh`.

## Phase 1: Setup

- [X] T001 Configure the slot (`cmake --preset windows-msvc`) and build Release once (below-normal, -j 8) to confirm a green baseline in build/windows-msvc
- [X] T002 Add `docs/mgl/grammar/* -text` to .gitattributes so the committed grammar files stay byte-exact (research R4)

## Phase 2: Foundational

- [X] T003 Declare the public API in include/midigenesis/mgl/grammar_export.h: `GrammarProduction` (name, kind start|statement|item|operand|value, rhs, ast or empty, codes, follow, limits keyword -> once|once_per_document|repeatable, context with one `%s`, sentences "at least 1", note), `GrammarTerminal` (name, pattern, limit, codes, examples "at least 1"), `grammarProductions()`, `grammarTerminals()`, `grammarKeywords()`, `grammarRhsTerms()`, `mglGrammarJson()`, `mglGrammarJsonText()`, `mglGrammarEbnf()`, `mglGrammarJsonSchema()`, `mglGrammarSchemaText()`, `mglGrammarTableSha256()`, `kMglGrammarId`, `kMglGrammarRevision`; Qt-free, no I/O
- [X] T004 Add a stub src/mgl/grammar_export.cpp (empty table, empty strings) so tests compile and fail (red phase); re-run `cmake --preset windows-msvc`
- [X] T005 Register the three named tests in tests/mgl/CMakeLists.txt (one block, programs in the mg_core_tests runner, CLI driver for the export test, PASS regular expressions per plan)

## Phase 3: User Story 1 - Read one complete generated grammar (P1)

**Goal**: EBNF and JSON forms plus the grammar schema, from the CLI. **Independent test**: `core.r6_mgl_grammar_export`.

- [X] T006 [P] [US1] Write tests/r6/mgl/grammar/export_check.cpp: determinism (two exports byte-identical per form), LF only, EBNF header has id/revision/sha256, JSON `grammar`/`revision`/`table_sha256` equal the constants and `mglGrammarTableSha256()`, JSON validates against `mglGrammarJsonSchema()` with 0 diagnostics, negative copy without a production's `ast` yields `mgl.jsonschema.required`; prints `r6_mgl_grammar_export_check: OK`
- [X] T007 [P] [US1] Write tests/r6/mgl/grammar/export_cli.cmake: runs the check program, then `midigenesis mgl grammar`, `--json`, `--schema` (exit 0, non-empty, stdout equals in-process form via `--out` comparison), `--out FILE` (file bytes equal stdout of the same form, stdout empty), `--bogus`, a positional argument and `--json --schema` (exit 2), `--out` into a missing directory (exit 3); prints `r6_mgl_grammar_export: OK`
- [X] T008 [US1] Run T006/T007 against the stub and record the red-phase log (expected failures) in .autonomy/evidence/MG-724/<UTC>/red-phase.log
- [X] T009 [US1] Fill the production table and terminals in src/mgl/grammar_export.cpp per data-model.md (start symbols document and patch; statements, items, operands and identifier-value productions; contexts and sentences; codes and follow codes; limits)
- [X] T010 [US1] Implement the EBNF renderer (header per contracts/grammar-format.md, rule comments, terminal patterns, keyword index), JSON grammar, grammar JSON Schema and table sha256 in src/mgl/grammar_export.cpp
- [X] T011 [US1] Add `midigenesis mgl grammar [--json | --schema] [--out FILE]` to src/cli/mgl_cli.cpp (usage line, exit 2 on bad options, existing writeText for --out)
- [X] T012 [US1] Build Release and run `ctest -R ^core\.r6_mgl_grammar_export$` until green

## Phase 4: User Story 2 - Grammar agrees with lexer and parser (P1)

**Goal**: drift is impossible to miss. **Independent test**: `core.r6_mgl_grammar_conformance`.

- [X] T013 [P] [US2] Write tests/r6/mgl/grammar/conformance_check.cpp ROOT: rules C1-C10 of the plan (keywords n/n, keyword terminals are lexer keywords and identifier values are not, sentence per production, sentences parse in context, sentences exercise every keyword of their production, defined and reachable non-terminals, AST nodes are structs of include/midigenesis/mgl/ast.h, codes occur in src/mgl/*.cpp, terminal examples lex to their class and match the pattern, 24 R6-004 songs in tests/fixtures/r6/main/songs parse and their statement keywords lead statement productions); planted self-check for C1, C3, C4, C5, C6 on table copies; final line `r6_mgl_grammar_conformance: OK keywords n/n productions p sentences s parsed s/s songs 24/24 planted 5/5`
- [X] T014 [US2] Run T013 against the stub table for the red phase (append to red-phase.log), then against the filled table; fix table entries (not the test) until green

## Phase 5: User Story 3 - Committed files never go stale (P2)

**Goal**: committed files equal the export; superseded docs point to it. **Independent test**: `governance.r6_mgl_grammar_fresh`.

- [X] T015 [P] [US3] Write tests/r6/mgl/grammar/fresh_check.cpp ROOT: byte comparison of docs/mgl/grammar/mgl-1.ebnf, mgl-1.grammar.json, mgl-1.grammar.schema.json with the export (failure names the file and the regeneration command), pointer to `docs/mgl/grammar/mgl-1.ebnf` in specs/149-mg-149-parser-and-ast/contracts/text-grammar.md and docs/mgl/grammar.md, planted one-byte difference and missing pointer detected in memory; final line `r6_mgl_grammar_fresh: OK fresh 3/3 pointers 2/2 planted 2/2`
- [X] T016 [US3] Run T015 before the files exist (red phase, append to red-phase.log)
- [X] T017 [US3] Generate docs/mgl/grammar/mgl-1.ebnf, docs/mgl/grammar/mgl-1.grammar.json and docs/mgl/grammar/mgl-1.grammar.schema.json with the built CLI (`--out`)
- [X] T018 [US3] Add the superseded pointer at the top of specs/149-mg-149-parser-and-ast/contracts/text-grammar.md, a pointer paragraph in docs/mgl/grammar.md, the command line in docs/mgl/README.md and the grammar pointer in the include/midigenesis/mgl/parser.h comment
- [X] T019 [US3] Run `governance.r6_mgl_grammar_fresh` until green

## Phase 6: Polish and cross-cutting

- [ ] T020 Merge main (`git merge main`, resolved and committed at once), re-run `cmake --preset windows-msvc`, Release build
- [ ] T021 Test-count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_mgl_grammar_export|core\.r6_mgl_grammar_conformance|governance\.r6_mgl_grammar_fresh)"` reports `Total Tests: 3`
- [ ] T022 Run the three named tests (below-normal, -j 8) and save the log (the conformance log is the deliverable evidence)
- [ ] T023 Core-release build and tests: skipped in the slot (lead override B6, the batch gate covers them); record "skipped (B6, gate covers)"
- [ ] T024 Full Release ctest (`ctest --preset windows-msvc-release -j 8 --timeout 900`, below-normal); rerun load-related timeouts alone and record both counts
- [ ] T025 Write .autonomy/evidence/MG-724/<UTC>/summary.md with command, exit code, log sha256 and revision for every log; redact any user home path
- [ ] T026 Checklist count: `grep -c "\- \[ \]" specs/724-mg-724-machine-readable-mgl-text-grammar-generated-from/checklists/*.md` prints 0 for each file
- [ ] T027 Final P9 report to the lead (slot clean, last commit, main merged)

## Dependencies

- T001-T002 -> T003-T005 -> US1 (T006-T012) -> US2 (T013-T014) and US3 (T015-T019) -> Polish (T020-T027).
- US2 and US3 need the filled table of US1; US3 needs the CLI of US1 to write the files.

## Parallel examples

- T006, T007, T013 and T015 are separate files and can be written together after T005.

## Implementation strategy

MVP = US1 (the grammar is readable from the CLI). US2 makes it trustworthy, US3 keeps the committed copy current.
Commit after each phase.
