# How many ideas stated in a plan can be found in its MIDI? (RP-363)

Plan written on 2026-12-23, about 08:00 EST, before any MIDI file was read for this page. Exploratory: no registered entry, no test of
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
