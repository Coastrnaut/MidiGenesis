# How many ideas stated in a plan can be found in its MIDI? (RP-363)

Plan written on 2026-12-23, 07:46 EST, before any MIDI file was read for this page. Exploratory: no registered entry, no test of
significance, no claim about quality, nothing was listened to. No program of the product is run. Script:
`stated-ideas-in-midi/ideas.py` (Python standard library, reads only).

## Plan

**Question.** A plan (an `.mgl` file) states ideas. How many of them can be seen in the notes of its own MIDI file, and how many would be
seen in the MIDI of another plan anyway?

**What this can and cannot show.** The plan is all that the model writes here; the program turns it into notes. So a missing idea
is a matter of the program or of a statement that cancels itself, not of a model that forgot its plan. The shares of 17 to 50% that RP-363 names from
earlier work are about models that write the notes themselves. They cannot be compared with the shares on this page.

**Known before this plan.** RP-215 (`rp215-rp401-form-and-intent.md`): in the 28 committed plans all 145 sections, 222 silent parts and
39 written repeats are as declared, but with no comparison with chance. E03: density, energy and tension follow the set value when one song is changed step by step.
RP-606: how large such a change is beside the spread between seeds. Not measured again: section lengths and names, key, tempo, metre (E63 and
`adherence-by-demands.md`). For this plan I read the text of three plans, a sample of chord lines and counts of the words used in all plans.

**Songs.** One song per brief and set.

| Set | Plans | MIDI |
|---|---|---|
| F | the 28 committed plans (24 in `tests/fixtures/r6/main/songs`, 4 in `tests/fixtures/album`), written by a Claude Code session or for the album | RP-215's files at seed 1, `C:/GIT/MidiGenesis-tmp/research-r/runs-11/f1` |
| D | RP-031 stage 2, plan written directly as MGL: per brief the lowest candidate number, then the lowest seed, that has a song | beside the plan, `C:/GIT/MidiGenesis-out/rp031/stage2/songs` |
| C | RP-031 stage 2, the route with a pop form: per brief the first row of the index | the same folder |

In set D the plan file is what the model wrote, stored as its own file; prompts, replies, request logs and checkpoints are not opened. Each plan and
MIDI file of D and C is checked against the hash in `index.csv`. In D a brief whose first candidate failed is represented by a later one.

**What counts as an idea,** and when it is found. "Strength" of some bars = the sum of the velocities of all notes that start there, divided by
the number of bars. Bars are counted from the plan; the rest comes from the MIDI file only.

| Kind | Stated when | Found when |
|---|---|---|
| 1 tune returns | a track plays the same THEME or PHRASE in two or more sections | the first notes (as many as the tune has, at most 12, at least 4, cut to the shorter section) start at the same places in the section and go up and down alike in at least 80% of the steps, in every later section |
| 2 tune returns changed | THEME ... FROM ... with one TRANSFORM, and both tunes are played | transpose: as kind 1, and the mean pitch moves to the stated side; invert: same places, opposite steps in 80%; retrograde: the steps in reverse order and opposite in 80%; stretched: places scaled by the factor |
| 3 energy moves inside a section | ENERGY a TO b, at least 0.1 apart | the second half is stronger (or weaker), as stated |
| 4 energy step to the next section | mean ENERGY at least 0.1 apart | the strength moves the same way |
| 5 high point | one or more sections, not all, have the highest mean ENERGY | the strongest section is one of them |
| 6 silent part | MUTE, or a section missing in the track's SECTIONS list | no note of that track starts there |
| 7 register | REGISTER of a track that is not a drum track | at least 95% of its notes lie inside |
| 8 part busier or thinner | IN section { DENSITY d }, at least 0.1 from the track's own value (1 if none), same engine | more (or fewer) notes per bar than in the track's sections without such a line |
| 9 cadence | CADENCE of the harmony of a section, when the harmony ends with the section | the last two different chords, read from the notes in half bars of the last two bars, are V-I, IV-I, V-vi, or the last one is V (half), counted from the song's key |
| 10 chords | HARMONY of a section | in at least two thirds of the chord places the root sounds and at least two thirds of the sounding time are chord tones |
| 11 word in a section's name | RISE, BUILD, SWELL, LIFT / FADE / CLIMAX, PEAK / DROP / BREAK, BREAKDOWN, STOP | stronger in the second half / weaker in the second half / the strongest section / stronger than the section before / weaker than the section before |

A part without a note cannot meet kinds 1, 2, 7 and 8. A silent part that a PATCH line fills again is left out and counted: the plan says both things.

**Cannot be checked,** counted and reported: TENSION steps of 0.1 or more (the only reading so far is the product's own measure, E03; a new
one would have to be invented here); calls and answers that are only names; a cadence whose harmony is cut off or that has a MODULATE; more than one TRANSFORM, or a base tune that
is never played; chords that my reader cannot read; comments; VARIATION, GROOVE and FOLLOW lines. Settings such as tempo, key, engine and
instrument are not ideas and are not counted.

**Comparison with chance.** The same statement and the same rule on the MIDI of other songs of the 85 with the same number of bars and another brief.
Fewer than 3 such songs: all songs within 10% of the length; a statement about bars that the other song does not have is not judged there. A track is
replaced by the other song's track with the same ROLE (the second LEAD by the second, or by the last if there are fewer); a song without that role
is not used. Chords and cadences are counted from each song's own key. The chance value of a statement is the share of these songs in which it is
found. This contains what songs have in common anyway (a quiet beginning, a loud refrain). A statement without such a song keeps its own result but is left out of the comparison, and counted.

**Values.** Per set and kind: plans, stated, found, share with a 95% interval, share in other songs, difference with interval. Intervals draw briefs with
replacement, 10,000 times, seed 20261223, percentile method; none for fewer than 5 briefs. When all values are equal such an interval says nothing; then the number of plans with everything
found is given with an exact 95% interval. The other songs are reused, so the intervals of the difference are somewhat too narrow.

**Checks of the script.** (a) On set F the silent parts must be 222 of 222, as RP-215 found with other code. (b) For each kind: in the first song where such an idea is
found, it is removed from the notes; exactly that statement must drop out. (c) The same song written to a new MIDI file and read again without a
change must keep every result. A kind whose plant is missed is void.

**Limits of the rules.** "Found" means that the rule fires. It does not mean that a listener would notice.

## Result (ran on 2026-12-23, 07:48 EST)

**In short.** Almost everything that a plan states in a form that can be checked is in the notes: 1,893 of 1,989 statements in 85 songs. But
45% of the same statements are also true of other songs of the same length. Chords, changed tunes, registers, returning tunes and silent parts are clearly the plan's own.
Louder and quieter passages are mostly what other songs do as well: a rise or fall inside a section is found in 83% and in 71% of the other songs. In the
plans written directly by the model (set D) that difference is +0.10 with an interval from -0.01 to +0.19, so there it is not shown.

The total mixes easy and hard kinds and is ruled by silent parts and chords (876 of 1,989). Read the rows, not the total.

| Kind | Plans | Stated | Found | Share (95% interval) | In other songs | Difference (interval) | Not compared |
|---|---|---|---|---|---|---|---|
| 1 tune returns | 59 | 91 | 83 | 0.91 (0.84 to 0.97) | 0.40 | +0.53 (0.45 to 0.62) | 4 |
| 2 tune returns changed | 9 | 10 | 8 | 0.80 (0.50 to 1.00) | 0.01 | +0.79 (0.49 to 0.99) | 0 |
| 3 energy moves inside a section | 50 | 126 | 104 | 0.83 (0.74 to 0.90) | 0.71 | +0.11 (0.03 to 0.19) | 1 |
| 4 energy step to the next section | 85 | 309 | 294 | 0.95 (0.92 to 0.98) | 0.74 | +0.21 (0.16 to 0.25) | 1 |
| 5 high point | 85 | 85 | 76 | 0.89 (0.83 to 0.95) | 0.56 | +0.33 (0.25 to 0.42) | 1 |
| 6 silent part | 81 | 457 | 457 | 1.00 (81 of 81 plans, 0.96 to 1.00) | 0.48 | +0.52 (0.47 to 0.57) | 14 |
| 7 register | 85 | 283 | 273 | 0.96 (0.94 to 0.99) | 0.37 | +0.59 (0.54 to 0.64) | 12 |
| 8 part busier or thinner | 49 | 154 | 153 | 0.99 (0.98 to 1.00) | 0.71 | +0.29 (0.24 to 0.34) | 12 |
| 9 cadence | 21 | 32 | 20 | 0.62 (0.32 to 0.81) | 0.15 | +0.46 (0.15 to 0.66) | 1 |
| 10 chords | 85 | 419 | 404 | 0.96 (0.93 to 0.99) | 0.10 | +0.86 (0.82 to 0.90) | 1 |
| 11 word in a section's name | 12 | 23 | 21 | 0.91 (0.76 to 1.00) | 0.49 | +0.43 (0.16 to 0.66) | 0 |

The column "in other songs" and the difference use only statements that could be compared. Per set, each with the same columns: `stated-ideas-in-midi/run.txt`. Every statement with its result:
`stated-ideas-in-midi/per-statement.csv`.

| Set | Songs | Stated | Found | In other songs | Songs with everything found |
|---|---|---|---|---|---|
| F, committed plans | 28 | 680 | 648 | 0.39 | 11 |
| D, written directly | 29 | 853 | 790 | 0.41 | 4 |
| C, pop form | 28 | 456 | 455 | 0.63 | 27 |

Set C has the highest shares and the least to show: 14 of its 28 songs have 20 bars, the forms are alike, and six in ten statements are true of another song too.

**Inputs.** 28 of 28 committed plans. RP-031 has 30 briefs. D has 29: 21 with the first candidate, 8 with a later one because no earlier one has a song, which may
flatter this set; P019 has no song. C has 28; P001 and P025 have none. Left out: all further candidates and repeats of the same
briefs, and stage 1. Other songs with exactly the same number of bars were found for 79 songs, within 10% for 6. No input was missing because its plan exists only in a closed file.

### Why 96 statements were not found (looked at afterwards; no number above was changed)

All cases with their values: `stated-ideas-in-midi/misses.txt`.

- **Energy (37 of 96, kinds 3 and 4): the notes got louder as stated, but there were fewer or more of them.** In 34 of the 37 the mean velocity moves the stated way
  and the number of notes the other way. The high points that were missed (9) were not taken apart. Read by mean velocity alone, 124 of 126 moves and 304 of 309 steps are found, against 0.77 in
  other songs for both. So ENERGY steers how hard notes are played, not how many there are. A writer who wants a fuller passage has to state it by parts or
  DENSITY.
- **Cadence (12): mostly my rule.** In 10 the last chord is stated for the last two bars, so the dominant lies before the two bars that the rule reads. With four bars 28 of 32 are found,
  against 0.25 in other songs.
- **Returning tune (8) and changed tune (2): mostly my rule.** Eight of the ten have a tune of two or three notes, and the rule asks for four. In the other two (D P016, P030) the tune is bent to
  other chords by FOLLOW HARMONY.
- **Register (10): a real gap, see below.** All ten tracks play a written tune with FOLLOW HARMONY.
- **Chords (15).** Two are introductions with drums only (main-16, main-18). In the other 13 the missed places I listed (the first four of each section) mostly have the root but too few chord tones
  (23 places, 0.19 to 0.66; the root is missing in 3 of them). Which part plays the other notes was not looked at.
- The rest: one string part (C P014) and two words (main-14 "SWELL", D P021 "BREAK").

### Found on the way: FOLLOW HARMONY moves notes out of the stated register

The language page says that REGISTER "bounds the pitches" (`docs/lab/reference/mgl/grammar.md`). Among tracks whose tunes are written inside their own register, a note sounds
outside it in 11 of 34 with FOLLOW HARMONY and in 0 of 37 without (ran). The distance is one semitone, once two; 2 to 14 notes per track. Reason (read, not run):
`followHarmony` in `src/mgl/theme_follow.cpp` on origin/main moves a strong-beat note to a chord tone and is not given the register. I found no MG id in main's ledger for it
(search for FOLLOW or snap together with register). *Proposal for engineering:* choose the nearest chord tone inside the register, or say in a message that the note left
it. *Acceptance:* main-08 at seed 1 has no LEAD note outside 65 to 76, or the message names them; a tune without FOLLOW stays unchanged. *Planted failure:* today's function, 8 of 64 notes.

### Cannot be checked

| Statement | F | D | C |
|---|---|---|---|
| TENSION step of 0.1 or more | 0 | 108 | 25 |
| DENSITY line in every section, or with another engine: nothing to compare with | 0 | 7 | 78 |
| changed tune: none or several changes, or the base tune is never played | 7 | 1 | 0 |
| cadence cut off, elsewhere or with a change of key | 0 | 1 | 0 |
| name that says call, answer or reply | 3 | 3 | 3 |
| silent part that a PATCH line fills again | 0 | 4 | 0 |
| comment lines | 53 | 8 | 0 |
| FOLLOW / VARIATION lines | 24 / 0 | 25 / 23 | 0 / 0 |

TENSION is the largest gap: 133 stated steps, and no reading that is independent of the product.

### Checks of the script

- Silent parts on set F: 222 of 222, as in RP-215 with other code.
- Planted: for each of the 11 kinds one found idea was removed from the notes, and that statement dropped out 11 of 11 times. My plan said that nothing else may change; that was asked
  too much. For kinds 2, 3, 4 and 11 one or two statements about the same bars changed as well (`stated-ideas-in-midi/planted.txt`).
- Unchanged: 85 of 85 songs written to a new MIDI file and read again keep every result.
- Set F at another seed (7301): 4 of 680 results differ (three about energy or a word become found, one is lost). D and C have one seed.
- A second run of the count gives the same output.

### Limits

- The program builds the notes from the plan. The table shows how faithful that step is and how much of a plan is special to it. It says nothing about a model that writes notes
  itself, and the 17 to 50% of earlier work is no yardstick for it.
- "In other songs" depends on the set: other songs of the same model and mostly pop forms. With more different songs it would be lower.
- 0.8, 0.95 and two thirds are my limits, fixed before the run. They were not varied.
- Only direction counts for energy and density, not size. Nothing was listened to.
- Briefs of D and C are the same 30; sets are pooled with the brief as the unit.

## Ready ledger text for RP-363

> 2026-12-23: answered on recorded songs. 1,893 of 1,989 checkable ideas stated in 85 plans (28 committed, 57 of RP-031) are found in their MIDI; 45% of such statements also hold in other songs of the same
> length. Difference with other songs: chords +0.86, changed tune +0.79, register +0.59, returning tune +0.53, silent part +0.52, cadence +0.46, energy inside a section only +0.11 (not shown for plans
> written directly by the model). ENERGY moves loudness, not the number of notes. TENSION (133 steps) cannot be checked independently. The notes are built by the program, so this is no
> measure of a model that writes notes itself. Evidence: `docs/lab/research-review-audit/stated-ideas-in-midi.md`.

With RP-215 (sections) and `adherence-by-demands.md` (number of demands) all three tables of the acceptance text exist, each with its inputs listed. The item can be closed. Three of its findings
are not answered by these pages and need a place first if they are to be kept: tension curves of a model against template curves (i21834), reference arcs annotated independently (c474), and the
simulated power check with heard boundaries (c304).

**For the papers:** no pair. I found no sentence that these numbers contradict, but I read only the lines about E03 and E17, not the whole papers. If a sentence is wanted, it must carry the comparison with other songs.

## Second reading by the research lead (2026-12-23, 07:54 EST)

I tested the register finding on four songs of one track (build 751711186f; `REGISTER C5..C6`; chords C, G, C, G). It is wider than the page says:

| Written tune | Setting | Notes outside C5 to C6 | Message |
|---|---|---:|---|
| C5 E5 G5 E5 | none | 0 of 16 | none |
| C5 E5 G5 E5 | `FOLLOW HARMONY` | 2 of 16 (B4) | none |
| C5 E5 G5 E5 | `FOLLOW HARMONY main TRANSPOSE` | 6 of 16 (down to G4) | none |
| G4 E5 G5 E5 | none | 4 of 16 (G4) | none |

So `REGISTER` does not hold for a written tune at all, and neither compiling nor `mgl validate --lint` says so. The guide says that it "bounds the pitches".
The counts in the tables above were read, not repeated. RP-363 is closed; its three open findings went to RP-317.
