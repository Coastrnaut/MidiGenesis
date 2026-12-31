# Research: MG-3327

## R1. Exact note key, not a hash or a metric
- Decision: compare sorted exact keys. No hashing is needed for 32 inputs.
- Rationale: CX007-0098 and the draft's AC-2 require that equal scores never make two previews identical. A sorted key list
  is exact.

## R2. Engine played
- Decision (2026-12-25, research): `LoadResult::engineSwaps` (MG-4274), the compiler's own list with bars, not the warning text.
- Fixture: `ra_reversible_palindrome` on a one-bar section refuses and falls back (fallback_stage_check.cpp:91). Plan A
  declares the engine that the warning names as used. Plan B declares `ra_reversible_palindrome`. The cell's random stream is keyed by
  the cell, not by the engine (compiler.cpp:732-735), so both are expected to give the same notes and the label `identical`.
  If the implementation finds the notes differ (for example, through engine-specific parameters), the case is not weakened.
  The difference is reported to the lead as a finding, and the case asserts the exact label rule (identical exactly when the
  key lists are equal) and the engines row.

## R3. Resolution
- Decision (2026-12-25, research): exact fractions of a quarter note (`Rational`), so there is no common multiple that could
  overflow and nothing to refuse. The largest product compared is a tick (32 bit) times a resolution (15 bit).

## R4. Shared helpers
- MG-3335 specifies note and metadata layers for SMF diff. Whichever of MG-3335 and MG-3327 lands first owns a shared
  note-key helper. Decided 2026-12-31: nothing is shared. MG-3335 compares events of two files by track and order, this feature
  compares songs whatever track holds a note.
