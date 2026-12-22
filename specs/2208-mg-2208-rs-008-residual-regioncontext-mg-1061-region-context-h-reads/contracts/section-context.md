# Contract: chosen context section

- `RegenSpec::contextSection` set without `contextAware` → `regen.context_required`.
- Outside 1..sections, zero bars, or [start, end) overlapping the regenerated bars → `regen.context_section`
  ("context section N (label, bars X-Y) ..."); the song is unchanged.
- Section end <= region start → before window = [section start, section end); section start >= region end → after window
  = [section start, min(section end, song end)).
- `RegionContext buildRegionContext(const Composition&, const RegenScope&, StableId, const ContextWindows&)`; the old
  three-argument form is unchanged.
- Report: `contextSection` (1-based, 0 when none), `contextWindowBegin`, `contextWindowEnd`.
