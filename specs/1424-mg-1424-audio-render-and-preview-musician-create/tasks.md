# Tasks: A plan can name a tuning table and the exported MIDI plays it (MG-1424)

**Input**: Design documents from `specs/1424-mg-1424-audio-render-and-preview-musician-create/`

**Tests**: requested by the ledger acceptance; each story writes its test first.

## Phase 1: Setup

- [ ] T001 [P] Write the plans tests/fixtures/mgl/mg1424/edo19.mgl (melody, chords, bass, drums in D major); the refused plans stand in the test program itself

## Phase 2: Foundational

- [ ] T002 Create include/midigenesis/midi/tuning_table.h and src/midi/tuning_table.cpp: shifts from table, tonic and scale steps ("the shift of T + d(i) is cents(i) - 100 d(i)", linear between neighbours); the record text of data-model.md, written and read without the locale; the channel choice of research.md; the retuning of written tracks
- [ ] T003 Add `tuning` to include/midigenesis/mgl/ast.h, src/mgl/ast_json.cpp, format.cpp, parser.cpp, schema.cpp, grammar_export.cpp, grammar_fuzz.cpp, coverage.cpp

## Phase 3: User Story 1 - write a song in another tuning (P1)

**Goal**: the exported file alone gives every pitch within 1 cent. **Independent test**: `mgl.tuning_table.realised`.

- [ ] T004 [US1] Write tests/core_standalone/tuning_table_check.cpp case `realised`: compile edo19.mgl, export, read the bytes with an own small reader, follow range and bend per channel, compare each note with 63.158 cents times its step; no bend change under a sounding note; drums stay; programs and controllers on every channel; equal files from two exports; own bends and own range; save and reopen
- [ ] T005 [US1] Case `same_bytes`: every plan of the version corpora under tests/r6/mgl/ and the examples exports the same MIDI bytes as recorded, and no exported song without the record passes through the retuning
- [ ] T006 [US1] Store the record and give the two remarks in src/mgl/compiler.cpp; call the retuning in `compositionToSmf` in src/midi/smf.cpp and report parts that do not fit, and a record that cannot be read, in `SmfExportReport`
- [ ] T007 [US1] Put keyswitch notes on every channel of a tuned part in src/export/production_midi.cpp

## Phase 4: User Story 2 - a wrong table is refused where it is written (P1)

- [ ] T008 [US2] Case `refused` in tests/core_standalone/tuning_table_check.cpp: code and place for "first entry 0; each larger than the one before; below 1200; at most 200 from the degree's ordinary place", wrong number of entries, name without cents, a word in the list, a name over 32 characters, twice `TUNING`, too many channels also with CHANNELS REPEAT; both plan forms
- [ ] T009 [US2] Checks in src/mgl/semantic.cpp and src/mgl/compiler.cpp; codes in src/mgl/diagnostic_registry.cpp

## Phase 5: Polish

- [ ] T010 Revisions 7 (grammar) and 9 (schema) in include/midigenesis/mgl/grammar_export.h and schema.h; regenerate docs/mgl/grammar, docs/mgl/mgl-1.schema.json, resources/mgl/diagnostics.json, tests/resources/generated/reference/mgl/ and the version corpus entry with the repository's generators; check that the diff holds only TUNING, revisions and hashes; describe TUNING in docs/mgl/README.md
- [ ] T011 Register `mgl.tuning_table.realised`, `.refused` and `.no_table_same_bytes` in tests/mgl/CMakeLists.txt; build; run the mgl, midi and export suites; record the fail check (the writer ignores the record) in quickstart.md

## Dependencies

T001 and T002 before T004; T003 before T006; T004, T005 before T006; T008 before T009; T010 after T009; T011 last. MVP: user story 1 with the refusals of story 2, because a table must never be ignored.
