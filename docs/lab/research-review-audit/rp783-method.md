# RP-783: how to test two ideas before anything is built

Research lead, 2026-12-23. Plan written 05:34 EST, before any run. The two ideas are OPP-02 (a melody written relative to the
chords) and OPP-06 (finding phrases and sections by the shortest description), both in `docs/lab/eng-support/opportunities.md`.
Scripts: `rp783/phrases.py` and `rp783/melody.py`. The last section is about RP-780 (reviewer remarks that are cut).
Section 1 is the plan and is unchanged since it was committed (4fdd3eaa7c), except for its time of writing.
Product facts are read on `main` at c5a5429958. The product is not run.

## The answer first

| Idea | Rule fixed before the run | Verdict of this page |
|---|---|---|
| OPP-06, phrases by the shortest description | failed, on both counts | Not worth building as written. It is a good finder of repeats and a poor finder of borders. Build the small part only: name the bars that repeat (MG-1587, AC-4). |
| OPP-02, a notation with letters for "chord note", "passing note" | passed for keeping the tune; failed as a finder of wrong notes | Not worth building as a notation. The useful part needs no new notation: a third way of `FOLLOW HARMONY` that keeps each note's job. First let the assistants use the way that exists (MG-3950). |

All of this rests on ten short songs and one tune that I wrote myself. It can show that an idea fails. It cannot show that a listener likes the result.

## 1. Plan of the small trial

All songs are written by hand for this page. No copied song and no data set. The scripts contain my own short copies of the
product's rules, so a result here speaks about the rule, not about the program.

### 1.1 Phrases (OPP-06)

**Fixtures.** Four written phrases A, B, C, D with melody and chords, one bass and one drum part.

| Song | Form | Planted borders | What it tests |
|---|---|---|---|
| P1 | A A B A, 4 bars each, same parts all the time | 3 | repeats without a change of parts |
| P2 | A B A B C B | 5 | verse and chorus |
| P3 | A B A B | 3 | two phrases that always come together |
| P4 | A B C D, no repeat | 3 | nothing repeats |
| P5 | A A' B A', the last bar of A' is new | 3 | a changed ending |
| P6 | A, A two semitones up, B, A | 3 | a moved repeat |
| P7 | one bar played 16 times | 0 | a false alarm |
| P8 | A A B A with phrases of 5, 5, 3, 5 bars | 3 | lengths that no fixed grid meets |
| P9 | P8, and the drums enter two bars after the start of the second A | 3 | a change of parts that is no border |
| P10 | P8, and the parts change at each border | 3 | the easy case for today's program |

**Compared.** (a) The shortest description, formula 1 of Dai2020automatic with its weights (1.0 for each phrase, 1.3 for each bar of
each different phrase), phrases of 2 to 16 bars, exact search. (b) Today's border finder (`formSegment` in
`src/analysis/adherence/structure_adherence.cpp:311`): it sees how many notes each part plays in a bar, no pitch. (c) Today's
phrase rule (`melodyPhrases`, `src/analysis/metric_form.cpp:259`): a rest of at least one beat. (d) A border every 4 bars, with no look at the notes.

**Two phrases match** when the mean likeness of their bars is at least 0.75 (the product's own bar likeness and its own limit for "recurs").

**Measure.** F of the borders at the exact bar and within one bar (Raffel2014mireval, section 3.4), and F of the pairs of bars that share a letter.
The first and the last bar line are not counted.

**Check of the measure.** The true borders of P8 must give 1.0. All borders moved by one bar must give 0 at the exact bar and 1.0
within one bar. A planted relabelling (B called A) must lower the pair F and leave the border F.

**Rule fixed now.** The idea fails the small trial if the mean exact F of (a) over P1 to P6 and P8 to P10 is less than 0.2 above
the better of (b) and (d), or if (a) puts a border in P7.

**What I expect.** (a) finds P1, P2, P6, P8, P9, P10. It joins A and B in P3 (2 + 1.3 x 8 = 12.4 against 4 + 1.3 x 8 = 14.4).
It finds nothing in P4. It cuts P7 into four parts of four bars (4 + 1.3 x 4 = 9.2, the smallest), so it should fail the P7 rule.

### 1.2 Melody relative to the chords (OPP-02)

**Fixture.** One written tune of 8 bars over C, Am, F, G, C, Am, Dm, G with passing notes, neighbours and approach notes.

**Part A: right and wrong notes.** I plant 10 wrong notes, one at a time, and 8 unusual but right notes (chromatic approach, suspension,
anticipation, appoggiatura, blue note, held common note, neighbour with a chromatic step, colour note at the end). Each has its reason written beside it
before the run. Four measures judge each version: strong-beat chord fit (today's), chord fit of all notes, "in the scale", and
the categories of Keller2007a (chord, colour, approach that resolves by step, scale note that moves by step; everything else is a finding).
Reported: how many of the 10 are found and how many of the 8 are wrongly found.

**Part B: the same tune over four other chord rows.** Four ways: the notes as written; `FOLLOW HARMONY SNAP`; `FOLLOW HARMONY TRANSPOSE`
(`src/mgl/theme_follow.cpp:95`); and the categories, realised as near as possible to the written tune. Reported: strong-beat fit, findings of the
category check, share of steps that keep their direction, mean change in semitones, and how many different tunes fit the same
category line (how much of the tune the notation leaves open).

**A warning fixed now.** For the category way, the chord fit is right by construction. It proves nothing about the idea. Only
the direction, the change and the openness can speak against it.

**Rule fixed now.** The idea fails the small trial if SNAP already reaches 0.9 on the strong beats of all four rows and the
category way does not at least halve the remaining findings of SNAP, or if it keeps the direction of fewer steps than SNAP by more than 0.1.
The category check fails as a wrong-note finder if it finds fewer than 8 of 10 or wrongly finds more than 2 of 8.

**What I expect.** SNAP reaches 1.0 on strong beats but leaves findings on weak beats. The category check finds most wrong notes and wrongly
finds the anticipation, the suspension and the blue note (3 of 8), so I expect it to fail as a finder. Many thousands of tunes fit one category line.

## 2. OPP-06: phrases and sections

### 2.1 What the program has today (read)

- `studio analyze form-score` finds sections from the notes (MG-920) and `noteChanges` (MG-2992, `src/analysis/section_boundaries.cpp:65`) uses the same finder. It sees how many
  notes each part plays in a bar, and no pitch.
- `melodyPhrases` (`src/analysis/metric_form.cpp:259`) starts a phrase after a rest of one beat.
- The likeness of any two bars is computed (`metric_form.cpp:54`), also for moved repeats, but only totals reach the person: how much repeats, not which bars.
- `discoverMotifs` (MG-1648) lists literal repeats of 4 to 8 notes.
- Open and close to this idea: MG-2756 AC-2 (letters and borders against planted songs), MG-1587 AC-4 (an imported song gets sections, and repeats share a letter), MG-2412.

### 2.2 Result of the small trial (run)

Border F at the exact bar. "Shortest" is the idea.

| Song | Shortest | Today's finder | Rest of a beat | Every 4 bars |
|---|---|---|---|---|
| P1 A A B A | 1.00 | 0.00 | 1.00 | 1.00 |
| P2 A B A B C B | **0.40** | 0.00 | 0.91 | 1.00 |
| P3 A B A B | 0.50 | 0.00 | 1.00 | 1.00 |
| P4 A B C D | 0.00 | 0.00 | 0.60 | 1.00 |
| P5 changed ending | 1.00 | 0.00 | 1.00 | 1.00 |
| P6 moved repeat | 1.00 | 0.00 | 1.00 | 1.00 |
| P8 lengths 5, 5, 3, 5 | 1.00 | 0.00 | 0.50 | 0.00 |
| P9 P8 with a decoy | 1.00 | 0.00 | 0.50 | 0.00 |
| P10 parts change at borders | 1.00 | 1.00 | 0.50 | 0.00 |
| Mean of the nine | **0.77** | 0.11 | 0.78 | 0.67 |
| P7 one bar 16 times (no border) | 3 false borders | none | none | 3 false borders |

The check of the measure passed: true borders gave 1.0; borders moved by one bar gave 0 at the exact bar and 1.0 within one bar; B called A lowered only the pair F (0.83).

**The rule says no.** The lead over the best rival named in the rule is 0.10, not 0.20 (0.77 against 0.67 for "every 4 bars"). And the loop P7 is cut into four "phrases".

**What went wrong, song by song.**
- P7 and P3 follow from the formula itself. A border costs 1.0 and a bar costs 1.3, so an endless loop is cheapest in four parts (9.2), and two phrases that always come together
  are cheapest as one (12.4 against 14.4). No setting of the search repairs this.
- P4: where nothing repeats, the formula has nothing to say. OPP-06 counts this silence as a success.
- P2 was a surprise. I expected 1.0. Bars 3-8 and 19-24 count as "the same phrase" with a mean likeness of 0.76, because four equal bars pay for two unlike ones (0.25 and 0.33).
  So the borders slide two bars early, and the total gets shorter. Changed endings need this tolerance; borders are spoiled by it.

**What went right.** It is the only way here that finds phrases of odd length without a change of parts (P8, P9), gives them the right letters, and is not misled by drums that enter
in mid-phrase. Today's finder met no true border exactly in eight of the nine songs, and named a wrong one in three (P2, P4, P9). That is by design: it looks for a change of parts.

**Tried afterwards** (this cannot rescue the rule): asking for equal bars (limit 1.0) repairs P2 and lifts the mean to 0.83, still less than 0.20 ahead. The exact search took
0.3 s for 48 bars and 2.8 s for 72, so it grows fast; Dai2020automatic reports 345 s a song on average, and 21 s for the faster four fifths of its songs.

**Do not read the rest rule's 0.78 as praise.** My phrases A and B end with a rest, because I wrote them so. Six of the nine songs have phrases of four bars, which is just as kind to "every 4 bars".

### 2.3 The full method, if someone still wants it

| Point | Method |
|---|---|
| Question | Does the finder give better borders and letters than a fixed grid, the rest rule and today's finder, on songs where the four disagree? |
| Songs | 7 planted forms: A A B A, A B A B C B, **A B A B**, no repeat, **one loop**, changed ending, moved repeat. 50 made songs each, seeded. Phrase lengths drawn from 3 to 9 bars, never all equal; half of the phrases end without a rest; half of the songs have a decoy change of parts. |
| Measure | F of borders at the exact bar and within one bar; pair F of the letters; false borders in the loop and in the songs without repeats. |
| Wrong if | mean exact F is less than 0.20 above the best of the three rivals; or more than 5 of 50 loops get a border; or the lower end of a 95% interval over songs for the lead is below 0. |
| Check | the same planted faults as in section 1.1, on every run. |
| Cannot show | that people hear these borders. The songs are planted, so the "truth" is mine. Dai2020automatic reports 92% agreement with human labels, on Chinese pop and on songs with a known melody. |
| Size and time | 350 songs; about half a day to write, under 10 minutes to run up to 40 bars a song; no provider. |

**A gap in the present wish list.** The test in OPP-06 uses only A A B A, A B A B C B and songs without repeats. Those are the forms where the formula cannot look bad.
MG-2756 AC-2 repeats that goal ("at least 45 of 50 equal; border F 1.0"). Proposed addition: *"The planted set includes A B A B and one bar played 16 times. The report may answer
'cannot tell', but it must not name borders inside the loop."* Test: P3 and P7 of this page.

**The small part worth building** is not a border finder but a list of repeats: "bars 9-12 repeat bars 1-4, two semitones higher". The likeness table is there. It needs no weights and makes no
claim about phrases. This is MG-1587 AC-4. Test: P1, P5 and P6 name each repeat; P4 names none; P7 says "one bar, 16 times".

## 3. OPP-02: a melody relative to the chords

### 3.1 What the program has today (read)

- `FOLLOW HARMONY SNAP` moves strong-beat notes to the nearest chord note, `TRANSPOSE` moves the theme with the chord root (MG-620, `src/mgl/theme_follow.cpp:95`).
- OPP-02 gives as a reason that 0 of 183 recorded plans use it. One cause is in our own text: the guides tell the assistant that FOLLOW has no effect
  (`src/orchestration/prompt_kit.cpp:380`, `:418`, `:438`). That is no longer true, and MG-3950 is open for it. They also say that a theme "does not follow" the chords (`:384`, `:411`, `:441`).
  That is true only without `FOLLOW HARMONY`, and MG-3950 does not name these three sentences. I did not test how much the text matters.
- MG-4023 (a brief that asks for it gets it) and MG-2049 AC-1 (name each non-chord note: passing, neighbour, suspension) are open.

### 3.2 Part A: wrong notes and unusual right notes (run)

| Measure | Wrong notes found, of 10 | Right notes wrongly found, of 8 |
|---|---|---|
| Strong-beat chord fit (today) | 6 | 5 |
| Chord fit of all notes | 6 | 3 |
| In the scale | 8 | 3 |
| Categories (the idea) | **10** | **4** |

The categories find every planted wrong note, also the four on weak beats that today's strong-beat fit cannot see. But they also call four right notes wrong: the suspension, the early note of the next chord,
the leaning note and the blue third. The limit was two, so **the category check fails as a finder of wrong notes**. I expected three. It must not become a warning. MG-2049 AC-1 has it right:
it names these notes and counts none of them as an error.
The 10 of 10 is flattering: I knew the categories when I chose the notes.

### 3.3 Part B: one tune over four other chord rows (run)

Range over the four rows.

| Way | Strong-beat fit | Findings of the category check | Steps that keep their direction | Semitones moved per note |
|---|---|---|---|---|
| As written | 0.06 to 0.81 | 4 to 11 | 1.00 | 0 |
| SNAP | 1.00 | 2 to 5 | 0.62 to 0.88 | 0.14 to 0.63 |
| TRANSPOSE | 0.50 | 7 to 10 | 0.88 to 0.97 | 2.54 to 3.51 |
| Categories | 1.00 | 0 | 0.91 to 0.97 | 0.91 to 1.66 |
| SNAP that keeps directions (tried afterwards) | 1.00 | 2 to 5 | 0.85 to 0.94 | 0.17 to 0.74 |

**The rule did not stop the idea here.** But one half of my rule was empty: zero findings follow from the way the notes are made, so that half could not fail. The half that could fail is the direction of
the steps. There the categories did better than SNAP in all four rows. SNAP that keeps directions, tried afterwards, was better than the categories in one row (0.94 against 0.91).

**What this really tested.** I took the categories from a tune written with pitches, over its own chords. No one wrote the letters by hand. So the gain does not need the notation.

**What speaks against the notation.** One line of letters, with every up and down kept, fits between 60 and 210 thousand million different tunes (6.1e10 to 2.1e11). The letters say what job a note has, not
which note it is. A hook is a hook because of its notes, and the program would choose them, not the assistant. Two further costs are in the sources. Vasileva2026large: many rules at once are rarely all met
(5.7% at eight rules in its example). Ding2026executable: a structure given before the first try lowered success at the first try (23.17% to 18.67%, on music requests).

**TRANSPOSE is treated unfairly here.** It is meant for a theme over one chord; my tune has its own chords.

### 3.4 What to do instead, cheapest first

1. MG-3950, one more line: *"The new versions of the three theme sentences say: unless the track has FOLLOW HARMONY."* Test: `core.prompt_directives_text` also looks for these three; planted fault: today's text.
   MG-3950 keeps version 2 as the default until it is measured, so the old text stays in use until then.
2. Let SNAP keep the direction of the steps when it chooses between chord notes. In the two rows where SNAP was worst it rose from 0.62 to 0.85. It changes the notes of songs that use SNAP, so it needs its own name or
   version. Test: the row Dm G C C Dm G Am Am keeps at least 0.8 of the directions, and strong beats stay at 1.0. I found no MG id for it.
3. Only if 1 and 2 are not enough: a third way, `FOLLOW HARMONY <name> KEEP_JOBS` (name open). The assistant writes pitches as now, over named chords. Over other chords each note keeps its job. Over its own chords nothing changes.
   I found no MG id for it.

### 3.5 The full method

| Point | Step 1, without a provider | Step 2, with an assistant (needs the owner's approval first) |
|---|---|---|
| Question | Does keeping jobs keep a tune better than SNAP and SNAP with directions? | Do assistants write better first plans with it than with pitches and SNAP? |
| Material | 40 tunes from the program's own seeded lead engines and 10 written by hand, each over 10 chord rows, two of them with chords outside the key | 40 briefs, each in 3 ways: pitches; pitches with SNAP taught; the new way taught |
| Measure | directions kept, semitones moved, repeats that stay equal, slots with no possible note. Chord fit is reported but decides nothing | plans that compile at the first try; strong-beat fit; share of hooks that come back unchanged in shape |
| Wrong if | directions kept is less than 0.10 above the better SNAP, or more than 2% of the slots have no possible note, or equal bars over equal chords stop being equal | first-try success is more than 0.05 lower than with SNAP taught, or the hook share is not higher |
| Check | shift one realised note by a semitone: the measure must report it | one brief with a planted broken plan in each way |
| Cannot show | that the tune sounds better | the same; and nothing about other models or later versions |
| Size and time | 500 pairs of tune and row; half a day to write, minutes to run | 120 plans. With a spread of 0.2 between pairs, 32 pairs show a difference of 0.1 four times out of five. The spread is a guess, to be measured on 10 briefs first |

Step 2 starts only if step 1 does not prove the idea wrong. The pilot briefs are not used again.

## 4. RP-780: reviewer remarks that are cut

**The fault (read and run).** `docs/lab/paper/tools/integrate.py:476` keeps only the first 400 characters of a remark. There are 41 remarks. 24 have 400 characters in the page; 23 of them are really cut, and one is exactly 400 long.

**The patch.** `rp783/rp780-full-remarks.patch` removes `[:400]`, one line. I ran the tool with and without it in a copy outside the repository. Only `counterarguments.md` differs, in 23 lines. All 41 remarks are then whole.
The longest line has 915 characters. The remarks stay in their raw form with field names.

**Do not run the tool yet. A rebuild today would undo work, with or without the patch.** The unchanged tool changed five pages in the copy:

| Page | What a rebuild does today | What to do first |
|---|---|---|
| `bibliography.bib` | **drops 11 references** that were typed into the generated file: Ferraz2024decrim, Zhang2025divide, Pape2026silent, Harikumar2026plancompiler, Row2026first, Bansal2026harness, Fagerland2013mcnemar, Yuan2025structured, Kanishka2026structure, Cameron2008bootstrap, FielPeres2026effect | copy these 11 entries to `bibliography-extra.bib`. Tried in the copy: all 338 entries are then kept |
| `assertionoutline.md` | **brings back an old, false sentence** in C07-R2: "no paper experiment has crash-tested". The page now names E08 | correct `revised_text` of C07-R2 in `evidence/literature/C07.json` |
| `counterarguments.md` | adds a contrary study to C04-R1 (arXiv 2610.19999) that is in the source file and missing in the page; log counts of 7 claims rise by 1 or 2 | nothing, this is right |
| `redteam-register.md`, `redteam-register.json` | the same study, marked "unreviewed", and the same counts | nothing, this is right |

Order for the lead: the 11 entries, the C07 sentence, the patch, then one rebuild. A guard would help: the tool stops when the page holds a reference that the rebuild would drop. Test: add one entry to the page only; the tool must name it.

## 5. What I did not do

- I did not run the product. The rules in the scripts are my own short copies, read against `main`, not tested against the program. The finder copy uses three parts where the product uses 16 channels.
- The matching of phrases compares each repeat with the first one only, not every pair as in Dai2020automatic. The search is otherwise exact.
- I read the passages named here, not the whole papers. The 79% and 92% figures of Dai2022what and Dai2020automatic are theirs, not checked.
- No one listened to anything.

## 6. Second reading by the research lead (2026-12-23, 05:44 EST)

- Both scripts were run again: the same numbers. The three theme sentences were read in the code. The two verdicts are accepted: neither the border finder nor the notation is proposed for building.
- **RP-780 is repaired, in the order of section 4:** the 11 references stand in `bibliography-extra.bib`, C07-R2 has the sentence of the page, the limit of 400 is gone, and the pages were built once. The outline did not change and all 338 references are kept.
- The tool now stops when a rebuild would drop a reference. The self-test plants one.
