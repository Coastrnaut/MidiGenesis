# Data model: MG-439 Harmony lane

No persisted schema change; transient read model and edit types (see plan.md for fields).

Validation:
- symbol: `theory::parseChordSymbol` must succeed (else `harmony.bad_symbol` with the parser's message)
- position: bar >= 0, 0 <= beat < numerator of the meter at that bar (`harmony.bad_position`)
- lengthBeats >= 1 (`harmony.bad_length`); the length in ticks is lengthBeats x ticksPerBeat(bar)
- key: tonic 0..11 and `theory::findScale(scale)` succeeds (`harmony.bad_key`); SetKeyChange replaces an existing key change at the same bar, so there is at most one per bar; at bar 0 it sets the song key
- RemoveKeyChange on a bar without one: `harmony.no_key_change`
- an edit that makes the edited/added chord overlap a chord it did not overlap before: `harmony.overlap`
- locked chord: SetSymbol, SetSpan, DeleteChord refused (`harmony.locked`); SetLock always allowed
- identical value: `harmony.no_change`
- references: `harmony.stale_reference`; commit against a changed song: `harmony.stale_preview`

Preview region (authorized regeneration bars, half-open): SetSymbol = the MG-111 region; SetSpan = union of old and new
spans; Add/Delete = the chord's span; SetLock and key edits = empty region (startBar == endBar).
