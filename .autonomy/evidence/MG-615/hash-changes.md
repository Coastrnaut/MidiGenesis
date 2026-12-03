# MG-615 fixture hash record

## Kept (asserted unchanged by tests)
- Corpus MIDI pins: all entries of tests/fixtures/mgl/corpus/corpus.json `midi_sha256` (test_mgl_corpus
  everyPlanCompilesAndReproducesItsPin) - unchanged; MIDI export does not write motifs or note motif tags.
- Compiler reference MIDI digest `reference_midi_sha256` in tests/fixtures/mgl/compile/oracle.json (test_mgl_compiler
  referenceDigest) - unchanged.
- cli.mgl_corpus_reproduce (two compiles byte-identical) - unchanged.
- Frozen metric baseline tests/fixtures/metrics/baseline_v1.txt (core.metric_baseline) - unchanged: the baseline
  fixtures have zero or one motif, so the main-theme rule gives the same values (c_major_song 1.0, reference_trance 0.5),
  and the unknown fixtures stay unknown.

## Changed (explicitly, with reason)
- No pinned fixture hash changed. No test fixture file was edited.
- Not pinned anywhere, but changed by design: the score/project JSON of a compiled MGL plan that plays a THEME or PHRASE
  now has `motifs[]` entries and `motifId` on the tiled notes (FR-001..FR-003). Workspace revision digests and
  `.mgproj` bytes of such compiles therefore differ from pre-MG-615 compiles of the same plan and seed; MIDI bytes do not.
- docs/metrics/metric-catalog.md and docs/metrics/metric-registry.json: regenerated with `metric_tool write-docs` for the
  new definition and unknown text of longform.theme_recurrence (core.metric_catalog_target passes).
