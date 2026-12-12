# Data model: MG-1063

## RhythmGuide (value, immutable after construction)
- `role` (string, "kick"), `spanStart`, `spanEnd` (ticks, half-open, 0 <= start < end)
- `onsets`: sorted by tick, unique ticks: `{tick, velocity 1..127, accent bool}`
- Validation: refuses empty span (`rhythm_guide.bad_span`), negative tick (`rhythm_guide.bad_tick`), no kick note
  (pitch 35/36) starting inside the span (`rhythm_guide.empty`). Duplicate ticks keep the loudest velocity.

## GuidedBassControls
- `energy` 0..1 (default 0.5), `space` 0..1 (default 0.25); outside -> `rhythm_guide.bad_control`.
- Operation id/version: `bi_kick_guided`, 1.

## Guided bass output
- Notes sorted by start; each start in the span; duration >= 1 and ends at or before the next bass onset and the
  span end; velocity 1..127. Shared onset = equal to a guide onset; complementary = an off-beat eighth with no guide
  onset.

## KickBassRelationship (analysis)
- `shared` (count), `complementary` (count), `kickAccents` (count), `identical` (bool),
  `findings` (MG-1054 Finding: `rhythm.accent_displaced` hard/violated, `rhythm.identical_rhythm` advisory).

## ComposeRequest
- `coordinatedKickBass` bool, default false. Report note `coordinated kick-bass route` when on; per-section
  fallback note `section <label>: coordinated bass fell back to <engine> (<error code>)`.
