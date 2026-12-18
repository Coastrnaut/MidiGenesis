# Research: MG-3701

## D1 How the plan learns the instrument source
- Decision: optional `const SynthBackend* backend = nullptr` last argument of `planAssistantExport`; `runAssistantExport`
  passes its backend to its own plan calls; the dialog passes `backend_()`.
- Rationale: the plan must list records before anything is written (MG-3522 decision 1 named this as the blocker); a
  default argument keeps every existing caller and test byte-identical.
- Alternatives: a `soundFontRecords` flag in AssistantChoice (the caller could set it while the backend plays
  oscillators: records promised but impossible); always plan records (breaks oscillator byte-identity).

## D2 Plan entry kind
- Decision: new `AssistantKind::SoundFontRecord`, appended after `SectionClip` (clarification 1).
- Rationale: code that filters on `AudioPreview` (production check, MIDI placing, needProduction) keeps working when it
  also skips records; enum values of existing kinds do not move.

## D3 Order and writing
- Decision: plan order `audio/<song>.wav`, `audio/<song>.wav.soundfont.json`, then per stem preview and record. In the
  run, the record is placed right after its preview with `soundFontRecordText(use, backend->nameFor(part, ro),
  <preview file name>, wavBytes)`; same atomic `place` helper, so written/replaced lists include it.
- Rationale: the record names the preview by hash, so it can only be made after the preview bytes exist (FR-005).

## D4 Changed instrument source between plan and run
- Decision: no new rule; the file lists differ, `sameTarget` fails, `export.target_changed`.

## D5 Tests
- Decision: assistant cases in tests/core_standalone/soundfont_record_check.cpp (it already has the mock FluidSynth
  backend and record helpers); the oscillator byte-identity is covered by the unchanged export assistant, guard and
  audio integration tests plus one check that an oscillator backend argument plans no record.
