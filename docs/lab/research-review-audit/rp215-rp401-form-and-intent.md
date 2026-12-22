# Is the form as declared (RP-215), and do the checks leave intended style alone (RP-401)?

Offline, 0 USD, no model or network call. Exploratory: no registered entry, no claim that one song is better than
another, and nothing was listened to. The part on RP-215 up to "Results" was written before its first real result
(2026-12-22 16:27 EST).

**Program.** Research copies of `midigenesis.exe` (`6bb82e9b845e3438...`) and `midigenesis_ws.exe` (`1de19ec2948aa868...`) from the
drop `build-proto-a9fe87a1e0` (source a9fe87a1e0). The copies match the drop's SHA256SUMS. Work folder:
`C:/GIT/MidiGenesis-tmp/research-r/runs-11/`. One program at a time, 120 s limit, no batch while the QUIET file exists or
while four research programs run. `commands.jsonl` keeps every call and its exit code.

## RP-215: protocol

**Question.** Does the compiled MIDI file have the sections that the plan declares, and are they where it declares them?

**Songs (28).** The 24 committed plans `tests/fixtures/r6/main/songs/main-01.mgl` to `main-24.mgl` and the 4 album plans
`tests/fixtures/album/01_ignition.mgl`, `02_long_watch.mgl`, `03_squall_line.mgl`, `04_first_light.mgl`. The list of their hashes,
`inputs.sha256`, has sha256 `93a0ea65167df6c2...`. The plans are the same at a9fe87a1e0 and on this branch.
**Command.** `midigenesis mgl compile PLAN --seed N --out FILE.mid`, N = 1 and 7301: 56 files. The case is the song: it passes only if
both files pass.

**Comparison rule.** My script reads the declaration from the plan's text and the rest from the MIDI file only.

| Check | As declared when |
| --- | --- |
| markers | the marker events are exactly the declared names, in order, each at the tick where the section must start; the metre is the declared one |
| end | no note sounds after the declared last bar, and a note sounds in that bar |
| edges | in every section a note starts in the first bar and a note sounds in the last bar |
| silent | a part with `MUTE`, or not in its `SECTIONS` list, starts no note in that section and lets none ring into it |
| plays | every other part starts at least one note in that section |
| repeat | a written tune (`THEME`) has the same starts, pitches and lengths in a declared repeat, over the bars that both have |

- *Declared repeat.* The language has no statement for a repeat, and two sections may not share a name. I count a section as a repeat of the
  first one when only a number at the end of the name differs (VERSE_1, VERSE_2) and TYPE, HARMONY and TENSION are equal. `RETURN` counts as
  the repeat of `EXPOSITION` in main-22 to main-24. A part whose own settings differ between the two is "declared different" and left out.
- *Engine parts* are compared in the same way, but a difference is no failure: the page of the language promises nothing there, and the
  source draws them from a seed that contains the section's name (`src/mgl/compiler.cpp:633`). They are counted apart.
- Loudness is reported apart, for pairs with the same ENERGY. A part that enters after the first bar is listed; it is no failure.

**Planted failures,** on every song: (1) the second section compiled one bar shorter, (2) the second and third section exchanged, both
compared with the old declaration, (3) one pitch in a repeated tune moved by a semitone, (4) one note put in a silent part. Each must trip its
check (markers, markers, repeat, silent) where the song has such a place. For (1) and (2) I also list which other checks trip, since a file
without markers would have only those. If a plant is missed, the check is void.

**The older rule.** `after-t6/rp215-declared-realised-structure.md` with deviation 001 looks for sections in the notes alone (M1 count and
length, M2 length, M3 boundary hits, M4 energy order). It runs unchanged on its 4 album rows at seed 7301. The 24 plans are added rows
and are reported apart. Its MIDI-lane rows are not run and stay open.

**Answer.** "As declared" for the songs that pass, with an exact interval over songs. The 28 plans were not drawn at random, so the interval
says little about other plans. **Second run:** all files again in a new folder; any difference voids the result until explained.

**Changes from the older protocol.** (a) The brief's checks above are new; they are the main result. (b) 24 plans were added. (c) ENERGY a TO b
counts as its mean in M4. (d) The binary is a newer one than that page foresaw.

**Scripts,** tried on a made-up plan only (`scripts/made-form.mgl`): `form.py` `6669368a59c7f631...`, `common.py` `3844d0de2ce73c09...`. All four plants tripped
their check. The older rule's cases T-pass, T-fail, T-fill and the plan E2E gave the values fixed on its page.
