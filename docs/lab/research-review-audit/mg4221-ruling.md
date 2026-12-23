# Ruling: when two hits of one drum meet, which one stays (MG-4221)

Research lead, 2026-12-23, 02:20 EST. Read: the spec at 77916136e4 and the code of main 5a4c65af3e. **Go ahead with the plan under the rules below.**

**The fault:** two hits of one drum on the same place are moved by up to 2 ticks at random, and the one that starts later stays. In 26 cases in 10 of 520 songs an accent was lost under a much softer hit.

## a) The remark for existing charts: yes, as a note only
- It has the severity **note**, never warning or error. The v4 target reads only the errors of the check (`src/analysis/v4_target.cpp:291-292`), so it can't see a note.
- `accepted`, the numbers of errors and warnings, the exit codes, `midi-export: warnings=` and `--strict-warnings` stay as they are for every existing chart.
- A new code means a new version of the check's rules, as `src/mgl/chart_codes.cpp:3` asks. Stored check results are not rewritten.
- The CHART never reads the remark. The same rules hold for the planned remark on a skipped LAYER.

## b) The new behaviour: named in the chart, but as a header line of its own, not as a new chart version
The lead's reason is right: the song must say how it was made, so no build option and no command option. A new version would do too much, though:
- **675 of the 700 newer songs have no CHART line, 25 have CHART 3.** A CHART 4 would bring all the changes of CHART 3 with it: `@` carried across lines, other pitches for `O` and `h`, swing in
  industrial songs. Whoever wants only the louder hit would change other notes too.
- A header line, for example `HITS louder`, changes one thing and works in every version. The name is the lead's choice.
- **Older programs don't misread it.** Tried on 1996e5c352 and on the locked CHART copy: both stop at an unknown header line with exit code 4, as they do at CHART 4. No MIDI is written.
- **The price:** the locked CHART r2 can't read such a song from its chart. It is then reported as "not measured". Nobody removes the line or takes another program to get a value. Changing the lock is a separate decision.
- The line goes into no song sheet until the owner has approved a new text.

## c) What counts as meeting, and who stays
- **Two pattern hits meet** when they have the same place **after swing and `late=`, but before the random shift.** "The same written step" is too wide: two rows with different `late=` are a wanted flam, and both must sound.
- **Only drum lanes.** Melody lanes stay as they are.
- The loudest stays, with its own length. At equal loudness one stays, chosen by a fixed rule that doesn't depend on SEED.
- **A TAKE note always stays,** even when the other hit is louder. This differs from the lead's proposal: a TAKE is an exact performance, and today the program never leaves one of its notes out. The pattern hit gives way,
  and the remark names both. None of the 700 songs has a TAKE.
- `N` lines are ordinary pattern hits here: they get the random shift too.

## Tests that must be there
1. A loud and a soft hit, both orders, 20 SEEDs: the loud one stays. Today's rule planted: the test fails.
2. The same with `late=20` on one row: both sound.
3. A soft TAKE note against a loud pattern hit: the TAKE note stays.
4. Without the line: every fixture byte-identical, and the check's `accepted`, errors and warnings equal on the archive.
5. The remark counts what happened in the MIDI, for the chart's own SEED.

The number to compare with: 26 snare hits in 10 of 520 finished songs, counted where the lost hit was louder by at least 20. A remark at any difference will find more; 125 written notes are missing in all.
