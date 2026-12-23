# RP-783: how to test two ideas before anything is built

Research lead, 2026-12-23. Plan written 05:40 EST, before any run. The two ideas are OPP-02 (a melody written relative to the
chords) and OPP-06 (finding phrases and sections by the shortest description), both in `docs/lab/eng-support/opportunities.md`.
Scripts: `rp783/phrases.py` and `rp783/melody.py`. The last section is about RP-780 (reviewer remarks that are cut).
Product facts are read on `main` at c5a5429958. The product is not run.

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
