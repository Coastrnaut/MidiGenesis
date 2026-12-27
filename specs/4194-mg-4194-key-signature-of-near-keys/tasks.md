# Tasks: A pentatonic or blues key is written with its minor or major signature (MG-4194)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/key-signature.md, quickstart.md
**Tests**: requested by the acceptance (each AC on the user's way with a planted fault).
**Build**: none in this run; the second shared round compiles (integration builder).

## Phase 1: Setup

- [X] T001 Confirm fix/export-key-muted holds fix/midi-faults (29160e6b5e) so the signature writer in src/midi/smf.cpp is the one MG-4193 settled; no other setup (reader tick02, 2026-12-24: 29160e6b5e is an ancestor of integ/rolling 32879a5f4f)

## Phase 2: Foundational

- [X] T002 In src/midi/smf.cpp add `bool minorThirdOnly(const std::string& scale)` (true when theory::findScale(scale) holds 3 and not 4 in its intervals) and change v3KeySignature so that, after the church modes, such a scale returns {majorSf(k.tonic + 3), true} and any other scale {majorSf(k.tonic), false} (data-model.md rule 2 and 3) (reader tick02, 2026-12-24: src/midi/smf.cpp:440, the helper moved to src/theory/scales_chords.cpp:45 by T012)
- [X] T003 In src/midi/smf.cpp add the reader-only `v3KeySignatureBefore4194` (church modes, then legacyKeySignature) and make the importer's mg:key matching queue each text under the signature of both rules when they differ, skipping a text already used, so a file written before this change reads back (FR-006) (reader tick02, 2026-12-24: src/midi/smf.cpp:447, :948)

## Phase 3: User Story 1 - A minor-type scale is written with the minor signature of its root (P1)

**Independent test**: midi-export of A minor_pentatonic and A blues projects; FF 59 bytes and the remark.

- [X] T004 [US1] Write tests/cmake/mg4194_key_signature_cli.cmake: hand-written .mgproj files (key {tonic 9, scale minor_pentatonic} and {9, blues}), `midigenesis midi-export --dir`, the song file must hold FF 59 02 00 01 and stderr "written as a minor key signature (A minor, no sharps or flats)"; a second midi-export from the written .mid names "key A minor_pentatonic" again (the key was read back); PF-1: its byte check must refuse FF 59 02 03 00 (reader tick02, 2026-12-24: cli.mg4194.key_signature Passed)
- [X] T005 [US1] Register cli.mg4194.key_signature in tests/generators/CMakeLists.txt beside midi_export_exclude_muted (CLI, WORK, PASS_REGULAR_EXPRESSION "mg4194_key_signature_cli: OK") (reader tick02, 2026-12-24: tests/generators/CMakeLists.txt:132-134; cli.mg4194.key_signature Passed)

## Phase 4: User Story 2 - Every scale follows one rule (P1)

**Independent test**: core.mg4194.key_signature over 276 keys.

- [X] T006 [US2] Write tests/core_standalone/mg4194_key_signature_check.cpp: for every theory::builtinScales() entry and root 0..11, export a one-note song at V3 and read the FF 59 of the conductor track; expected from the interval list (modes by F3-03 offsets, then 3-without-4 minor of root, else major of root); PF-1 the rule before the change must differ on exactly minor_pentatonic, blues, hungarian_minor, hirajoshi, octatonic_wh; V1 and V2 bytes equal to the rule before the change; the note events equal those of the same song in C major (PF-2: a moved note fails that comparison); an old file built by hand (three sharps + "mg:key A minor_pentatonic") reads back as A minor_pentatonic, and without the text as A major (PF-3); a key change to E hirajoshi at bar 2 is written at that bar with 1 sharp, minor, and midi::appendKeySignature (the MG Chart writer's path) gives the same bytes for A minor_pentatonic; the remark text of A minor_pentatonic through exporter-free SmfKeyApprox fields (writtenMinor true, sharpsFlats 0) (reader tick02, 2026-12-24: core.mg4194.key_signature Passed; PF-1..PF-3 run inside it)
- [X] T007 [US2] Register core.mg4194.key_signature in tests/core/CMakeLists.txt after core.midi_value_limits (mg_core_tests, links mg_core, PASS "mg4194_key_signature_check: OK") (reader tick02, 2026-12-24: tests/core/CMakeLists.txt:3101-3105; core.mg4194.key_signature Passed)

## Phase 5: Polish

- [X] T008 Add one sentence to docs/guides/professional.md under SMF export version 3: a scale with a minor third only (minor pentatonic, blues, ...) is written with its root's minor signature, and names the changed-files result of research.md R3 (reader tick02, 2026-12-24: docs/guides/professional.md:350-354)
- [X] T009 From the combined drop run the regex of quickstart.md and the midi and export suites; list every file whose content changes in this folder's notes (AC-3) and confirm no golden of a recorded run changed (reader tick02, 2026-12-24: gate 2 test-product.log, core.mg4194.key_signature, cli.mg4194.key_signature Passed; specs/4194-mg-4194-key-signature-of-near-keys/research.md R3 and :40)
- [X] T010 Converge: map each FR, SC and AC to file:line or test in converge.md (reader tick02, 2026-12-24: specs/4194-mg-4194-key-signature-of-near-keys/converge.md)

## Dependencies

T002 -> T003 -> T004..T007 (tests read the new rule) -> T008 -> T009 (needs the drop) -> T010. T004/T005 and T006/T007 can be written in parallel.

## Implementation strategy

US1 is the reported fault and the MVP; US2 makes the rule general and carries the planted present choice.

## Notes from implement (2026-12-23)

- State: T001-T008 are written and committed but not compiled or run (no build in this run). Their boxes stay open until
  the combined drop has built them and the tests of quickstart.md have passed.
- The CLI driver has its own test-honesty reason (tests/r6/end_user_paths/honesty-reasons.json, id
  mg-4194-4195-export-drivers).
- The guide sentence went into docs/guides/professional.md (SMF export version 3), which docs.jargon_check reads.

## Phase 6: The score (lead, 2026-12-23, after the independent reading)

- [X] T011 Red test first: core.mg4194.key_signature score() checks score.musicxml for all 276 keys (PF-4: the choice before fails on exactly the five scales); cli.mg4194.key_signature exports the bundle (`export --dir --no-audio --text-notation`) and requires A minor in full_composition.mid, score.musicxml and score.abc, PF-4 the old score refused (reader tick02, 2026-12-24: core.mg4194.key_signature, cli.mg4194.key_signature Passed; PF-4 inside both)
- [X] T012 Move the rule of the third to theory::minorThirdOnly (include/midigenesis/theory/theory.h, src/theory/scales_chords.cpp) and use it in src/midi/smf.cpp, src/export/package.cpp fifthsFor (church modes unchanged) and src/export/notation_text.cpp (reader tick02, 2026-12-24: include/midigenesis/theory/theory.h:31, src/theory/scales_chords.cpp:45, src/midi/smf.cpp:440, src/export/package.cpp:245, src/export/notation_text.cpp:72)
- [X] T013 From the drop: T011's tests green, and red with the patch C:/GIT/MidiGenesis-tmp/spec-handover/planted-4194-score-four-names.patch applied (it puts the score's choice before back) (reader PL, 2026-12-24: plant log spec-handover/MG-4194-plants-run-2026-12-24/planted-4194-score-four-names.log: core.mg4194.key_signature and cli.mg4194.key_signature fail; baseline-8f3f2be6.log 2 of 2 passed)
- [X] T014 tests/cmake/mg4194_key_signature_cli.cmake: the same song exported in A minor; the part's track of each song.mid equals it (AC-2 through the command); patch C:/GIT/MidiGenesis-tmp/spec-handover/planted-4194-notes-moved.patch (reader II, CHK013) (reader PL, 2026-12-24: plant log spec-handover/MG-4194-plants-run-2026-12-24/planted-4194-notes-moved.log: core.mg4194.key_signature and cli.mg4194.key_signature fail; baseline-8f3f2be6.log 2 of 2 passed)
- [X] T015 docs/guides/professional.md: the score follows the same rule, church modes apart (FR-009; reader II, public page) (reader tick02, 2026-12-24: docs/guides/professional.md:353-354)
