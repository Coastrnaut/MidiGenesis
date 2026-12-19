# Research: MG-1414

- Decision: run the studio commands in process through `executeRequest` on the document's open service. Rationale: one
  code path gives identical bundles; spawning the CLI would conflict with the project lock the studio holds.
  Alternatives: QProcess midigenesis_ws (lock conflict, slower); calling the album store's export directly (a second
  path that could drift from the command's manifest).
- Decision (superseded 2026-12-19: docked as `dockAlbum`, see plan.md "Docking and version notes"): not docked in this feature. Rationale: docking touches the IA catalogue, panel help, shell layout and
  levels, the generated panel reference and a frozen before-fixture; the lead integrates docking as one change.
- Decision: the test compares bundle file bytes and both results' file hashes; the export record file
  (`album.export.manifest.json`) is compared through its file list.
