# Tasks: Export assistant audio previews record their SoundFont and licence (MG-3701)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/assistant-plan.md, quickstart.md
**Tests**: requested by the acceptance (AC-1..AC-3), so test tasks are included.

## Phase 1: Setup

- [ ] T001 Build agent-ninja-release on the branch (MG-3522 merged, unchanged code) and run `core.soundfont_record`, `core.export_assistant_standalone`, `core.audio_integration` and `backlog.cap_017[47].*` as the baseline.

## Phase 2: Foundational

- [ ] T002 Add `SoundFontRecord` as the last value of `AssistantKind` and the optional last argument `const SynthBackend* backend = nullptr` to `planAssistantExport` in include/midigenesis/export/export_assistant.h (header comment: records listed after each preview when the backend plays a SoundFont).

## Phase 3: User Story 1 - A SoundFont preview carries its record (P1)

**Goal**: plan lists `<preview>.soundfont.json` after each preview; the run writes it after the preview.
**Independent test**: SoundFont mock backend export: N previews, N records, each passes `checkSoundFontRecord`.

- [ ] T003 [US1] In src/export/export_assistant.cpp `planAssistantExport`: when `choice.audioPreviews` and `backend && backend->soundFont()`, add `<preview relative>.soundfont.json` (kind SoundFontRecord) directly after each AudioPreview entry.
- [ ] T004 [US1] In `runAssistantExport` (src/export/export_assistant.cpp): pass `backend` to both plan calls; skip SoundFontRecord entries in the production check, `needProduction` and the MIDI placing loop; after placing each preview, place its planned record with `soundFontRecordText(*backend->soundFont(), backend->nameFor(part, ro), <preview file name>, wavBytes)`.
- [ ] T005 [US1] In src/gui/export_assistant_dialog.cpp pass `backend_ ? backend_() : nullptr` to `planAssistantExport` so the shown plan equals the run's plan (FR-006).
- [ ] T006 [US1] Add assistant cases to tests/core_standalone/soundfont_record_check.cpp with the mock FluidSynth backend: plan order (each record directly after its preview, count N), run writes every record, each record passes `checkSoundFontRecord` against its own preview, `written` lists the records, a second run marks records as existing and replaces them after confirmation, and a shown plan made without the backend is refused as `export.target_changed`.

## Phase 4: User Story 2 - Oscillator exports stay exactly as they are (P1)

**Goal**: plans and files unchanged without a SoundFont.
**Independent test**: existing assistant, guard and audio tests unchanged and passing.

- [ ] T007 [US2] In tests/core_standalone/soundfont_record_check.cpp: an oscillator backend (no SoundFont) and a SoundFont backend without audio previews plan exactly the files of the backend-less plan and write no `.soundfont.json`.

## Phase 5: User Story 3 - A record beside the wrong file is found (P2)

**Goal**: wrong pairs fail.
**Independent test**: song preview record against a track preview's bytes gives `soundfont_record.mismatch`.

- [ ] T008 [US3] In tests/core_standalone/soundfont_record_check.cpp: check the song preview's record against a track preview's bytes (and a record copied beside the other preview) and expect `soundfont_record.mismatch`.

## Phase 6: Polish

- [ ] T009 Build through the build token; run the quickstart tests, `^test_.*export_assistant` Qt tests if present, and the product guards (tests/ changed); record results here (SC-002: existing tests unchanged and passing).

## Dependencies

T001 → T002 → T003 → T004 → T005; T006-T008 after T004; T009 last. US2 and US3 only need US1's code.

## Implementation Strategy

US1 is the MVP (T002-T006); US2 and US3 are test-only additions over the same code.
