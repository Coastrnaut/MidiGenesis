# Research: MG-4052

## R1 Where the check runs

- Decision: inside InstrumentPreviewPanel: `backend()` and `preview()` call `ensureCurrent()` first.
- Rationale: every sound path takes the backend from the panel (mainwindow.cpp loadSongPaused, song play, measureMeters,
  the export, the key auditioner and instrument browser lambdas, the export assistant), so one check point covers all of
  them, including later callers; the check runs before the caller loads the transport.
- Alternatives: a check in each caller (7 places, easy to miss one later); a file watcher (fires late, misses network
  shares, still needs the check at use); a content check inside FluidSynthBackend::render in mg_core (a full read of the
  SoundFont per render, and the record is written from the kept result anyway).

## R2 What the check compares

- Decision: the SoundFont's fingerprint now (MG-1347's remembered fingerprint, through a new public
  `qt::soundFontFingerprint(path)`) against the one seen at the last resolution; a missing file is the text
  "missing:<code>". Equal: nothing happens. Different: resolve again with the settings of the last resolution.
- Rationale: a settled file costs one stat (FR-005); a replaced, deleted or restored file is noticed (FR-002, FR-003,
  FR-006); the approval rule itself stays in resolveBackend.
- Alternatives: resolve again at every use (also loads the library and probes path spellings each time); compare only the
  file's times (MG-1347 showed times alone can miss a rewrite).

## R3 The settings used by the check

- Decision: the settings of the last resolution, kept by the panel, not the text fields.
- Rationale: a half-typed path in the panel must not change what plays until the person presses Apply.

## R4 Banner before sound

- Decision: resolve() sets the fallback banner and status and emits backendChanged (transport invalidated, render cache
  cleared) before `backend()` returns, so the caller loads and plays only afterwards.
- Test: a probe on TransportService::stateChanged records, at the first change after each action, whether the panel's
  fallback banner (instrumentFallback) is shown and which code the resolution has.

## R5 Planted variant

- Decision: the test's oracle is a plain function over an observation (the result used, the fingerprint of the file on
  disk). Planted, the observation is built from the kept result taken before the replacement, as the code did before the
  fix; the oracle must report it. No product switch is added.

## R6 Settled-file cost

- Decision: the test sets the SoundFont's modification time an hour back (QFile::setFileTime) so MG-1347's 2-second window
  has passed, and checks with `soundFontFingerprintReads()` that a preview of the unchanged file reads it 0 more times.
