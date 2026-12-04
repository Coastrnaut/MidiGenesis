# Quickstart: validate MG-830

Prerequisites: Release build of the slot (`cmake --preset windows-msvc`, `cmake --build --preset windows-msvc-release`).

1. Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_smf_import_markers|core\.r6_smf_import_key_changes|cli\.r6_export_report_every_path|unit\.r6_mcp_export_report)"` -> `Total Tests: 4`.
2. Run them: `ctest --preset windows-msvc-release -R "<same regex>" -j 8` -> 4/4 pass.
3. Manual look (Git Bash, Release folder):
   - `midigenesis mgl compile tests/fixtures/r6/midi_fidelity/overlap_lydian.mgl --out a.mid --project a.mgproj` ->
     stderr shows `export_report: a.mid items=2`, one `midi_rewritten:`, one `midi_key_approximated:` and two
     `export_drop:` lines.
   - `midigenesis midi-export a.mgproj --dir out` -> the same lines (header names `a.mid`).
4. Import side: the core tests print each fixture's sections/keys and warnings; see contracts/export-report.md and
   data-model.md for codes.
