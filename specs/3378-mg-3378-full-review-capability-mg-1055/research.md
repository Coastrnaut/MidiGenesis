# Research: MG-3378

## R1 Pedal-sustained = MG-3056 pedal_held

Replaced on 2026-12-31 by FR-001: a pedal that holds nothing doesn't count. What follows is the record of the first decision.

`measure` (playing_report.cpp:107-115, 126-129) counts pedal time under every gap, the gap before the first note
included. Decision: pedal-sustained time is exactly those ticks, so shares and absolute values agree. Alternative (only
after a note): rejected, it would disagree with pedal_held.

## R2 Beats per span
`beatsAt` uses the beat length at the span start; summing per span follows meter changes. Seconds use
`tickToSeconds(to) - tickToSeconds(from)` per span (tempo map).

## R3 Arrangement length
The range end is `song.endTick()` = max(note end, section end), or the scope end. Decision: arrangement length is the range;
the planted fault "last note end" must fail on a fixture whose last section ends after its last note.

## R4 Hanging-note values
imported = the note's end - start as imported; repaired = proposed end - start; pedal-sustained = pedal-down time from the
proposed end to the next pedal-up or track end; arrangement = the song's length. The repair preview text is unchanged.

## R5 Planted faults (case `planted` in playing_report_check, driven by a test-only mutation of the inputs)
- D1 pedal time counted in note time: a fixture where note_beats must stay 4 while the pedal holds 2 more.
- D2 arrangement from the last note end: fixture with the last section 4 bars after the last note.
- D3 one summed field: JSON must not contain `duration_beats` or any field equal to note+pedal.
- D4 imported length reported as arrangement: the hanging fixture's imported_beats differs from arrangement_beats.
Each check compares against hand-computed values, so a reverted or mis-built implementation fails.
