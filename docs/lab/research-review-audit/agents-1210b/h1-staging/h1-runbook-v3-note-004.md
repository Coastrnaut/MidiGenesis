# H1 runbook v3, note 004 (2026-12-11 ~11:45 EST, research lead): the mg_evidence binary and the case fix

These facts fill note 003's P11 and script-record item 3a.6. The lead supplied them, and research checked them against the diff.

- **mg_evidence binary:**
  - path: `C:/GIT/MidiGenesis-tmp/study400/bin/mg_evidence.exe`
  - sha256: `1308c1758b8da165bf624e5d49e11fe9e503163549bf688bab10a083a45334a0`
  - built from 9e73678b7, on chore/evidence-sha256-lanefiles. That branch's tip is f8f25d413, which adds only a test fix.
- **study400-prep:** the tip is b588b9314. `git diff 0b56d5abd b588b9314` touches only three files:
  - tools/evidence/hash_commands.cpp: the holdout folder match now ignores case, through git's `icase` pathspec and a lowercase component check;
  - tests/evidence/hash/hash.cmake: the planted fixture adds the folders R6-Holdout and HoldOut;
  - tests/r6/end_user_paths/honesty-reasons.json.

  No study400 script changed, so the six script blob sha256s that the RT re-check passed (acd5d3efe) still hold. Follow-up F-1 from note 003 is closed.
- **On main:** 0b56d5abd is in main 2eb9ba710, which is under gate G-R8-2. b588b9314 goes into the next gate. The lead sends the main sha that contains it once that gate is recorded. P7 is met only then.
- **What RT does at H1:**
  1. Run `certutil -hashfile <path> SHA256` on the binary path and compare the result with the sha256 above. If they differ, stop.
  2. Run the 4d items 4 and 7 that note 003 left open, on the main sha.
