# Contract: archive description and render presence (MG-2461)

- exportArchive: new archives hold `description/archive.json` and `description/README.txt`, both listed in
  mgarchive.json entries; snapshot, snapshot manifest and renders unchanged byte for byte.
- inspectArchive / import: accept the two names; any altered or unlisted entry still refused (ws.archive.entries,
  checksum errors) as MG-354.
- archiveRenderPresence(inspection, reader) -> RenderPresence; read-only.
- `midigenesis_ws restore` output: today's three lines, then one render line ("renders: all N heads present" or
  "renders missing for: <branch names>" with the reason), then "description: present" or "description: none (written
  before descriptions)". JSON output gains `renders` and `description` members.

| Test | Program | Planted |
|------|---------|---------|
| backlog.r8_188.ac01 | mg_qt_tests test_archive_description roles_and_formats | no-description |
| backlog.r8_188.ac02 | mg_qt_tests test_archive_description self_contained | unlisted-format, notes-mismatch |
| backlog.r8_188.ac03 | mg_qt_tests test_archive_description open_report_renders | no-render-section, altered description refused |
| core.archive_description_standalone | mg_core_tests archive_description_check | unknown table marked, pattern overlap refused |
