# Contract: export assistant plan and files with a SoundFont source (MG-3701)

`planAssistantExport(song, parentDir, choice, backend = nullptr)`
- backend null, or backend without a SoundFont, or audio previews not selected: plan identical to before MG-3701.
- otherwise: after each `audio/<x>.wav` entry, an entry `audio/<x>.wav.soundfont.json` of kind SoundFontRecord.

`runAssistantExport(song, parentDir, choice, confirm, backend, shown)`
- plans with `backend`; `shown` must have been planned with the same backend, else `export.target_changed`.
- writes each preview, then its record (MG-3522 record text); both appear in `written` (and `replaced` when they existed).
- render failure: `audioError` set; no record for the failed or later previews.

Check: `checkSoundFontRecord(recordText, otherPreviewBytes)` -> `soundfont_record.mismatch`.

Studio dialog: lists each planned record line like any planned file.
