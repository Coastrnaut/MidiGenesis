# Data model: MG-288

- **RegressionCase** `{name, category, build() -> Composition, metricIds[]}`. Categories: `good`, `repetition`, `incoherence`, `empty`, `voice`, `timing`, `exception`. Name unique.
- **Pinned expectations per hand-built case**: `midi_sha256`, `tracks`, `notes`, `empty_tracks`, `end_tick`, `roundtrip` (1 = re-imported MIDI is byte-identical), `metric:<id>` = `<value 9 dp>|unknown=<0/1>`.
- **EngineCase** `{name, kind (round1|strategy|mgl|mutation|crossover|evolve), run() -> fields}`. round1 fields are compared with `docs/benchmarks/round1-baseline.json`, not pinned.
- **Contrast** `{name, category, caseLow, caseHigh, metricId, minMargin, reason}`: passes when value(caseHigh) - value(caseLow) >= minMargin and both known.
- **ExceptionCheck** `{name, case, declaration, expectation, reason}`: evaluated with and without the declaration.
- **PinFile v N**: header `# mg.regression pins version=N`, `# reason: ...`, `# date: ...`, `# tolerance: 1e-9`; body `case=<name> field=<field> value=<value>`. Lifecycle: v1 created once; each intended change adds vN+1; files are never edited or deleted.
