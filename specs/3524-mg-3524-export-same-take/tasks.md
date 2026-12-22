# Tasks: An interrupted export leaves the MIDI and its data from the same take (MG-3524)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/export-verify.md

**Tests**: requested by the spec (FR-008, SC-001..004).

## Phase 1: Setup

- [ ] T001 Add RESUME.md and the divergence note on MG-2119 (pending, disjoint: the single-file save) to specs/3524-mg-3524-export-same-take/RESUME.md

## Phase 2: Foundational

- [ ] T002 Add the core take module: `takeHash(TakeInputs)` (sha256 of the research R2 text, 64 lowercase hex), `addTakeToSmf(SmfFile&, hash)` (one text meta event 0x01 at tick 0 at the front of track 1, bytes `MidiGenesis take <hash>`), `takesInSmf(bytes)` (all take texts) and `judgePair(midiBytes, reportJson)` (verdicts same_take, no_report, unmarked, unmarked_report, mixed with reason take_differs, midi_hash_differs, two_takes) in include/midigenesis/export/export_take.h and src/export/export_take.cpp
- [ ] T003 Add the trailing test-only member `reportSave` to `Host::ExportFaults` in src/cli/studio/studio_core.h (no product host sets it)

## Phase 3: User Story 1 - each file names the take (P1)

Goal: with --export-report both files name the same take; without it the MIDI is unchanged.
Independent test: export check mode ac01 part 1.

- [ ] T004 [US1] In src/cli/studio/studio_album_export.cpp, when the format is mid and --export-report is given, compute the take from the version's content hash and the MIDI options, add the take text before the bytes are written, and add `take_sha256` and `midi_sha256` to the report; exports without --export-report unchanged
- [ ] T005 [US1] Write tests/cli/studio/export/export_take_check.cpp mode ac01 part 1: take in MIDI equals report take, midi_sha256 equals file sha256, same inputs give same take in another folder, a changed option (song marks) gives another take, an export without --export-report has no take text and the same bytes as before

## Phase 4: User Story 2 - a cut between the files is never a good pair (P1)

Goal: cut points give old pair, refused pair, new pair.
Independent test: export check mode ac01 part 2.

- [ ] T006 [US2] Make the report write honour `exportFaults.reportSave` in src/cli/studio/studio_album_export.cpp (fails with the existing save-failure error; MIDI already in place)
- [ ] T007 [US2] Extend tests/cli/studio/export/export_take_check.cpp ac01 part 2: old pair in D, then --overwrite export of another version with outputSave fault (old pair accepted with old take), with reportSave fault (verify refuses, exit 5 `studio.validation.export_pair_mixed`), and without faults (new pair accepted)

## Phase 5: User Story 3 - a planted mixed pair is found (P2)

Goal: `studio export verify --file F` refuses a mixed pair.
Independent test: export check mode ac02.

- [ ] T008 [US3] Add the songless read-only command row `export verify` (exits 0,1,2,3,4,5; result fields pair, midi_take, report_take, midi_sha256, report_midi_sha256, report) with params and output schemas and two catalog examples in src/cli/studio/studio_album_export.cpp
- [ ] T009 [US3] Write mode ac02 in tests/cli/studio/export/export_take_check.cpp: old report copied beside a new MIDI refused (reason take_differs), a MIDI with one byte of a note changed refused (midi_hash_differs), no report gives no_report, an unmarked MIDI gives unmarked, a report without take_sha256 gives unmarked_report, a non-MIDI file exit 4, missing --file exit 2, missing file exit 3
- [ ] T010 [US3] Register the program and the tests backlog.mg3524.ac01 and backlog.mg3524.ac02 in tests/core/CMakeLists.txt

## Phase 6: Polish

- [ ] T011 Update shared readers: tests/cli/studio/parity/parity-map.json (`export verify`, cli_only), docs/cli/README.md row, regenerated command catalog, CLI reference and interface index (0 defects)
- [ ] T012 Build the touched targets, run `^backlog\.mg3524\.` and the export area tests (`r6_studio_album_export|export|cli\.studio`), plant the fault (the check against a build without the take must fail) and record the results in RESUME.md

## Dependencies

T002, T003 before every story; US1 before US2 (cuts use the take); US3 needs T002 only and can follow US1. T011 after T008.

## Parallel

T002 and T003 touch different files ([P] in spirit); within the stories every task touches the same two files, so they run in order.

## Implementation strategy

MVP is US1 + US2 (AC-1); US3 (AC-2) adds the reader command the US2 test also uses, so T008 lands before T007's verify assertions.
