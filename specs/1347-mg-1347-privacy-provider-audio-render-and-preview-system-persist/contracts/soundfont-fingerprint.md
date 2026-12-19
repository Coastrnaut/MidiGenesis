# Contract: SoundFont approval resolution (MG-1347)

`resolveBackend(settings, manifests)`:

- The approval is looked up by the fingerprint of the file's current content (FR-001, FR-002).
- After a content swap at the same path (any size and timestamps, within the 2 s window of the last fingerprint, or with
  a new creation or metadata-change time) the result is `code == "soundfont.unapproved"`, `usingFluidSynth == false`,
  the oscillator backend, and a reason naming the new fingerprint's first 12 hex digits (FR-003).
- No manifest file is created or changed (FR-004).

`soundFontFingerprintReads()`: number of full SoundFont reads made for fingerprints in this process; read-only, for
checks (SC-003).

Test name of record: `backlog.cap_0061.ac01_revoke_soundfont_approval_content_ch` (QtTest slot
`revokeApprovalOnContentChange` of `test_fluidsynth_loader`).
