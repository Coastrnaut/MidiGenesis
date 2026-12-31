# Contract: range and selected notes (MG-2888)

| Call | Range | Choice number | Shared notes | Notes selected in a roll |
|---|---|---|---|---|
| choose, the first or a further time | the chosen one | plus one | none | those of the range on the tracks it edits |
| renew | replaced | unchanged | unchanged | unchanged |
| clear | none | unchanged | unchanged | the shared notes |

**With MG-4079 (2026-12-31)**: the notes that the person chose before the bars are kept in the shared notes, and `newest()` says that the bars are what
is selected. "none" in the first row then reads "unchanged, not in use"; "renew" is `setRange(..., SelectionCause::Derived)` and the choice number is
`gesture()`. What the person sees is the same, with one difference: when the bars are taken away, the notes chosen before are selected again.

`setRange` (MG-435) is kept for its tests: an equal range stays silent, and the shared notes are left alone. The views use `chooseRange`.
