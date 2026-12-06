# Data model: Located voice-leading checkers (MG-742)

## VoicedPassage

| field | type | rule |
|---|---|---|
| `passageId` | string | from `passage_id` or the song title |
| `ppq` | int | 480 required for note lists; a song with another PPQ -> `input_out_of_scope` (`ppq`) |
| `meter` | list of (tick, num, den) | any meter other than 4/4 -> `input_out_of_scope` (`meter`) |
| `voices` | list of Voice, role order (index 0 highest) | at least one; names unique (songs: `<name>#<track>` on duplicates); note lists: `rank` == array position |
| `keys` | list of (tick, optional {tonicPc 0..11, mode major/minor}) | absent at a tick -> `no_key`; songs: `keyDeclared` false or a non-major/minor scale -> absent |
| `chords` | list of ChordSpan, sorted, non-overlapping | empty -> `no_chord_map` (precedes `no_key`); gaps -> `unknown_chord` |
| `texture` | optional string | `two_voice`, `chorale`, `pop`, `song`, other; `pop` turns spacing, crossing and leading-tone findings into `convention` observations |
| `phraseEnds` | list of ticks | each a span onset (not used by `vl.*` rules) |
| `timeMap` | optional pointer to the song's TimeMap | absent -> definitions section 2 formula |

**Voice**: `name`, `track` (note list: 0-based index in role order; song: composition track index), `low`, `high`
(inclusive), `notes` (sorted by onset, non-overlapping: `onset`, `duration` > 0, `pitch` 0..127; ids index + 1 while
checking range).

**ChordSpan**: `tick`, `duration`, `roman` (definitions vocabulary or unknown; songs: derived from root and pitch classes
by the plan's quality table), `rootPc`, `pcs`, `seventhPc` (optional). Consecutive spans with equal roman and pcs are
merged before checking (definitions section 2).

## Definitions finding (`mg.theory.finding/1`)

`ruleId` (`vl.*`), `subtype` (optional), `definitionsSha256`, `tracks`, `voices` (upper first), `bar`, `beat`
(double, from 1), `tick`, `severity` (`warning` | `info`), `evidence` (Json: per-rule fields of the MG-728 contract
table plus `reading` = `definitions`, `preprocess` = `none`, `scope` = `sourced` | `convention`, `kind` = `verdict` |
`observation`, `reading_d1` = `onset_count` for crossing, `possible_appoggiatura` for leading tone and seventh),
`labelSource` = `checker`.

## Metric finding (`mg.theory.metric_finding/1`)

`ruleId` (`metric.voice.parallel_fifths`, `metric.voice.parallel_octaves_unisons`, `metric.voice.crossing`,
`metric.voice.spacing_wide`, `metric.voice.unresolved_leading_tone`, `metric.voice.unresolved_seventh`), `metric`
(the voice.* id it counts for), `tracks`, `voices`, `bar`, `beat`, `tick`, `evidence` (`reading` = `metric.voice/1`,
`scope` = `metric`, `kind` = `observation`, `witness`), `labelSource` = `checker`.

## NotApplicable

`ruleId`, `tick` (optional; absent = rule level), `reason` (`no_chord_map`, `no_key`, `no_upper_pair`,
`input_out_of_scope` with `cause` = `meter` | `ppq` | `off_grid` | `short_gap`, `unknown_chord`, `key_change`).
Location-level entries: one per rule and boundary tick.

## Reports

`VoiceCheckReport` (definitions): `findings` (sorted: tick, rule id, voices, subtype), `notApplicable`.
`MetricReport`: `findings`, `observations` (map metric id -> count for the four rate metrics).

## Refusals

| code | when |
|---|---|
| `theory.voice_not_monophonic` | a voice's notes overlap (definitions reading); names the voice |
| `theory.notes_invalid` | a note list fails the MG-728 exit-5 field list or rank != position; an unknown or drum index in `trackOrder`; names the field |

## Metric reading identities

For metric m with rule ids R(m) and observation count O(m): `unknown(m) <=> O(m) == 0`, and otherwise
`raw(m) == double(count of findings with rule in R(m)) / double(O(m))`; every finding's witness holds at its tick.
