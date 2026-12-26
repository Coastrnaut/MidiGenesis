# Research: MG-4575

## R1. The four, by run on fc642405e1

| Chart | Output today |
|---|---|
| `BEND` after the notes | `chart.control.outside line 8: BEND is never played: it comes after the last notes of pattern 'a' ...` |
| `BEND 9 0 > -2 4` under a 16-step note | nothing |
| `mute KIT` with PERC | nothing from the mute; 8 PERC notes gone |
| notes in bars 1 and 4 | only `midi-export`: `no notes start in bar 2 3 (fine if meant)`; 3839 silent ticks |

## R2. Where to look

- **Decision**: the built chart. **Rationale**: a bend's end, a ringing note and a silence are known only there. **Alternative**: the reader's lines,
  as for unplayed controls; it doesn't know the places.

## R3. Do they fail a check?

- **Decision**: no. **Rationale**: a fall-back, a mute and a stop can be meant; `--strict-warnings` is used by unattended runs, which would stop.
- **Alternative**: count them. A later choice of the owner.

## R4. One rule for silence

- **Decision**: move the judge's rule and share it. **Alternative**: a second copy; two limits would drift apart.

## R5. Which lanes of a mute are a surprise?

- `mute KIT` covers KICK, SNARE, HATS, CYM, TOMS, CONGA and PERC in funk. The first five are what people call a drum kit.
- **Decision**: name notes whose own pattern isn't a KIT pattern, as `over` does. **Alternatives**: a fixed list of five lanes (it would name a conga that
  somebody wrote into the KIT pattern, and be a second rule beside `over`); change what KIT covers; that changes songs.

## R6. The second bend

- The return to 0 stands 30 ticks after the bend's end. Research measured 3.5 as letting go early and 3.7 as right for a note to step 17.
- **Decision** (ruling 323): 0.3 of a sixteenth before the written end, at the latest at the pattern's end, worked out for each note, because the program always waits 30 ticks, whatever
  `unit=` is. **Alternative**: a fixed 3.5; wrong for every other note.

## R7. Why not in the chart's list of problems

- That list goes into the check, its rules version, the stored record and `factory.judge.warnings`. **Decision**: fields of the built song, as `takeWins`.
  **Alternative**: notes under a new rules version, as in MG-4501; more work and nothing gained for a warning that two commands print.
