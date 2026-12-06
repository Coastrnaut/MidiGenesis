# Data model: Located voice-leading checkers (MG-742)

## VoicedPassage

| field | type | rule |
|---|---|---|
| `passageId` | string | from `passage_id` or the song title |
| `ppq` | int | 480 for note lists; the song's PPQ otherwise |
| `voices` | list of Voice, role order (index 0 highest) | at least one; names unique |
| `key` | optional {tonicPc 0..11, mode major/minor} | absent -> `no_key` |
| `chords` | list of ChordSpan, sorted, non-overlapping | empty -> `no_chord_map` |
| `texture` | optional string | `two_voice`, `chorale`, `pop`, `song`, other; `pop` turns on the `scope` evidence field |
| `phraseEnds` | list of ticks | each a span onset (not used by `vl.*` rules) |
| `timeMap` | optional pointer to the song's TimeMap | absent -> definitions section 2 formula |

**Voice**: `name`, `track` (0-based index in role order; for songs the track index), `low`, `high` (inclusive), `notes`
(sorted by onset, non-overlapping: `onset`, `duration` > 0, `pitch` 0..127).

**ChordSpan**: `tick`, `duration`, `roman` (definitions vocabulary or unknown), `rootPc`, `pcs`, `seventhPc` (optional).
Consecutive spans with equal roman and pcs are merged before checking (definitions section 2).

## Finding (`mg.theory.finding/1`)

`ruleId`, `subtype` (optional), `definitionsSha256`, `tracks`, `voices` (upper first), `bar`, `beat` (double), `tick`,
`severity` (`warning` | `info`), `evidence` (Json; per-rule fields of the MG-728 contract table plus `reading`,
`preprocess` = `none`, for `pop` passages `scope` = `convention` | `sourced`, and for `vl.voice_crossing`
`reading_d1` = `onset_count`),
`labelSource` = `checker`.

## NotApplicable

`ruleId`, `tick` (optional; absent = rule level), `reason` (`no_chord_map`, `no_key`, `no_upper_pair`,
`unknown_chord`).

## VoiceCheckReport

`reading` (`definitions` | `metric.voice/1`), `findings` (sorted: tick, rule id, voices, subtype), `notApplicable`,
`observations` (metric reading only: map metric id -> count for the four rate metrics).

## Refusals

| code | when |
|---|---|
| `theory.voice_not_monophonic` | a voice's notes overlap (definitions reading); names the voice |
| `theory.notes_invalid` | a note list fails the MG-728 exit-5 field list; names the field |

## Metric reading identities

For metric m with rules R(m) and observation count O(m): `unknown(m) <=> O(m) == 0`, and otherwise
`raw(m) == double(count of findings with rule in R(m)) / double(O(m))`.
