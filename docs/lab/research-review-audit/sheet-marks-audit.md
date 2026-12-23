# Does every instruction in the song sheet do what it says? (group R30)

Status: done, 2026-12-22 20:06 EST. The plan (down to "Results") was committed before the first run (0bbaf2593a). Exploratory. Nothing was listened to.

## Question

The song sheet (the text the model gets, `system.txt` and `request.txt`) teaches a text format. For each rule, mark, option,
lane name, value and limit in it: does the program do what the sentence says? Two known cases started this: the mark `'` on G
lines and an `@` loudness that should last both work only when the chart begins with `CHART 3`, which the sheet never asks for.

## Inputs

- Sheet: `f200/w315-funk/run/cells/001/` (`request.txt`, 177 lines, and `system.txt`, 12 lines; hashes below). 15,751 cells hold a
  request. They use one `system.txt` and three versions of `request.txt`; the versions differ only in the brief (THE IDEA)
  and in HOW TO WORK, lines 172 to 177. The format part, lines 27 to 170, is the same in all.
- Program: `midigenesis.exe` of `build-proto-37b6567bed`, copied and checked against its SHA256SUMS.
- Reference: `docs/mgl/chart.md` on origin/main at 6ca0f40392.
- Songs for the counts: every cell of `f200/[cwg]*-funk` with state `replied`, text from `joined.txt` or `reply.txt`.

## Method

1. Each promise gets the smallest made-up chart with the mark and one without it. Both are exported and the MIDI is read back.
   A check in `cases.py` says yes or no to the promise. One step is 120 ticks.
2. Each case runs twice over: as used now (no version line) and with `CHART 3` in front.
3. Mostly the lane is SYNB, KICK or both: they have no random timing. The allowed error is 1 tick and the random loudness of the
   lane (1 on SYNB, 3 elsewhere), unless the sheet says "exact".
4. Planted failure: the same check is asked about the chart without the mark (or another wrong chart). It must say no. A case whose
   check says yes there is void.
5. The whole set runs a second time in a new folder. Any difference in a MIDI file or a message voids the case.

**Verdicts.** Works as written: the check says yes. Works otherwise: the mark changes the MIDI, but not as promised. No effect: the
MIDI is the same with and without it. Refused: the export stops. Cannot be tested: advice on taste, or a promise about
something outside the export. Cases of the kind "how" only describe behaviour where the sheet says little; they get no verdict.

**Advice, not tested** (request.txt): instrument ranges (lines 51 to 64), starting loudness ranges (70, 71), the playing advice in
74 to 77 apart from the marks and lengths, everything in lines 1 to 26, song length and text size (172 to 177), all of `system.txt`.
Line 72 (a flat line is refused by the factory) is a promise about another program; it is read in the source, not run.

**Counts.** For a case that does not work as written: the number of finished songs whose text uses it, and where possible the
number in which it changes something. Songs 922 to 941 count in totals and are not named. No song text is shown.

**The other way round.** Read chart.md for features the sheet never mentions; test each one listed in the same way.

Not planned beforehand: three made-up charts were exported while reading the command's help (19:44 EST). They showed the two known
cases and nothing else.

## Scripts (in the work folder `MidiGenesis-tmp/research-r/runs-30/`)

- `engine.py` c79a51dae875ff3dc48be316dac750a02c660575e3f5e938cd6b20d1cb738d33
- `cases.py` ca4eb77a6dca148b43113d06e893fbffa62217302b61a431dc9f6d01ed9c6717
- `run.py` c17988e7d2404bffa83570a89ea0b8c1fee6d0978f70d2104c91bfb6be263060
- `lib.py` cdc7f699e6d38fc5f85993e32e6953662e610b59800b9a2941a1c0bc12d58957
- `request.txt` da5de4335489b842e8748b13042a3029b625137aeb9bfcebc478d912612f6154
- `system.txt` 157e40269d663e8ab6140e735e6e1e521cc1a198141fc34dc125b9e86d176bd1

## Results

**Changes to the plan, all made after the first run at 19:55 EST.** Two checks of mine were wrong and were corrected: the triplet case
allowed no error although the plan allows 1 tick, and the refusal cases looked for a code that the export does not print (they
now look for its message). 24 cases were added. No other rule changed. `cases.py` is now f5e7f54e..., the first version is kept as `cases-v1.py`.

185 cases: 163 test a promise, 10 only describe behaviour ("how"), 12 test features the sheet never mentions. The second run gave the
same 1,814 files and the same answers. The planted wrong chart was caught in every case except `mono`, a "how" case without a verdict.

| | as used now | with `CHART 3` in front |
|---|---|---|
| works as written | 135 of 163 | 140 of 163 |
| does not work as written, sentence plainly wrong or incomplete | 22 | 17 |
| the sheet leaves out a condition | 5 | 5 |
| my check asked more than the sentence says (`metre_group`) | 1 | 1 |

These count cases, not sentences; one sentence can have several. Every case that works now also works with `CHART 3`.
All behaviour agrees with `docs/mgl/chart.md`, with one unclear place: for N lines it says "only the first note's marks count", but `!`
and `'` do nothing there. The sheet's own format example builds without a warning and does what its lines say.

### What does not work as written

Songs = finished songs that use it, of the 319 whose text exported at 19:59 EST (322 replies; songs were still arriving).
"Silent" = the product's own check says nothing about it.

| Line | The sheet says | What happens | Songs | Smallest change to the sheet |
|---|---|---|---|---|
| 75, 88 | `'` after a note = short | No effect on G and S lines, except with `CHART 3`. Works on M lines. The check warns | 100 (1,396 G lines) | A first header line: `CHART 3   always the first line` |
| 69, 83 | `@95` sets the loudness from there on | Only to the end of that M line; the next plays at 100. With `CHART 3` it carries on. The check warns | 28 (192 lines), and 1 more without a warning | the same line `CHART 3` |
| 88 | `!` louder and `'` short, after a note | Never on N lines, also with `CHART 3`. Silent | 0 | "(! and ' not on N lines: write the loudness and length there)" |
| 75 | thumb slap = `X'` | Written like that in the grid, the song is refused. The mark belongs after the note name | 0, and 0 of the 3 that do not export | "X in the grid, ' after the note name: G X... : E1'" |
| 95 | over = replaces what this lane plays | `over` on a KIT pattern also removes CONGA and PERC patterns on lanes of their own. Silent | 67 (274 places; 3,850 of 42,273 hand-drum notes) | "over on a KIT pattern clears all seven drum tracks, CONGA and PERC too; list those patterns after it" |
| 66 | SOUND names a preview sound | Nothing in the MIDI, except when exported with `--sound-programs` | 136 (432 lines); none has a program change | "(a note for the preview only; it changes nothing in the MIDI)" or leave it out |
| 69, 105 | N lines: exact | Start moves up to 3 ticks and loudness up to 3, as on every line; SYNB and KICK keep their start | 262 (12,394 lines) | "exact, apart from a natural spread of up to 3 in loudness and 3 ticks" |
| 83 | M: length in steps | A note sounds 0.15 step shorter than written; below 0.375 steps, 60% of it. 0.5 sounds 0.35 | 12 use lengths under 1 (527 lines) | "(sounds 0.15 step shorter than written)" |
| 107 | `len=0.5` shorter notes | Only G hits without `-` and S lines. Not M or N lines, not drum rows. Silent | 1 where nothing listens to it | "len=0.5 shorter notes on G and S lines" |
| 106, 107 | `vel=-8` the whole pattern softer; `len=` | On a copy (`PAT b = a vel=-8`) the copied notes keep loudness and length. `swing=` and `late=` do work on a copy. Silent | 0 (228 use copies) | "(on a copy, vel= and len= reach only new lines; use vel= in the section)" |
| 104 | LAYER = a derived lane for whole sections | Skipped in a section where any pattern plays on the target lane, even one note. `SAX from TPT` inside a section does add. Silent | 1 (1 section; checked by removing the line: same MIDI) | "(left out in a section where the lane has a pattern of its own)" |
| 98 | mute: ringing notes stop too | Not a note that rings in from the section before. Silent apart from a note on empty bars | 0 of 948 mutes | "ringing notes of this section stop too" |
| 42 | swing is applied to every sixteenth pattern | Not in 6/8, 9/8 or 12/8. It does in 3/4, 5/4, 7/8 and 3/8+4/8. Silent | 0; all 38 songs in such a metre have a straight brief | "(no swing in 6/8, 9/8, 12/8)" |

Conditions the sheet leaves out:

| Line | Missing | Songs | Smallest change |
|---|---|---|---|
| 109, 110 | BEND, SWELL and CC belong to the bar that comes next. Under a G, M or S line they land one bar later, or never play when no bar follows (the check warns only then) | 9 (22 lines); in 8 of them 17 are never played | "write BEND, SWELL and CC above the note line of their bar, or after BAR" |
| 95 | `over` only removes what stands above it in the section | 0 where it replaced nothing for that reason | "over = replaces what the lines above gave this lane there" |
| 81 | `-` at the start of a G line is a rest; a note rings over a bar line only inside one G line | 0 | none needed |

`metre_group`: in 3/8+4/8 the second group does begin at step 7, but S lines stress steps 1, 5, 9 and 13. One finished song has S lines.
Line 84 never says how loud an S line is: 84, and 100 on every fourth step.

**CHART 3 on real songs.** With it in front, all 321 songs finished by 20:03 EST still export. In 112 the length or loudness of notes changes;
no start, pitch, bend or controller changes in any. This matches the earlier count (91 of 256).

**Line 72 (read in the source, not run).** The factory's judge holds a song when loudness on SNARE, HATS, BASS, GTL or GTR spans less than 10
(from the 10th to the 90th percentile, with 16 notes or more). On KICK it only remarks. Cymbals, toms, hand drums and
percussion are not looked at (`src/analysis/factory_judge.cpp:459`, `:690`). "On drums" is wider than the check.

### Program faults

Known format rules, but the program stays silent while a written instruction has no effect. Command for each (charts in the work folder `chk/`):
`midigenesis_ws studio chart check chk/NAME-now.mgchart --dialect funk --json` gives `accepted: true` and no finding.

1. `mark_louder_N`, `mark_short_N`: `!` and `'` on N lines. The warning `chart.mark.short_ignored` exists for G and S lines only.
2. `len_M`, `len_drums`: `len=` on a pattern with only M lines or drum rows.
3. `len_copy`, `pat_vel_copy`: `vel=` or `len=` on a copy without new lines (only the unused base pattern is reported).
4. `layer_busy`: a LAYER skipped because its lane plays.
5. `over_kit`: a KIT `over` that silences CONGA and PERC patterns.
6. `swing_68`: SWING written in a compound metre.
7. `chk/at_late.mgchart` (found by an extra look, not planned): an M line whose own `@` stands later in the line plays its first notes at 100 although an
   `@60` came before. `chart.velocity.not_carried` misses it. One finished song has it (20 notes).

### In chart.md, never in the sheet

All tested twice and working without `CHART 3`, unless noted. No finished song uses the first one.

- Steps in a use: `4:13-16 fill over` changes only the last beat of a bar. The sheet shows steps only for `mute`.
- A copy on another lane: `PAT saxA SAX = tptA`.
- `PUMP 60`: the level drops on each beat and comes back. `DIP 5 -1 2`: the pitch dips and returns.
- Note shapes `++` (root, fifth, octave), `f` (fourth), `t` (tritone); `!!` adds 20.
- `N 13:32:C3:90`: a note may ring into the next section.
- LAYER without `in` works in every section.
- `BEND 2:9 0 > -2 4` (bar and step) and `CHORDS 1 Em7` (declares a chord, no notes): refused now, need `CHART 3`.
- The letter O also works in drum rows (106); line 69 gives no number for it there.

### Not checked

- Advice on taste, instrument ranges and starting loudness (listed in the plan), and everything outside the format text.
- Line 72 was not run. No sound was heard; "vibrato", "slides" and "falls" mean that the right controller or bend is in the file.
- Marks were tested on one or two notes, options one at a time. Combinations beyond those in the format example are open.
- The counts read the text with my own reader. It was tried on two made-up songs that hold the problem cases and found each.
- Whether a writer meant the hand drums to stop under a KIT `over` is unknown.
- `manuscript.md` and `technical-report.md`: a word search (song sheet, CHART 3, MGChart, chart format, song text) found no sentence to correct.

### Scripts used after the plan

- `cases.py` f5e7f54e174a961e87f15fbd9dfca6d4b510d9371ed3be2f534bde8677740123
- `count.py` 6af4e75cc733943e87ca25efa9db6b16dd3d9d9c07bdf4b223855e81d7aa18c2
- `extra.py` 7dba42d10b34cc489be17cda28b6643fb999e8a70e89ae8ba7aa689102d56868
- `c3.py` 44eeca3f9f100b29d2f3d6a5ae2cdbfef8212a3e24ab3888bcb450174e9c17f5
- `silent.py` 3981553dd8f30c96b26c3069a65327603b47a8e7e4123a4f289baaeccdd98bcb
- `compare.py` cb129f9fe6c446560bb574fa6d49415de2ab5d5f5c59dd8c44e1ef17373f77a0
