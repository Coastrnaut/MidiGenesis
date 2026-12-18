# Quickstart: MG-3677

1. Build Release (`agent-ninja-release`) and run `ctest -C Release -R "^core\.occurrence_sidecar$|^cli\.midi_export_occurrences$|^core\.edit_trace$|^cli\.chart_edit_trace$"`.
2. By hand: export `tests/fixtures/chart/funk-002.mgchart` with `--occurrences a.json`, re-pitch a note with
   `chart-morph` (keep its result as trace.json), export the result with `--occurrences b.json --lineage-sidecar a.json
   --lineage-trace trace.json`, then `occurrences join --trace trace.json --before a.json --after b.json`: the changed
   note has the same logical id on both sides.
3. Run any step twice: outputs are byte-identical.
