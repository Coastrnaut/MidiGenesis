# Research: A length in time, a flag for every brief field, and notes that count in the metre

## R1 Why 6/8 sounds like 4/4 today

The drum, bass, arpeggio and accompaniment engines take the note under the fraction bar as the beat, which is an eighth in 6/8. The drum pattern of one 4/4 bar then
fills the first four eighths, and the clap falls on eighths 2, 4 and 6.

## R2 Where to switch

- Decision: a switch in the song request, passed on in the context that every engine receives. Off by default, stored when on.
- Rationale: stored songs, golden files and the profiles with their own 6/8 keep their notes; a song made with the switch is made again with it.
- Alternatives considered: a new engine parameter (changes the catalogue and is easy to forget for one engine); always on (changes stored songs, an owner decision).

The second reader found two gaps on 2026-12-13. `--meter 6/8` alone had changed the notes of a command people already use, so the switch has its own flag now.
And notes made later (bars made again, variations) forgot the counting, so the song keeps it and one function reads it for all of them.

## R3 The patterns in dotted beats

A dotted beat has six sixteenths. Kick and snare take the places of beats 1 and 2; hats play eighths; the fill takes the last half of the beats, rounded down.
Bass styles split the bar at a dotted beat and run in eighths; arpeggios play three or six notes a beat; accompaniments use figures of three or six eighths.

## R4 Length

Bars = seconds x tempo / 60 / quarters in a bar, rounded. The existing length option spreads them over the form.

## R5 Fields that change no note

The offline engines have no input for mood, constraints, layers and tuning. Guessing one would be a hidden change; the command keeps the text and says so.
