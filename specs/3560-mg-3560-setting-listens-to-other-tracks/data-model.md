# Data Model: A fair-pair setting that really listens to the other tracks

## Regeneration options (RegenSpec)

| Field | Default | Meaning |
|---|---|---|
| listen | false | fresh notes fit the listened-to tracks (no clash) |
| songMotif | false | each section start in the region opens with the song's motif; needs `listen` (`regen.listen_required`) |

## Regeneration report (RegenReport)

| Field | Meaning |
|---|---|
| listenMoved | fresh notes moved to a pitch without a clash |
| listenLeftOut | fresh notes left out: no pitch within 6 semitones fits |
| songMotifPlaced | section starts opened with the motif |
| songMotifLeftOut | section starts where no shift fits |

## Fair pair

| Setting | Side A | Side B | Record label of the setting side |
|---|---|---|---|
| Listens ("fits the other tracks") | plain generation | listens | `native, listens: fits the other tracks` |
| ListensMotif ("fits the other tracks and repeats the song's motif") | listens | listens + song's motif | `native, listens: fits the other tracks and repeats the song's motif` |

Methods: SideMethod gains Listens and ListensMotif. Fair pairs: {Plain, JoinsBars}, {JoinsBars, JoinsBarsMotif}, {Plain, Listens}, {Listens, ListensMotif}; any other pair of known methods is "two settings differ".

Refusals (before anything is stored): `fair_ab.drum_track` (the track is drums or percussion), `fair_ab.no_other_tracks` (no listened-to track has a note in the chosen bars), `fair_ab.no_motif` (the track has no bar with two onsets).
