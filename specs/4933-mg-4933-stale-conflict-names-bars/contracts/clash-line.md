# Contract: the line and data of a stale conflict (MG-4933)

- Line: `<track>, bars <ranges>: held back, it clashes with <other part> in bars <shared> (context_stale)`. One shared bar: `in bar 5`.
  Other part unknown: `another part`. (Wording: default, waiting for the owner.)
- JSON, in `missing_parts[]` only when there are shared bars: `clash_with` (text), `clash_bars` (list of whole numbers).
- Every other missing part: as before.
