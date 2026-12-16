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
## R7 Interrupted replace (amendment 001)
- Finding: a stop between the two renames leaves `<safe>.previous-T` and a finished `<safe>.partial-T`, and no target.
- Decision: put the old bundle back. Rationale: no result told the person the new copy was finished, and a restored old
  bundle is what a returned error already gives. Alternative: finish the replace from the staged copy. Rejected: it would
  act on an earlier run's consent.
- Alternative: a journal file beside the bundle. Rejected: one more file in the person's folder that can itself be stale.
## R8 Who may put a bundle back while another export runs
- Decision: `platform::NamedProcessLock`, one per parent folder. Alternatives: a lock file beside the bundle (visible
  file, must be cleaned up, refused in a folder the user may only partly write); the process id inside the token
  (process ids are reused, and an id says nothing about a process on another computer).
- The POSIX lock file belongs to one user (mode 0600), so the user name is part of the lock name; otherwise a second
  user could never export into a shared folder.
## R9 Complete or not
- Decision: files listed in the manifest are present. Alternative: compare every hash. Rejected: a person may have edited
  a file in the old bundle, and refusing to put that copy back would protect it less.
## R10 Loss report of the amendment draft
- MG-648 (state pass) writes `export_report.json` into every bundle and returns it as `BundleResult::dropReport`; CTest
  `core.r6_export_drop_report` checks every planted case, the counts, the order and repeat identity. Two wordings of the
  draft differ: items are located by track and tick (the bar only in the text of key changes), and a song without losses has an empty
  list and total 0, not the word "none". Decision: keep MG-648's format; it is a published schema.
