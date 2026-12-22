# Contract: refrain audition in the Section inspector (MG-3009b)

- Button "Audition &refrain", object name `sectionEditAuditionRefrain`, accessible name "Audition refrain".
- Enabled only when a valid preview exists and the preview result has a refrain (data-model.md). Otherwise disabled, with tooltip and status text "Preview a change first" or "No refrain in this song".
- Press: `controller->load(song, preview.result, mix, "now", "after the edit")`, `setStartBar(max(0, chorusStart-1))`; status "Refrain loaded: now / after the edit, from bar N". The song, its revision and the preview are unchanged.
- A document change: the preview is invalidated (existing) and the loaded pair is cancelled, with status "Audition out of date".
- `setAuditionController(AbAuditionController*)`: null is allowed (then the button stays disabled with "No audition output").
Tests (mg_studio_tests test_section_edit_panel):
- `backlog.cap_3009.ac01_refrain_auditioned` (slot `refrainAuditionLoadsPreview`): sides differ (fingerprints), start bar = chorus-1, song fingerprint unchanged; planted: a panel built with the B side set to the song is rejected (the slot asserts that fingerprint A != fingerprint B).
- slot `refrainAuditionDisabledReasons`: no preview; no chorus; stale after an edit.
