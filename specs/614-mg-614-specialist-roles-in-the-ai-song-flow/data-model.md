# Data model: MG-614

## SpecialistAssignment (core, in memory)

| Field | Type | Rule |
|---|---|---|
| role | string | one of the five specialist ids |
| track | string | score track name; empty when no track fits |
| section | string | plan section name the window covers; empty when none |
| fromBar, toBar | int | 1-based inclusive score bars of the window |
| reason | string | why no track (when track empty) |

Windows of different roles never share a (track, section).

## Guard facts (Json object, core)

`label` ("guards, not quality judgements"), `track`, `section`, `notes`, `low`, `high`, `range`, `stepwise_share`,
`interval_entropy`, `strong_beat_chord_tones` (null without chords or for drums), `register_overlap` (share of notes
inside another pitched track's range; null for drums), `bars_covered`, `song_bars`, `plan_bars`.

## Staged counts

`Coordinator::stagedByRole()`: map role → count of proposals with status staged or restaged; every role in the session
order appears (0 included). Exposed in `toJson()["staged_by_role"]` and one run-log line.

## Resume record (GUI, existing JSON)

`params.roles`: array of role ids; absent or empty = default session roles. No version change.
