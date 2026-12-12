# Research: MG-1041
## R1 Current behavior (planning note 2.2)
- Fixed staging `<safe>.partial` removed with remove_all first; existing bundle moved to `<safe>.previous` (removed
  first) then deleted: silent replace and deletion of user folders with those names. Decision: fix per FR-001..FR-003.
## R2 Consent location
- Decision: option in BundleOptions (library), flag in the CLI, prompt in the GUI (open question 5 default).
- Alternative: GUI-only check: rejected, CLI scripts would still replace silently.
## R3 Traversal
- Finding: `safeFileName` removes `..` and separators, so no path escapes today, but it silently rewrites a traversal
  attempt. Decision: refuse `..` segments (explicit), keep separator rewriting for titles like `AC/DC`, re-check the
  final path is a direct child.
## R4 Repeat identity
- Finding: no timestamps in bundle JSON; generation_settings holds build info (same on one build); preview.wav depends
  on the audio backend. Decision: declare these in `identity`; test byte identity with audio off and on (wav excluded).
## R5 Callers that might re-export into one folder
- To check at implement: tests/cli/studio/parity/parity_check.cpp (guiDir "song" twice), studio_album_export, qt
  library batch; set replace only where the test intends a re-export.
## R6 Readers of manifest.json
- To check at implement: `midigenesis reproduce` and any test that hashes or compares manifest.json; the `identity`
  block is additive (new key), so readers by key are unaffected; any pinned hash of a manifest is regenerated with a
  reason or the block is placed to keep pinned fixtures valid.
