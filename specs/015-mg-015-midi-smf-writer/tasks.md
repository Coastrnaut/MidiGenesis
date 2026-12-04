# Tasks: MG-015 MIDI SMF writer

**Input**: spec.md, plan.md
**Tests**: required (constitution §V). `[x]` = verified by gate evidence in `.autonomy/evidence/MG-015/`.

- [x] T001 Write independent byte-level and readback tests (FR-001..005)
- [x] T002 Implement writer and conductor track (FR-001..004)
- [x] T003 Gate and record evidence

## Dependencies

Tests before implementation; gate run after all tasks; evidence recorded last.

## Follow-up 2026-12-03: research mismatch item 10 (C08), SMF v2 rewrites are reported

- [x] T004 `compositionToSmf(c, version, SmfExportReport*)` returns every same-key overlap the version 2 writer rewrites
  (track, key, note ids, old and new ticks; `SmfExportReport::describe()` lines); the written bytes are unchanged.
  `exportBundle` returns the report of full_composition.mid (`BundleResult::midiRewritten`) and `midigenesis export`
  prints one `midi_rewritten:` line per rewrite. Tests: test_smf_export_v2 (overlapRewritesAreReported,
  bundleReturnsTheMidiRewriteReport), core.smf_overlap_report, cli.export_midi_rewritten. Evidence:
  .autonomy/evidence/MG-015/fix-item10-rest-red.log, fix-item10-rest-green.log. spec.md/plan.md unchanged (follow-up
  note only).
