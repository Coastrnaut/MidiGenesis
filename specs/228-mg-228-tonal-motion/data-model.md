# Data model: MG-228

- **KeySegment**: `start`, `end` (ticks, contiguous), `tonic` (pitch class), `minor` (bool), `kind` ("key" or "tonicization").
- **CadenceBoundary**: `at` (tick: onset of the segment's final tonic), `segment` (index into key segments; key segments only).
- **TonalPlan**: `segments` (key segments in time order; tonicization regions are listed with kind "tonicization" and lie inside a key segment), `chords` (`prog::HarmonySpan`, one per bar), `cadences`.
- **Errors**: `tonal.infeasible`, `tonal.unsupported_key`, `tonal.unknown_strategy`.
