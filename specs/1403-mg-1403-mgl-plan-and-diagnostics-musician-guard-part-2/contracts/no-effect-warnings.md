# Contract: no-effect warnings for DENSITY and ENERGY (MG-1403)

Surfaces: `midigenesis mgl validate` (`lint.directive.no_effect`, warning), compile and preview
(`mgl.compile.no_effect`, warning). Exit codes unchanged (warnings do not fail validate unless the existing strict
option is used).

1. `track <T>: DENSITY has no effect (no section of the track plays ENGINE material with it)`, or
   `(every ENGINE section of the track sets its own DENSITY)`. Path `/tracks/<i>/density`.
2. `track <T> in <S>: DENSITY has no effect (the section is not played by the track | is muted | plays a theme, not an
   ENGINE)`. Path `/tracks/<i>/overrides/<k>/density`.
3. `section <S>: ENERGY has no effect (no track plays the section and no PATCH note falls in it)`. Path
   `/sections/<i>/energy`. Not raised for a neutral ENERGY 0.5 without a ramp.

Each has a hint saying how to make the directive act or that it can be removed. Notes are never changed.
