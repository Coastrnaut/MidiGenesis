# Data model: MG-687

## VoiceLine
- label: `top1`..`top8`, `bottom1`..`bottom8`
- order: 0..15 (top ranks first, then bottom ranks)
- notes: one note per onset, onset order, duration > 0
- Rules: `topK` is the K-th highest distinct pitch at onsets with at least K pitches; `bottomK` the K-th lowest; a line identical to an earlier one is dropped; empty lines are dropped.

## MotifSearchVoice
- track_index, track, track_id, voice, notes (count)

## MotifSearchHit
- track_index, voice, voice order, and every MG-680 occurrence field (type, source, track, track_id, bar, beat, bar_last, start_tick, end_tick, semitones, matched_notes, motif_notes, ratio, added_notes, kept_notes, motif_offset, alternatives)

## MotifSearchReport
- schema, motif (notes, start_tick, end_tick), options (MG-680 options plus max_voice_ranks), top_track_index, voices[], occurrences[]

## UnitOccurrence (MG-270, extended)
- track, start, end, noteIds, voice (new; `top1` in top mode)

## DiversityOptions (MG-270, extended)
- voices: `top` (default) | `all`
