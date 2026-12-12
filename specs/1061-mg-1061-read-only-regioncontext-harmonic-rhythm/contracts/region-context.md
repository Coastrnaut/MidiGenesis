# Contract: region context (MG-1061)

## include/midigenesis/generators/region_context.h (namespace mg::edit)
- `RegionContext buildRegionContext(const Composition&, const RegenScope&, StableId track)` - const input, never
  reads outside [0, song end).
- `JoinDiagnostic joinDiagnostic(const Composition&, const RegenScope&, StableId track)`.
- `std::string joinDiagnosticText(const JoinDiagnostic&)` - one line per field, stable order (used by tests and later
  kit reports).
- `ContextApplication applyContext(std::vector<Note>& fresh, const RegionContext&, int low, int high,
  const std::vector<Note>& retained)` - returns counts {delayed, dropped, targetSkipped, unavailable}.

## edit.h
- `RegenSpec::contextAware` (bool, default false). With false, outputs are byte-identical to MG-1059.
