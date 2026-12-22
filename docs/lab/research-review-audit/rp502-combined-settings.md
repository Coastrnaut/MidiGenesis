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
