# Data model: MG-766

- **EngineMode** (MG-760): `default` | `boundary-aware`; unchanged.
- **Transition cell**: an ENGINE cell (track x section) whose ran engine has registry category `transition`;
  fields used: notes, `FormCue` (sectionIndex, sectionCount, cadences[start,end,type,root,targets]), span
  `[cellStart, cellEnd)`, role, register `[low, high]`.
- **Boundary window**: `[w, cellEnd)`, w = start of the bar holding `cellEnd - 1`; exists only when
  `0 <= sectionIndex < sectionCount - 1`.
- **Arrival root**: pitch class of the declared chord root at `cellEnd`, else key tonic.
- **Approach tones**: nearest scale pitch class above and below the arrival root (root excluded).
- **Rule set**: `transition.pickup_approach`, `transition.pickup_end`, `transition.fill_ramp`; invariant: disjoint
  from `e29HeldOutGuardIds()`, no `seam.` prefix.
- **By-construction labels** (contract only): `seam.closing_tonic`, `seam.closing_long_note`, `seam.density_step`.
- State: none persisted; pure transformation per compile.
