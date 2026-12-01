# Tasks: MG-524 Export assistant

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/export-assistant-api.md, quickstart.md
**Tests**: required, written test-first. The red-phase log goes in `.autonomy/evidence/MG-524/`.

## Phase 1: Setup

- [X] T001 Register S606 (Confirmations) and S607 (Wizards) in docs/research/sources.json, docs/research/source-register.md and docs/round3/research/research-review.md, and write docs/round3/research/mg-524-export-assistant.md.

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write tests/core_standalone/export_assistant_check.cpp and register it as `core.export_assistant_standalone` in every preset. It covers:
  - the plan contents, including the ordering "song, stems, metadata, audio";
  - planning writes nothing;
  - byte identity with `exportProductionMidi`;
  - a declined overwrite and a confirmed overwrite;
  - a file outside the plan survives;
  - refusals `production.no_parent`, `production.empty` and `export.nothing`;
  - the staging folder is removed;
  - the WAV files parse.
- [X] T003 [P] Write tests/gui/test_export_assistant.cpp (studio, RUN_SERIAL). It covers the dialog defaults, plan text, the confirm hook, Cancel writing nothing, the song staying unchanged, naming, and the menu action.
- [X] T004 Record the red-phase build in .autonomy/evidence/MG-524/red-phase-build.log.

## Phase 3: User Story 1 - plan (P1)

- [X] T005 [US1] Implement `planAssistantExport` in include/midigenesis/export/export_assistant.h and src/export/export_assistant.cpp. Use `safeFileName` and `buildProductionSmf` stem exclusions, and the stem naming `stems/NN-<display name>.mid`. Mark each planned file as existing or not, and write nothing.

## Phase 4: User Story 2 - run through the production export (P1)

- [X] T006 [US2] Implement `runAssistantExport` in src/export/export_assistant.cpp:
  - Call `exportProductionMidi` unchanged into the staging parent `<folder>/.<name>.assistant-<token>/`.
  - Check the plan against the production export's file list and fail with `export.plan_mismatch` if they differ.
  - Copy the selected files with `midi::writeFileAtomic`.
  - Render the audio previews (song, then each track soloed) with the backend and encode them with `audio::encodeWav16`.
  - Always remove the staging folder.

## Phase 5: User Story 3 - explicit path and overwrite (P1)

- [X] T007 [US3] Before anything is written, call the confirm callback with the planned files that already exist. If the user declines, return `cancelled`. Only planned files may be created or replaced (src/export/export_assistant.cpp).

## Phase 6: User Story 4 - dialog, menu, keyboard (P2)

- [X] T008 [US4] Build `ExportAssistantDialog` in src/gui/export_assistant_dialog.{h,cpp}:
  - Controls: `exportAssistantDialog`, `exportSongMidi`, `exportTrackMidi`, `exportStemMetadata`, `exportAudioPreviews`, `exportFolder`, `exportBrowse`, `exportName`, `exportPlan`, `exportRun`.
  - Confirmation: a `QMessageBox` titled "Replace existing files?" with "Replace files" and Cancel buttons, Cancel as the default, plus a test hook.
  - Persist settings under `export/assistant/*`.
- [X] T009 [US4] Add File > &Guided export... (`actionExportAssistant`) and `exportAssistant()` to src/gui/mainwindow.{h,cpp}. Use the selected instrument backend for audio.
- [X] T010 Add the keyboard.md row for `actionExportAssistant`, add capability-map rows for the action and the dialog controls, and regenerate the UX inventory.

## Phase 7: Polish

- [X] T011 Run a Release build with `-j 16`, then the targeted ctest, the core-only build and the core ctest. Put the logs and a README in .autonomy/evidence/MG-524/.

**Optional owner validation**: import the exported folder into a DAW and listen to the previews. The agent does not perform this step and does not claim its result.

## Dependencies

T001 → T002–T004 → US1 → US2 → US3 → US4 → Polish. The core work (T005–T007) and the GUI work (T008–T009) touch disjoint files.

## Phase 8: Convergence

- [X] T012 Test that an audio render failure (failing backend) still writes the planned MIDI files and reports audioError, in tests/core_standalone/export_assistant_check.cpp per Spec Edge Cases (partial)
- [X] T013 Test that an existing destination folder holding none of the planned files needs no confirmation, in tests/core_standalone/export_assistant_check.cpp per Spec Edge Cases (partial)
