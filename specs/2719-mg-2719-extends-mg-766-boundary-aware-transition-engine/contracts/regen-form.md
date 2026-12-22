# Contract: form-aware regeneration (MG-2719)

- `regenFormPosition(song, startBar, endBar)` returns RegenFormPosition (data-model.md). Unknown position: index -1,
  count 0, reason "no sections".
- `shapeRegenBoundary(notes, pos, ctx, a, b, role, low, high)`: when pos.onBoundary, calls the MG-766 step with
  pos.cue, cellStart a, cellEnd b; otherwise no change. No random draws.
- With `RegenSpec::formAware = false`, every output, report field and log line equals the pre-feature behaviour.
- With the flag, each track's log line ends with "; form: <section> -> <next|none> (<reason>)" (one line per track
  stays, as checkRegenReport requires).
