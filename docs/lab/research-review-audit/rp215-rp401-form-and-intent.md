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

## RP-215: results

Run on 2026-12-22, 16:28 to 16:30 EST. The scripts were not changed after the first result.

**All 28 songs are as declared** (28 of 28 at both seeds; exact 95% interval 0.88 to 1.00). All 112 files of the second run
are byte-identical to the first (list hash `800753cc4e7d1593...`, result table `d8edb342d7ca5644...`). 224 program calls, all exit code 0.

| What was compared, per seed | Count | As declared |
| --- | --- | --- |
| Sections: name, order and starting tick of the marker | 145 | 145 |
| Last note inside the last declared bar | 28 songs | 28 |
| Part and section pairs declared silent | 222 | 222, no note starts or rings in |
| Part and section pairs declared to play | 492 | 492, all enter in the first bar |
| Written tunes in a declared repeat | 39 pairs, 23 songs | 39 |

Five songs (main-13, -14, -15, -17, -18) have no written tune in a declared repeat, so their repeat check is empty. Nine more pairs are declared different.

**Planted failures.** One bar short: found in 28 of 28 songs. Two sections exchanged: 28 of 28. One changed note: 23 of 23. One note in a silent
part: 25 of 25 (main-11, -12 and -23 have no silent part). Without the markers the short section is still found in 28 songs, but the exchange is missed in five
(main-11, -14, -17, -22, -23): there both sections use the same parts and tune. The markers carry that information, not the notes.

**A repeat is only a repeat for some parts.** Engine parts, 140 pairs: 97 have the same starts, pitches and lengths, 43 do not. Counting all
parts, 11 of 49 declared repeats repeat note for note.
- Always the same: `arp_updown`, all six bass engines, `comp_alberti`, `comp_block`, `comp_broken`, `comp_ostinato`, `drums_ambient_pulse`,
  `pc_brush_accents`. `pad_voice_led`: 8 of 9.
- Never the same: `drums_rock`, `drums_four_on_floor`, `drums_half_time`, `drums_breakbeat`, `drums_broken_beat`, `comp_comping`, `arp_evolving`,
  `contour_wave`, `contour_descending`, `pad_evolving_sparse`.

This follows from the seed text, which holds the section's name. It is no fault: no page promises it. But a plan cannot ask for an exact
repeat of an engine part, and I found no sentence that tells the writer so.

**The older rule, on the notes alone.** Counts of songs that pass, seed 7301:

| Rule | 4 album rows | 24 added rows |
| --- | --- | --- |
| M1 count and length of sections | 3 (not Long Watch) | 12 |
| M2 every section length | 4 | 15 |
| M3 three quarters of the boundaries | 4 | 15 |
| M4 order of energy | 3 (not First Light, 0.37) | 21 of 21 where it is defined |

Where M2 and M3 fail (main-01, -03, -10, -11, -12, -17, -22, -23, -24) the same parts go on across the boundary with about as many notes. The
sections are there, but the notes alone do not show them at this rule's limits. That is a limit of the rule.

**Not checked:** plans with a pickup, a change of metre, a locked base song or `PATCH` notes (none of the 28 has one); other seeds; the
exports of the studio; the rows of the MIDI lane.

## RP-401: protocol

Written 16:36 EST on the same day, before the first run of a fixture. **Question.** Do the checks object to a real defect and leave the same thing alone
when it is done on purpose? **Input:** the seven pairs of protocol 3 in `rp-loop-g.md`, two of them split, and one more pair from the acceptance text
of the ledger. I wrote all notes for this page: 16 or 24 bars, C major, 4/4, drums, bass, chords and a lead. No music was copied.

| Pair | On purpose | Defect | Check meant for it, and its objection |
| --- | --- | --- | --- |
| 1 open section end | bar 8 ends on IV, no cadence asked for | same notes, plan asks for an authentic cadence | `mgl validate`: not ok |
| 2a plagal ending | IV-I, plagal asked for | IV-ii, plagal asked for | `mgl validate`: not ok |
| 2b dissonance | passing tone, prepared and resolved suspension | unprepared clash, left by a leap | `theory harmony-notes`: lead note of bar 3 outside the chord |
| 3 dense bar | eight eighths on the beat | the same eight a sixteenth late | `rhythm.lhl_syncopation` above the base song |
| 4 tense but quiet | soft section holds the tense chords, as declared | the loud sections hold them | `tension.curve_correlation` below 0.5 (negative) |
| 5 late pickup | upbeat 60 ticks late, bar 9 on the grid | first beat of bar 9 60 ticks late | none found |
| 6 delayed cadence | lead one beat late, band waits | band arrives on beat 1 | `theory harmony-notes`: lead note on beat 1 of bar 16 outside the chord |
| 7a late bass | 30 ticks late everywhere | 0 to 60 ticks late at random | `bass-lag`: not "constant lag: 30 ticks" |
| 7b late lead | 30 ticks late on beat 1 only | 0 to 60 at random | the same command on the lead |
| 8a cadence bar | cadence asked for at bar 16, notes arrive there | notes arrive at bar 15 | `theory check`: no cadence read from the notes at bar 16 |
| 8b chorus at 17 | fill in 15-16, band changes at 17 | band changes at 18 | `song sections`: change not at the declared bar |

- **General finders,** for every version: `studio critique run`, `studio theory check --rules all` (voice findings) and the lists in
  `studio analyze --all`. A *new finding* covers at most 4 bars (8 in pair 4), touches the planted bars and is not there in the base song, which
  is the same song without the planted place.
- **Pass, per pair:** the defect gets an objection (from the check meant for it, or a new finding) and the version on purpose gets none. Both
  halves are recorded, for the meant check and the general finders apart. A missing check counts as "no check".
- **Pair 5 also asks about quantise:** another note is 45 ticks late by mistake. `studio edit apply` quantises the lead with and without the
  pickup in its list. The pickup must keep its place in the first case; it loses it in the second.
- Values of the cadence and timing metrics are listed as a description. Eleven pairs are a list, not a sample: no rate and no interval.
- **Planted failure for my own comparison:** made-up lists of findings with one added; exactly that one must come out. The script also stops if a
  compiled file does not hold exactly the notes I wrote. **Second run** in a new folder, compared value by value.

**Changes from protocol 3.** It asks to wait for MG-2282, MG-2043, MG-3380 and MG-2079. All four are still pending, so failures are expected and
are named with their id. It uses `studio analyze` only; I added the checks above. The input is a plan with written notes, so key and chords are known.
What an edit does outside its section (also in the ledger text) belongs to group R8.

**Script:** `intent.py` `ad5c4fdc95d59cde...`, tried on another made-up song. The made-up lists and the quantise step came out as intended.
