# Research: MG-3327

## R1. Exact note key, not a hash or a metric
- Decision: compare sorted exact keys. No hashing is needed for 32 inputs.
- Rationale: CX007-0098 and the draft's AC-2 require that equal scores never make two previews identical. A sorted key list
  is exact.

## R2. Engine played
- Decision: read the compiler's `mgl.compile.engine_fallback` warnings from LoadResult.diagnostics.
- Rationale: LoadResult carries no ComposeReport, but the compiler always announces a fallback as this warning
  (src/mgl/compiler.cpp:754-757), naming the track and the section.
- Fixture: `ra_reversible_palindrome` on a one-bar section refuses and falls back (fallback_stage_check.cpp:91). Plan A
  declares the engine that the warning names as used. Plan B declares `ra_reversible_palindrome`. The cell's random stream is keyed by
  the cell, not by the engine (compiler.cpp:732-735), so both are expected to give the same notes and the label `identical`.
  If the implementation finds the notes differ (for example, through engine-specific parameters), the case is not weakened.
  The difference is reported to the lead as a finding, and the case asserts the exact label rule (identical exactly when the
  key lists are equal) and the engines row.

## R3. Resolution
- Decision: rescale to the LCM of all ppq values (int64). MIDI division is at most 32767, so the LCM of 32 values could
  overflow. When it would pass 2^40, the command refuses with `studio.usage.resolution` (exit 2).

## R4. Shared helpers
- MG-3335 specifies note and metadata layers for SMF diff. Whichever of MG-3335 and MG-3327 lands first owns a shared
  note-key helper. Until then, MG-3327 keeps its key in preview_outcomes.cpp.
