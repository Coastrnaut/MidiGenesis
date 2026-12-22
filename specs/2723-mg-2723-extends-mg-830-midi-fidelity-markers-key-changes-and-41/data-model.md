# Data Model: MG-2723

## Section mark
`mg:section {"bars":int>=1,"energy":0..1,"label":string<=64,"tension":0..1,"type":string<=64}` at barToTick(startBar),
first track. Import: the section with that startBar gets all five fields; without one a section is added (sorted by start).

## Motif mark
`mg:motif {"degrees":[int],"durations":[int>0],"id":string 1..64,"provenance":string<=256}` at tick 0, first track.
Import: appended to the song's motifs; a second motif with the same id is ignored.

## Motif-note mark
`mg:motif_note {"motif":string 1..64,"pitch":0..127}` at the note's start on its part track. Import: every note of the
parts read from that file track with that start and pitch takes the id; an unknown motif or no matching note is ignored.

Every ignored mark gives one warning import.plan_mark_ignored with track and tick.

## ReadProvenance
`marked` (bool), `involvement` ("AI-assisted"), `models`, `roles` (lists), `app`, `revision`, `licence`. toJson gives
`{"app","involvement","licence","marked","models","revision","roles"}`.
