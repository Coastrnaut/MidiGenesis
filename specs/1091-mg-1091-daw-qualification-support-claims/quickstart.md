# Quickstart: check MG-1091

1. Through the test token: `ctest -R "^governance\.daw_(support|reaper_reports)"`; all pass on a clean clone.
2. `mg_repo_check daw-support --generate --summaries tests/daw/evidence` equals the guide's marked region.
3. Export a song; `daw_import_checklist.md` names export version 3, lists only `passed` hosts, says "not run" for the
   rest, and describes opening the export folder.
4. Exported `.mid` bytes equal the pre-change bytes for the export test fixtures.
