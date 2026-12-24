# What our instructions to the models leave out

2026-12-23. Research task R136. **Proposals only: no guide, prompt or program text was changed.** They change after the owner's yes.

## Answer

- **MGL plans.** Of 598 refused single plans, 459 broke the three rules engineering already has. The other 139 broke rules of the same kind: 127 of them needed a **list of names or a value rule that the default prompt never gives** (instruments 52, cadence 28, roles 20, parameters 20, engines 7). The program knows each list. The model must guess it.
- **The default plan prompt also contradicts its own reference:** it says VARIATION, DEVELOPMENT, VOICING and `ENERGY a TO b` do nothing; the reference sent with it says they change notes.
- **Charts are in better order.** 1,189 of 1,219 songs had no check error. The largest unwritten rule is not in the reader but in the judge: **a silence of more than 2 seconds holds the song** (19 of 35 held songs), while the industrial prompt asks for "at least one moment where everything stops".
- **Four chart behaviours change the music without any message:** a bend jumps back after its last step; a bend beyond 2 half steps is cut; a later KEY, TEMPO or (funk) SWING line changes the whole song; a use such as `2:9 riff` plays the riff's second half instead of moving it.

**Added by the lead, same day.** Two silent chart effects are now counted in 1,599 finished MIDI files and 1,605 charts:
- **C7 does not happen:** no chart asks for a bend of more than 2 half steps; the guides give the limit.
- **C6 does happen:** in 252 places in 114 songs the pitch drops back by a quarter tone or more at once while the note still rings. In 159 places in 74 charts the writer clearly meant the bend to hold: `BEND 10 0 > 1 2` and then `BEND 14 1 > 0 1`. The program is back at 0 in between. (Some lines of the first 400 songs were never played at all, `emitted-loss-check.md`.) Whether it can be heard as a fault, nobody has checked.

## How it was tested

- Sources: `src/mgl/`, `src/orchestration/prompt_kit.cpp`, `llm_song_plan.cpp`, `src/ai/ai.cpp`, `src/analysis/factory_judge.cpp` and all 16 files of `resources/factory/guides` at main `420db9ac30`. Program: the read-only build `studio-336579c95f` (`src` and `resources` are the same as at `420db9ac30`). Plans: `mgl validate` and `mgl compile --seed 1`. Charts: `studio chart check --dialect`; for silent cases also `midi-export`, whose notes were read back.
- About 480 made-up plans, 830 chart checks (funk and industrial counted apart) and 50 charts built to MIDI. The unchanged base file passed in each set; planted errors were refused. Scripts, test files and outputs: `C:/GIT/MidiGenesis-tmp/research-r/R136/` (`136-*.py`, `136-*-out.tsv`, `t/`).
- Counts are the **first** error of a cell, so later errors are not seen. Cadence (M2) counts the 28 failed single plans whose first error is `cadence_mismatch`; counting every first message that contains the word CADENCE gives 30, because two parse errors ("expected a harmony item (VOICING, CADENCE, MODULATE or LOCK)") only list the keyword (recount from the `cells.jsonl` files alone, 2026-12-24). **598** = failed single plans of the paid lines (the rows below cover all 139). **Later** = 1,832 later paid cells. Paid cells ran on `3190b5597`; every rule below was tested again on the newer build, except where a row says so. Songs = 1,219 check reports (884 funk, 335 industrial). State: *missing*; *example* = only seen in an example; *half* = named, not explained; *contradicted*.

## MGL plans

"Prompt" is the default one: plan prompt version 2 with `mgl::modelReference()`.

| # | Rule | State | Test line | The program says | 598 / later |
|---|---|---|---|---|---|
| M1 | INSTRUMENT takes only the 32 built-in names | missing (2 names in an example) | `INSTRUMENT marimba` | `unknown_instrument`; for `piano` the hint names no piano | 52 (40 still refused, 12 now known) / 35 |
| M2 | CADENCE compares the last two chords up to the goal bar; the last chord may not repeat | half ("checked against the chords") | `i \| VI \| i \| i; CADENCE AUTHENTIC` | `cadence_mismatch`; an error for numerals, a warning when a chord is a name | 28 (all numerals; I to I 15, V to V 5) / about 17 |
| M3 | ROLE takes 13 words | missing (rule 4 names 8) | `ROLE RHYTHM` | `unknown_role`, with the list | 20 (RHYTHM 19) / 8 |
| M4 | PARAM is a plain number | example | `PARAM step = 1/8` | `expected a numeric parameter value` | 11, and 1 word / 3 |
| M5 | Each engine has its own PARAM names; many have none | missing | `ENGINE drums_rock; PARAM swing = 0.6` | `unknown_param`, with the list; for `comp_block` "takes no parameters" | 8 / 5 |
| M6 | ENGINE ids come from a fixed list | missing: 7 ids in examples, 5 forbidden ones in rule 8 | `ENGINE drums_house` | `unknown_engine`, "list ... with `midigenesis catalog`", which a model cannot run | 7 / 4 |
| M7 | REGISTER must span an octave or more | half (rule 5 asks for 24 or 15 half steps) | `REGISTER C4..A4` | `engine_failed`, "must span an octave" | 3 / 0 |
| M8 | VARIATION, DEVELOPMENT, VOICING, `ENERGY a TO b` | **contradicted**: rule 8 of `plan.system` 2 and 3, `songwriter.guide` 1 and `plan.from_spec` 1 against the reference. The corrected texts (`plan.system` 6 and 7, used by plan prompt versions 8 to 10; MG-3950) are not the default | each of the four | `mgl validate` accepts them. The kit check of the app follows the prompt, not the reference: `plan.kit.unrealised`, "recorded but not realised", for FOLLOW, VARIATION and `ENERGY a TO b` (source, not run; advice by default, a refusal with `enforceKit`) | 0 / 0 |
| M9 | `6/9` is no chord | **contradicted** by the optional `plan.lessons` 1, which recommends it | `C6/9`, `C69` | `unexpected_char`, `unknown_chord` | 0 / 0 |
| M10 | Other chord names not read: add4, add11, m7b9, 7b13, 7#5, 7sus, 9sus4, alt, 2, C-7, CMaj7, N.C. | missing | `Badd4`, `E7sus`, `Dm7b9` | `unknown_chord` | 1 / 1 |
| M11 | Numerals take no figures: I64, V65, viidim, ii7b5, Iadd9, `°`, `ø` | missing | `I64`, `vii°` | `unknown_roman`; `non_ascii` | 1 / 0 |
| M12 | HARMONY: bars first, then `;` items; no `\|` at the end, no empty bar, no `%`; the repeat is a small `x` after `]` | half | `Am \| F \| C \| G \|`; `Am \| \| G`; `[ Am \| F ] X2` | `expected a chord or '['` | 2 / 0 |
| M13 | MOTIF and RHYTHM have equally many entries, rests included, without commas, bars or repeats | example | `MOTIF A4 C5; RHYTHM 1/4 1/4 1/4 1/4` | `motif has 2 items but rhythm has 4` | 0 / 0 |
| M14 | Durations need a denominator 2, 4, 8, 16 ...; no whole or decimal number, no ties | half | `RHYTHM 1 1`; `1/12`; `1/4+1/8` | `expected durations such as 1/4`; `bad_duration` | 0 / 0 |
| M15 | An IN block takes only ENGINE, THEME, DENSITY, PARAM, VARIATION, CC, ANCHOR, MUTE (no FOLLOW, no REGISTER); one block per section; the section's name, not its TYPE | half | `IN B { REGISTER C4..C6 }`; two `IN B`; `IN A, B` | `unexpected_token`, with the list; `duplicate_override` | 2 (FOLLOW) / 0 |
| M16 | MUTE only inside IN; no VELOCITY, VOICING, CC or ENERGY on a TRACK | half | `TRACK X { ...; MUTE }` | `unexpected_token` | 1 (CC) / 0 |
| M17 | SECTION, TRACK, THEME (with PHRASE) and HARMONY names are used once | missing | two `SECTION A` | `duplicate_name` | 0 / 0 |
| M18 | ENERGY, TENSION, DENSITY, VARIATION run from 0 to 1 | half | `ENERGY 7`; `VARIATION 30` | `allowed: 0..1` | 0 / 0 |
| M19 | MODULATE and CADENCE count the bars of the HARMONY, not of the song | missing | `MODULATE C_MAJOR AT BAR 9` in 4 bars | `bar_range`, "outside 1..4" | 1 / 0 |
| M20 | PATCH: fixed word order, beats as fractions, `;` between items also at line ends, notes inside the bars named, no second note on a sounding one | example | `BEAT 2.5`; two NOTE lines without `;` | `expected a beat such as 1 or 5/2`; `patch.overlap` | 1 / 0 |
| M21 | `#` starts no comment (it does in charts) | half | `# plan` | `comments start with //` | 0 / 0 |
| M22 | JSON plan prompt (`planSystemPromptFor`): at most 32 tracks, 64 sections, 2,048 bars; metre 1-16 over 2, 4, 8, 16; names of the modes | missing (source read, **not tested**) | - | - | not counted |

## Charts

F = funk guides, I = industrial guides. The 1216 texts already repair much that the sent texts lack (`'` on G lines, no S lines on guitars, `@` per line, controls before notes); **no request in the song folders carried them**.

| # | Rule | Format | State | Test line | The program says | Songs |
|---|---|---|---|---|---|---|
| C1 | A silence over 2 s holds the song, unless it is 4 s or shorter and a `#` line has the word gap, hole, stop, rest, break or silence | F, I | missing; the prompt asks for stops | from source and reports, not run | `silence of N seconds ... not written as a stop` | **19 of 35 held**; 77 more got a remark |
| C2 | VIBES: F3 to F6. Over 8 notes and 10% outside hold the song. EP E1 to E7, ORGAN C1 to C7, STRINGS E1 to E7 | F | missing (other lanes have ranges) | `PAT x VIBES`, `M C3 16` | check: nothing; judge: range | 6 held (VIBES), 35 remarks |
| C3 | More than two of snare, hats, cymbals, toms at once, in over 4 places | F, I | missing | from source and reports | remark `three_hands` | 259 remarks |
| C4 | A drum row fills whole bars too | F, I | half: said of G, M, S and A lines | `kick` with 20 steps | today a warning, filled with rests; it was an error | 14 of the 30 with errors |
| C5 | The guides' own lines are not whole bars: `M E2 6 D2 2 r 4` (12 steps), `S E1 . E2 E1` (4), FX `M C4 8` | F, I | **contradicted** by the example | each as printed | `bar_fill`: "12 steps long, bars here have 16" | bar_fill 6 |
| C6 | A bend jumps back to 0 about a quarter step after its end, also under a ringing note | F, I | missing (SWELL is said to stay) | `BEND 5 0 > -2 4`, `M E4 16` | nothing; in the MIDI -2 at step 9, 0 at step 9.25 | 252 places in 114 |
| C7 | A bend past 2 half steps is cut to 2 | F, I | half ("range 2") | `BEND 1 0 > 5 4` | nothing | 0 |
| C8 | KEY, TEMPO and SWING outside a section hold for the whole song, and so does KEY inside one; the last line wins | F, I | missing | `KEY` in section B; `TEMPO 140` in a PAT | nothing; section A's `steps=` follows B's key | open |
| C9 | `2:9-16 riff` plays steps 9 to 16 of the riff; it does not start the riff at step 9 | F, I | missing (`mute` alone is explained) | `2:9-16 e` | nothing; the first half is missing | open |
| C10 | `mute` takes lane names or ALL, with spaces, no commas, no drum or pattern names | F, I | half | `2 mute BASS, KIT`; `mute kick` | `unknown lane BASS,` | 0 |
| C11 | One place per line: no `1-2,4 k`; `once`, `up=` and so on stand after each name | F, I | missing | `1,3 k` | `cannot read the place '1,3'` | 0 |
| C12 | PAT takes no `up=` (a use does); a use takes no `len=`, `late=`, `swing=`, `steps=` | F, I | half | `PAT c = b up=5`; `1-4 b len=0.5` | `unknown option`, with the list | 0 |
| C13 | A pattern stands above its first use; a name is used once | F, I | missing | `PAT c = b` above `b` | `no pattern called b` | unknown_pattern 2 |
| C14 | KEY takes notes, not words | F, I | half | `KEY E dorian`, then `steps=-2` | a note, then an error | 0 |
| C15 | Section header: only `bars=` and `metre=`; swing and tempo are lines of their own, `TEMPO` with its bar | F, I | half | `SECTION "A" bars=4 swing=58`; `TEMPO 90` | `unknown option`; "bars 90-90, but there are only 4" | 0 |
| C16 | LAYER: names in quotes without commas, written exactly, after the options | F, I | example | `in "A", "B"` | `LAYER names a section ","` | 0 |
| C17 | Industrial drum rows know no `O` and `h`, guitar grids no `o` and `g`, N lines no brackets; funk has all three | I | half | `hat O...`; `N 1:3:[D3 A3]:120` | says it is funk-only | 0 |
| C18 | KIT takes drum rows and N lines only; chord names end at `+ ++ t f o m M` | F, I | half | `M kick 8`; `M E1m7 16` | `line_kind`; `cannot read note` | line_kind 3 |

Every whole example was run: 8 plans of the default reference and 7 lint-clean ones pass (7 of the 8 default ones show a warning), the funk chart passes, the industrial chart passes with the known `BEND` warning (E8 in `format-texts-against-reader.md`). Of the inline lines of all sheets, only C5's fail when used as printed.

## Proposed sentences

For the MGL reference (or the plan prompt). Lists should be printed from the program's own tables, so they cannot grow old.

- **M1** "INSTRUMENT is one of: acoustic_piano, electric_piano, synth_lead, ... (all 32). For any other sound leave INSTRUMENT out and write PROGRAM 0-127."
- **M2** "CADENCE looks at the last two chords up to its bar (without AT BAR: the last bar). AUTHENTIC needs V then I, PLAGAL IV then I, HALF another chord then V, DECEPTIVE V then vi. A loop that ends I I or V V7 has no cadence: leave CADENCE out."
- **M3** "ROLE is one of: DRUMS, BASS, PIANO, LEAD, PAD, STRINGS, ARPEGGIO, GUITAR, WINDS, BRASS, CHORDS, PERCUSSION, OTHER. A rhythm guitar is GUITAR."
- **M4-M6** "Use only these engines; PARAM only with the names listed for the engine, as a plain number (0.125, not 1/8): ... (id, roles, parameters)." The JSON prompt already sends such an engine list by role. **M7** "REGISTER spans at least 12 half steps, low note first."
- **M8** Make plan prompt version 8 the default (it uses `plan.system` text 6; versions 5 to 7 correct only VOICING). It needs no new text, and the kit check follows the version. Changing rule 8 of version 2 alone is not enough: the kit check would still object.
- **M9-M11** "Chord names end in: (printed list). Write C6 or Cadd9, not C6/9; Bm7b5, not Bø. Numerals take only 7, maj7, 9, 6, o, o7, +, sus2, sus4 and /V." In `plan.lessons`, take out `6/9`.
- **M12, M19** "Write all bars first, with `|` only between bars, then `;` and CADENCE or MODULATE, whose bars count inside this HARMONY. Repeat with `[ Am | F ] x2`." **M13, M14** "MOTIF and RHYTHM have the same number of entries, separated by spaces. A whole bar is 1/1; three eighths are 1/4. or 3/8."
- **M15-M18** "IN takes one section name and only ENGINE, THEME, DENSITY, PARAM, VARIATION, CC, MUTE; one IN per section. MUTE stands only there. Every name is used once. ENERGY, TENSION, DENSITY and VARIATION go from 0 to 1." **M20, M21** "NOTE C5 AT BAR 9 BEAT 5/2 LENGTH 1/8 VELOCITY 90; NOTE ... : this order, `;` after each note, bars counted in the song. Comments start with //, never #."

For the chart guides:

- **C1** "Everything silent for more than 2 seconds is refused unless you plan it: write a # line such as '# stop in bar 24', and keep it at 4 seconds or less." Also in both prompts, beside "everything stops". **C2, C3** "VIBES F3 to F6, EP E1 to E7, ORGAN C1 to C7. A drummer has two hands: at most two of snare, hi-hat, cymbal and tom at one moment."
- **C4, C5** "Drum rows fill whole bars too." Print the examples full: `M E2 6 D2 2 r 8`, `S (E1 . E2 E1)x4`, `M r 8 C4 8`.
- **C6, C7** "A bend goes at most 2 half steps and jumps back to 0 right after its last step. To hold it, add a second one: BEND 13 -2 > -2 4." **C8** "KEY, TEMPO and SWING above the sections hold for the whole song, and only the last KEY counts, wherever it stands. For a new key write the notes themselves, not steps=."
- **C9-C11** "A place with steps (2:9-16) cuts a window: the pattern is not moved. One place per line. mute takes lane names with spaces between, or ALL."
- **C12-C16** "up= belongs to a use, len= late= swing= to the PAT line. Write a pattern above its first use, each name once. LAYER ... in "A" "B": no comma, names exactly as in SECTION." **C17, C18** (industrial) "Drums know X x o g; guitar grids X x O - and .; chords in N lines take commas. KIT takes drum rows and N lines only."

## Open

- The kinds of the 615 songs' warnings: the song reports keep only their number. C8 and C9 are not counted.
- C1 and C3 were read in the source and counted in the reports; the judge was not run. M22 and the kit check of M8 were not run. Whether these sentences lower the refusals is unknown. It needs a paid comparison of old and new text.
