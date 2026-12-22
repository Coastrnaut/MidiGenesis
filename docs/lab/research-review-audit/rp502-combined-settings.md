# RP-502: do settings still act in steps when they are combined, and does a section have the length asked for?

Offline, 0 USD, no model or network call. Exploratory: no registered entry, no claim that one song is better than another, and
nothing was listened to. The part up to "Results" was written before the first real result (2026-12-22, 17:14 EST).

## Questions
1. Does a section, and the file, have exactly the number of bars asked for, also at 1, 3, 5, 7, 11 or 13 bars?
2. Two settings are changed together. Does the measure of one still rise at every step, at every value of the other, and is each
   step larger than the spread between seeds?
3. Which different values give the same notes, and does the program say so?

## Program and inputs
- Drop `build-proto-a9fe87a1e0` (not gated). Copies checked against its SHA256SUMS: `midigenesis.exe` `6bb82e9b845e3438...` (full
  value in `common.py`, checked at every start).
- The 28 committed plans of `rp601-rp606-rp214-seed-spread.md`: main-01 to main-24 and album-1 to album-4. Hash list `inputs.sha256`:
  `0cb8674185d0413322f74d61f56c5ad639c240ed6e8d405fb94d6358d7a0d634`, the same as there. No plan has a TENSION line.
- Work folder `C:/GIT/MidiGenesis-tmp/research-r/runs-15/`. One program at a time, 120 s limit, batches of a minute. A batch starts only
  without a QUIET file and with fewer than four research programs running.
- Commands: `midigenesis mgl compile PLAN --seed S --out F.mid --project F.mgproj`; for question 3 also `mgl validate PLAN --lint`,
  `mgl validate PLAN --value-ranges` and `mgl effects PLAN --seed 1`.
- **Known before the run:** the single settings against the seed (page above), and how the compiler uses each field:
  `src/mgl/compiler.cpp:174` (DENSITY keeps an even share of the notes), `src/generators/tension.cpp` (TENSION moves, removes or splits a
  rounded share), `src/mgl/directives.cpp:80` (ENERGY scales the velocity, limit 127). So I expect mostly steps, some loss where velocity meets
  127, and equal notes where a part has few notes. Pairs and values were chosen with that knowledge.

## 1. Section length and form (28 songs, seeds 1 to 5)
- Every section set to 1, 2, 3, 5, 7, 8, 11, 13, 16 and 17 bars; the lengths 3, 5, 7, 11, 13 in turn; the sections in reverse order with these
  lengths; a second copy of every section at the end with these lengths. 13 versions a song, 1,820 compiles.
- Read: the start and length of each section in the project; the end of the longest track in the .mid with my own small reader, in ticks.
- **Rule:** met only if every section is as asked and every file ends exactly on its last bar line. A refused plan counts as not met.
- Also read, no rule: bars in which no note starts, notes held over a section end, and whether the number of engine-part notes rises with
  every step of the length at every seed.
- Limits, on main-01 only: first section 0, 1024, 1025, -3 and 2.5 bars. Is it refused, and with which message?

## 2. Combinations (28 songs, seeds 1 to 5, whole plan)
"Engine part" means every pitched track with an ENGINE. DENSITY and REGISTER are changed in all of them, ENERGY and TENSION in all sections.

| Pair | Values of the first | Values of the second | Measures |
| --- | --- | --- | --- |
| DENSITY x TENSION | 0.3, 0.5, 0.7, 0.9 | 0.1, 0.3, 0.5, 0.7, 0.9 | D: notes per bar. T: notes per bar, mean pitch, mean velocity |
| DENSITY x REGISTER | as above | both ends moved by -7, 0, +5, +12 semitones | D: notes per bar. R: mean pitch |
| ENERGY x TENSION | 0.2, 0.5, 0.8, 1.0 | as above | E: mean velocity. T: as above |
| ENERGY curve x length | 0.8 TO 0.2, 0.5, 0.35 TO 0.65, 0.2 TO 0.8, 0 TO 1 | 3, 5, 8, 13 bars | curve: mean velocity, second half of a section minus first half |
| TENSION x REGISTER | 0.1, 0.5, 0.9 | -7, 0, +12 | mean pitch for both |
| DENSITY x length | 0.3, 0.6, 0.9 | 2, 3, 5, 8 bars | D: notes per bar |

- **Row** = one song and one value of the other setting. The seed spread is the pooled SD over 5 seeds in all cells of the song's grid.
- A row is *clear* if every step of the mean over seeds goes up by more than 2 spreads, *up* if every step goes up, *flat* if a step is 0 and
  none goes down, *down* if a step goes down. With spread 0 any rise is clear.
- **Rule:** a song is in steps if all its rows are clear. "Holds" if the lower end of the exact 95% interval for the share of songs is at
  least 0.5, "does not hold" if the upper end is below 0.5, else "unclear". Songs are not independent, so the intervals are somewhat too narrow.
- Also read, no rule: the whole range at each value of the other setting (does the effect shrink or grow?), notes at velocity 127, parts that fall
  silent in a section, and cells with the same notes. Pairs that are not in the table are unknown.

## 3. Different values, same notes (28 songs, seed 1)
- One place: TENSION and ENERGY of the second section, DENSITY of the first engine part, 0 to 1 in steps of 0.05, and 0.60 to 0.70 in steps of
  0.01; REGISTER of the first engine part that has one, moved by -6 to +6 semitones. Whole plan: TENSION, ENERGY, DENSITY in steps of 0.1.
- Same notes = every track has the same starts, lengths, pitches and velocities. Shown beside it: the same without velocity.
- For the first same-notes pair of each song and one-place setting, the four commands are run on the plan with one of the values. Does a line
  name this setting at this place, and does it say that the other value gives the same notes? Lines are found by a word search and then read by eye.

## Checks and planted failures (made-up plans only, before the first real result; all came out as stated)
- Two labels swapped in one row: that row turns "down", the others stay clear. The same swap is planted in every real song that is in steps; it
  must be found each time. Labels shuffled at random: how many real songs still count as in steps?
- A section asked at 8 bars but made at 7: 5 of 5 versions are not as asked. A file made one bar longer: found, 1,920 ticks.
- A setting that does nothing is flat; a rise smaller than the seed spread is "up", not clear.
- Three made-up plans gave 5 same-notes pairs of TENSION, ENERGY and DENSITY. `--value-ranges` named 4 of them (it tries tenths only, and 0.62 and 0.63
  are none). So the check finds a message when there is one.
- Second run of everything in a new folder. Any difference voids the result until it is explained.

## Changes from the older protocol (R4 in `rp-loop-e.md`)
28 plans instead of 4; the settings are changed in the whole plan, not in the first verse; each measure is read alone instead of a sum of three; steps
instead of a rank correlation, because the question is about steps; more lengths and more pairs. "Bars outside the section are
unchanged" was answered for TENSION in the page above and is not repeated.

**Scripts** (work folder): `common.py` `f2a162bd5c75e7682d9602e29ffafa453361a75e5d4c8dba867ec4c12c71cf3e`, `steps.py`
`2bdab12e06bfaecbbf340b1e9752c7fcf09ca5ab5b006c3b1ebb460aa7a2c86e`, `read.py`
`89408aaf2ef313afb761517b93ec136517caf564b1cc279fcd7eb9a7998022da`, `plant.py`
`661d9f7e3366dd53c0133a5f54a286d88afd6e47464f9a22c105476efc3c08ca`.

## Results
Run 2026-12-22, 17:14 to 18:59 EST. No plan was refused. **Second run:** all 3,102 repeated rows of 7,056 are the same as in the first run,
and so are the 39 message checks of part 3. The other 3,954 rows ran once.
**Change to the protocol (18:46 EST): the second run was shortened.** The machine was fully loaded and a compile took 1 to 5 s instead of 0.1 s. Until then
2,537 of 7,056 rows had been repeated: all of part 1 and the first four pairs in full, and 45 rows of TENSION x REGISTER. The first 2,165 had been compared and were
the same. Of the 4,519 rows left, every 8th is repeated (565 rows, list `r2-rest.txt` `b5c888bd4058b2f5...`, fixed before it ran). No rule was changed after a result.

### 1. Every section and every file has exactly the bars asked for
- **1,820 of 1,820 versions** (28 songs, 13 forms, 5 seeds): all sections start and end where asked, and every file ends on its last bar line. **Met.**
  This holds for 1, 2, 3, 5, 7, 11, 13 and 17 bars, for mixed lengths, for the reversed order and for twice the sections, in 4/4, 3/4 and 6/8.
- No bar without a new note, no note held over a section end. More bars give more engine-part notes at every step, song and seed.
- At 1 bar, compile replaced an engine in 2 songs (album-2, album-4) and said so (`mgl.compile.engine_fallback`).
- Limits on main-01: 0, 1025 and -3 bars are refused (`mgl.sem.range`, "allowed: 1..1024 bars"), 2.5 bars too (`mgl.parse.expected`). 1024 bars works, and the file has the
  1,060 bars of the plan.

### 2. Most settings still act in steps when combined. TENSION on mean pitch does not
Songs in which every step is clear at every value of the other setting:

| Pair | Setting and measure | Songs in steps | Verdict | Not clear |
| --- | --- | --- | --- | --- |
| DENSITY x TENSION | DENSITY, notes per bar | 28/28 [0.88, 1.00] | holds | - |
| | TENSION, notes per bar | 20/28 [0.51, 0.87] | holds | 5 songs flat, 3 songs up |
| | TENSION, mean velocity | 28/28 [0.88, 1.00] | holds | - |
| | TENSION, mean pitch | 6/28 [0.08, 0.41] | **does not hold** | 57 of 112 rows have a step down |
| DENSITY x REGISTER | DENSITY, notes per bar | 27/27 [0.87, 1.00] | holds | - |
| | REGISTER, mean pitch | 25/27 [0.76, 0.99] | holds | main-13, main-14 flat |
| ENERGY x TENSION | ENERGY, mean velocity | 28/28 [0.88, 1.00] | holds | - |
| | TENSION, notes per bar | 23/28 [0.63, 0.94] | holds | the same 5 songs flat |
| | TENSION, mean velocity | 28/28 [0.88, 1.00] | holds | - |
| | TENSION, mean pitch | 10/28 [0.19, 0.56] | unclear | 56 of 112 rows have a step down |
| ENERGY curve x length | curve, rise in a section | 28/28 [0.88, 1.00] | holds | - |
| TENSION x REGISTER | TENSION, mean pitch (3 values only) | 19/27 [0.50, 0.86] | unclear | 15 of 81 rows have a step down |
| | REGISTER, mean pitch | 25/27 [0.76, 0.99] | holds | main-13, main-14 |
| DENSITY x length | DENSITY, notes per bar | 28/28 [0.88, 1.00] | holds | - |

main-15 has no REGISTER in an engine part, so REGISTER pairs have 27 songs. Median seed spread: 0 to 0.03 notes per bar, 0 to 0.10 semitones, 0.14 to
0.21 in velocity, 0.32 in the rise of the curve.

- **Mean pitch and TENSION.** It climbs up to about 0.7 and then often stops or falls: ENERGY as in the plan, whole plan, seed 1, the mean pitch falls at
  the step to 0.9 in 14 of 28 songs and at the step to 1.0 in 15 (not planned). The other setting is not the cause: at ENERGY 0.2 to 1.0 the result is
  the same in each song. From reading `src/generators/tension.cpp`, not tested: notes go up an octave only where the register has room, so the
  supply runs out, while longer notes are still split in two.
- **TENSION and the number of notes.** Flat from 0.5 up in main-03, main-11, main-16 and from 0.5 down in main-19, main-21. From reading: above 0.5 only notes
  of half a beat or longer are split, below 0.5 only notes off the strong beats are removed.
- **How the effects change size** (median over songs, effect at the last value of the other setting divided by the effect at its first): TENSION on
  notes per bar is 3.9 times as large at DENSITY 0.9 as at 0.3 (1.0 against 3.6 notes per bar). DENSITY is 1.5 times as large at TENSION 0.9 as at
  0.1. TENSION on velocity is 1.4 times as large at ENERGY 1.0 as at 0.2, ENERGY 1.2 times as large at TENSION 0.9 as at 0.1. The other pairs: 0.9
  to 1.1.
- **ENERGY and TENSION share the loudness.** On average ENERGY 0.5 with TENSION 0.9 (89.2) is louder than ENERGY 0.8 with TENSION 0.3 (86.5). The switch
  `--sound-rules 3` separates the two; it was not run.
- **The upper limit is reached.** At ENERGY 1.0 with TENSION 0.9 all 28 songs have engine notes at velocity 127, up to 46% of them. The mean still rises.
- The rise of an ENERGY curve is the same at 3, 5, 8 and 13 bars (20.1, 19.9, 19.8, 19.8 for 0 TO 1).
- No part fell silent in any grid, and DENSITY at 2 bars still acts in steps (3.3, 7.2, 10.9 notes per bar).

Controls: with shuffled labels 0 songs were in steps in every line. The planted swap was found in all songs in steps, in every line.

### 3. Equal notes are common for REGISTER, rare for the others, and only one command says so

| Setting, one place | Steps | Songs with an equal pair | Equal pairs | Different results per song |
| --- | --- | --- | --- | --- |
| TENSION, ENERGY | 0.05 | 0/28 [0.00, 0.12] each | 0 of 560 each | 21 of 21 |
| DENSITY | 0.05 | 6/28 [0.08, 0.41] | 6 of 560, all 0 = 0.05 | 20 or 21 of 21 |
| TENSION | 0.01 | 4/28 [0.04, 0.33] | 4 of 280 | 10 or 11 of 11 |
| ENERGY | 0.01 | 3/28 [0.02, 0.28] | 6 of 280 | 9 to 11 of 11 |
| DENSITY | 0.01 | 6/28 [0.08, 0.41] | 18 of 280 | 8 to 11 of 11 |
| REGISTER | 1 semitone | 20/27 [0.54, 0.89] | 133 of 324 | median 8 (2 to 13) of 13 |

- Changed in the whole plan in steps of 0.1, TENSION, ENERGY and DENSITY never gave equal notes (0 of 280 pairs each).
- `bass_pedal` (4 songs) has only 2 results over 13 REGISTER moves; up to 9 moves in a row give the same notes. In main-13 and main-14 a move by -7 semitones changes
  nothing, and +5 and +12 give the same notes. A pedal has one pitch per octave, so this is natural, but it is not said.
- **What the program says**, one equal pair per song and setting (39 pairs), read by eye:

| | TENSION | ENERGY | DENSITY | REGISTER |
| --- | --- | --- | --- | --- |
| Pairs | 4 | 3 | 12 | 20 |
| `mgl compile` or `mgl validate --lint` says it | 0 | 0 | 0 | 0 |
| `mgl validate --value-ranges` names the pair | 3 | 0 | 12 | 0 |
| `mgl effects` says it | 0 | 0 | 0 | 0 |

- So a value can collapse onto another without a word from compile or plain validate. `--value-ranges` tries tenths and the plan's own value only, and it does not try
  REGISTER at all (`src/mgl/value_ranges.cpp:55-79` lists what it tries). It then says "0 of N numbers have neighbours with the same notes", which a reader can take for "none".
  `effects` answers another question: with or without the setting.
- **A silent part without a word (not planned).** In the 6 songs where DENSITY 0 and 0.05 give equal notes, the first engine part (bass or cello) has 0 notes in the whole song at both
  values. At 0 neither compile nor `validate --lint` says anything about it. At 0.05 compile only says that the part "leaves no note on a strong beat"
  (`mgl.compile.density_strong_beats`), although it has no note at all.

## For the engineering side (nothing was changed)
1. **Manual gap.** `docs/mgl/grammar.md:147-156` (and `docs/mgl/README.md:389-393`) says that TENSION changes loudness and moves notes by one or two semitones. It also removes or splits notes and
   moves notes by an octave (`src/generators/tension.cpp`, `applyTensionShape`). Seen in the runs: notes per bar changes in 28 of 28 songs. See with
   `mgl compile main-01.mgl --seed 1` at TENSION 0.1 and 0.5.
2. **`--value-ranges` leaves REGISTER out** without saying so. Command: `mgl validate PLAN --value-ranges` on main-13 with REGISTER `Eb2..Eb3`. Wish: try REGISTER moves, or say that it was not tried.
3. **DENSITY can silence a whole part, and the message is missing or too weak** (`src/mgl/compiler.cpp:783`: no message at 0, and no check for "no note left"). Command: `mgl compile main-22.mgl
   --out F.mid --seed 1` with `DENSITY 0` or `DENSITY 0.05` in track CELLO. I found no open ledger item for this in a word search.
4. TENSION above about 0.7 no longer raises the mean pitch in about half of the songs. This is a limit to write down, not clearly a fault.

## Papers
I searched `manuscript.md` and `technical-report.md` for these settings; I did not read them in full. No sentence is contradicted: the statements on TENSION, `density`
and `energy` (`technical-report.md:380-387`, `924-956`, `2747`; `manuscript.md:322-325`, `683-693`) speak of the pinned build or of engine parameters. One optional addition, `technical-report.md:952`. Old: "The distinct
levels are not stated to the plan author." Proposed: "The distinct levels are not stated to the plan author on the pinned build; a later build lists values with equal notes on request (`validate --value-ranges`), but
not for REGISTER."

## Not checked
- **Pairs not tried, so unknown:** ENERGY x DENSITY, ENERGY x REGISTER, TENSION x length, REGISTER x length, the curve with any setting but length, everything with VARIATION, VOICING, CADENCE, VELOCITY, tempo,
  metre or engine parameters, and all combinations of three.
- Values between those listed, the width of a REGISTER, settings that differ between sections, `--sound-rules 1` and `3`, parts with a written theme, drums.
- Whether anyone hears a step. The last request of RP-502, velocity as its own setting, was only read: MGL has `VELOCITY a TO b` for a section (`docs/mgl/grammar.md:133-137`).
- 3,954 rows were not run a second time: most of part 3, DENSITY x length and TENSION x REGISTER.
- Scripts written after the first results: `more.py`, `pitch.py`, `regrun.py`, `part.py`, `part2.py` (they only read), `probe.py` (limits), `zero.py` (silent parts), `second.py` (short second run).
