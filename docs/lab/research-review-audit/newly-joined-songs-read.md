# Are the 60 newly joined songs whole? (group R84, 2026-12-23)

**Answer: I read the cut in all 60 songs and found no missing and no doubled music. 60 of 60 are whole as far as reading and counting can show.** The limit of that is in "What this does not prove".

**One warning for Music.** Take the joined texts of build 751711186f (column `joined_text` of the list), not the `joined.txt` in the folders of the real runs. In two of those older files the join is broken, and the filed text does not export:

- **w1086:002:** `PAT tambA PERC vel=-6tamb ..g.x.g...g.x.g.` (tambourine, first heard in bars 33 to 40)
- **w526:002:** `PAT padL SYNPADSWELL 1 58 > 110 60` (pad, first heard in bars 25 to 28)

The new build sets a line break there and both are right. The file `cmp.log` / `cmp1.log` of the build check already says "filed text did not export" for both.

## How it was done

- **Data (run):** the two parts of each song from `stream.jsonl`, and the joined text. For all 60 the joined text is exactly part 1 plus part 2; in 3 songs (w1086:002, w526:002, w1960:003) one line break is added between them. The hashes of all 60 joined texts equal their join records.
- **Reading:** the 12 lines before and after each cut. For cuts in the song plan also the plan at the top of the song, where it names the parts.
- **Counting (run):** beats per bar, strokes against notes, bars in order, parts used but not defined, defined but never used, equal lines, length of swells against the part, bars of a section without any part.
- **MIDI (run on files that existed):** four odd cuts were compared with the exported MIDI. Nothing was exported anew; no program of the product was started.

## Five cuts that look odd, and why the music is complete

| Song | What stands at the cut | Judgement |
|---|---|---|
| w740:001, bar 39 | `[E4` + `] 5 r 3`: the upper note of the octave is lost | whole: right below, `BAR 3`, `N 11:5:E5:93` puts it back; in the MIDI both notes start together. Same verdict as `seam-damage-test.md`; I agree |
| w2063:001, bar 31 | `BAR 3` stands twice, nothing between | whole: in the MIDI the bass has one bar each on B, A#, G#, F#. Same verdict as the earlier page; I agree |
| w1913:002, bar 54 | `@90` + ` \| Bb3 2`: a bar mark in the middle of a bar | whole: 20 steps in the bar; in the MIDI the trombone notes follow without a gap or shift |
| w659:002, bar 12 | `G4 3` + ` \| @84 F4' 2`: the same | whole: the copy of the part has the same three notes without the mark, and the MIDI has them at the same steps |
| w874:002 | cut inside a comment: `has the` + `# tune` | whole: no note is touched; a word of the comment may be lost |

The third earlier verdict, w391:001 ("nothing is missing"), I also agree with. A search of the pages in docs/lab by song number found no verdict on the other 57 songs.

## Check of the method

A fixed seed (84) picked 12 of the 60 songs; 6 lost one line within 12 lines of the cut. I judged them before I opened the key and before I read the true songs. That is the other way round from the brief, because after reading I would have known the songs.

| Case | Lost line | Caught? |
|---|---|---|
| w2063:001 | `BAR 4` | yes: two bars of notes under one bar number |
| w1140:003 | snare row of a four-bar beat | yes: four bars without any snare |
| w1672:002 | `PAT bassT BASS` | yes: part used, not defined |
| w331:004 | one bar of the trombone's last tune | yes: 3 bars, trumpet and sax have 4 |
| w1086:002 | low conga row | yes, but **not a fair catch**: I had seen this row before in the join record |
| w1689:001 | first bar pair of the string chords | **only at the second look**, when I knew that one was still open: the swell lasts 4 bars, the notes 2 |

- **First look: 4 of the 5 fair cases. No false alarm on the 6 untouched songs.**
- The lesson from the sixth (swell length against part length) was built into the count before the other 48 songs were read.
- All 12 true songs turned out to be whole, so none had to be taken out of the count.

**How much would counting alone see? (run on all 60)**

| Planted in each song | Shows as a new fault in the counts |
|---|---|
| 3 to 237 characters lost right at the cut, before or after it, 80 cases a song | 4,625 of 4,800 (96%) |
| One whole line lost within 12 lines of the cut | 691 of 1,166 (59%) |

A true loss would sit at the cut itself, because each part arrives in one piece. So the first row is the fitting one. The 59% agree with what the earlier pages say about whole lines. These are the counts of my script, not of the build.

## What this does not prove

- A loss whose two ends fit together stays invisible: for example some notes of an `N` line (12 songs are cut in one), or a whole comment, or a doubling lane that nothing else refers to.
- Seven cuts fall between two lines (w1086:002, w1456:002, w1741:003, w1960:003, w526:002, w874:003, and w874:002 after a comment). There a whole lost line would leave the least trace. In each the lines around fit the plan or the neighbouring parts.
- The weakest proof by count: w1350:002 (64 of 80), w1403:003 (66), w874:002 (67). Reading supports all three: the snare steps are those the comment names; the cut part of w1403:003 is a rest that is never used; the third is a comment.
- Whether a song is good, or right far from the cut, was not judged.

## A correction to the task

The songs are new against build 1996e5c352. But 54 of the 60 were already joined on 2026-12-22, when they were made, by build 9ee2d6c42. 50 of these texts are the same as now. Four differ: the two broken ones above, and w1456:002 and w874:002, where only an empty line or a comment differs. Only six were held then: w363:002, w363:003, w391:001, w691:004, w740:002, w841:004.

## All 60 songs

"First heard" counts bars of the whole song; Music can listen there. The last column says how many of the 80 planted losses at that cut the counts would show.

| Song | Line of the cut | Part | First heard in bars | Why whole | Planted losses that show |
|---|---|---|---|---|---|
| w1086:002 | 351 of 497 | tambA PERC | 33-40 | the tamb row is one full bar; cut between header and row | 80 of 80 |
| w1124:003 | 352 of 726 | orgV2 ORGAN | 25-26 | chord closed, bars of 20 steps full | 78 of 80 |
| w1157:004 | 277 of 763 | epT2 EP | 65-68 | 4 bars of 14 steps, 7 strokes and 7 chords | 77 of 80 |
| w1210:002 | 383 of 847 | talkSolo TALK | 39-45 | 7 rows, as the comment says (4 + 3 bars) | 80 of 80 |
| w1244:003 | 498 of 770 | lastS SAX | 63-70 | 8 bars full, same shape as trumpet and trombone | 77 of 80 |
| w1298:004 | 152 of 591 | fill6 KIT | 48-48 | row full; six rows of one bar | 77 of 80 |
| w1403:003 | 254 of 794 | tptRest TPT | never | rest bar; the part is never used | 66 of 80 |
| w1456:002 | 642 of 762 | song plan | SECTION A1 from bar 5 | intro as in the plan: snare and wheels, clav echo, kick, hat, guitar, bass | 80 of 80 |
| w1582:002 | 295 of 811 | bassHook BASS | 41-44 | bars 1 to 4 in order, note complete | 80 of 80 |
| w1617:004 | 507 of 523 | song plan | SECTION Part 4 from bar 33 | "5" + "-6 pktA"; bars 1 to 12 all covered, as in the plan | 79 of 80 |
| w1637:003 | 284 of 569 | bassDrop BASS | 27-34 | bars 1 to 8 in order, note complete | 76 of 80 |
| w1653:003 | 47 of 714 | pocketA SYNB | 5-6 | note complete, bars 1 and 2 | 73 of 80 |
| w1689:001 | 464 of 575 | tptO TPT | 89-92 | bar full, trombone has the same rhythm | 80 of 80 |
| w1725:003 | 276 of 704 | epLift EP | 13-16 | chord closed, 4 bars full | 76 of 80 |
| w1741:003 | 470 of 776 | beatT KIT | 53-54 | bar 1, then bar 2; the lanes above also have two bars | 76 of 80 |
| w1793:001 | 48 of 796 | bsV BASS | 3-6 | 9 strokes, 9 notes | 78 of 80 |
| w1814:002 | 188 of 558 | hookT TPT | 21-24 | bar full, sax has the same rhythm | 80 of 80 |
| w1906:003 | 429 of 546 | hookLast TPT | 61-68 | bar full, tune backwards as the comment says | 78 of 80 |
| w1913:002 | 424 of 526 | boneHook BONE | 51-54 | stray bar mark, see below | 79 of 80 |
| w2005:001 | 52 of 519 | hatA HATS | 3-4 | row full, two bars like the other lanes | 80 of 80 |
| w331:004 | 569 of 709 | bassEnd BASS | 73-73 | "PA" + "T bassEnd"; all end parts there | 80 of 80 |
| w363:002 | 146 of 612 | epUp EP | 13-16 | bar full, same rhythm as the next three rows | 79 of 80 |
| w391:001 | 531 of 851 | climbS SAX | 33-36 | bar full, same rhythm as trumpet and trombone | 77 of 80 |
| w642:004 | 70 of 748 | kkT KICK | 37-40 | "B" + "AR 2"; bars 1 to 4 in order | 78 of 80 |
| w740:001 | 332 of 644 | epHookOct EP | 37-40 | one note lost at the cut and put back, see below | 79 of 80 |
| w807:003 | 577 of 725 | vibAns VIBES | 45-46 | chord closed, bar full | 79 of 80 |
| w841:004 | 353 of 645 | tptHalf TPT | 43-46 | bar full, same as the third row | 79 of 80 |
| w874:002 | 184 of 621 | hookA2 (copy) | 11-14 | cut in a comment, see below | 67 of 80 |
| w946:003 | 230 of 646 | vibHook VIBES | 33-36 | octaves as in the next row, bars full | 74 of 80 |
| w962:003 | 527 of 564 | song plan | SECTION Groove Turned Around from bar 41 | "bass" + "T"; bars 1 to 8 covered, as in the plan | 80 of 80 |
| w1069:004 | 483 of 559 | song plan | SECTION Verse 2 from bar 29 | the list has all lanes the plan names | 80 of 80 |
| w1140:003 | 183 of 641 | beatB KIT | 25-28 | open-hat row full (48 steps) | 79 of 80 |
| w1157:003 | 570 of 691 | fillS5 SNARE | 72-72 | note complete, positions rise | 74 of 80 |
| w1244:002 | 48 of 613 | bassA SYNB | 3-14 | bars 1 to 4 in order, note complete | 79 of 80 |
| w1350:002 | 255 of 505 | snareTalk SNARE | 31-34 | steps 1 3 6 12 13, as the comment says | 64 of 80 |
| w1371:003 | 324 of 672 | fxIn FX | 56-56 | cut in a heading ("KIC" + "K") | 75 of 80 |
| w1388:002 | 526 of 678 | soloTenor SOLO | 43-50 | 8 bars full | 79 of 80 |
| w1439:003 | 302 of 524 | epLH EP | 45-52 | 2 bars, 3 strokes and 3 chords | 78 of 80 |
| w1456:003 | 225 of 612 | handsA CONGA | 25-32 | row full, as the two other conga rows | 80 of 80 |
| w1490:002 | 465 of 535 | song plan | SECTION Verse 1 from bar 5 | "9" + "-12 bB"; bars 1 to 12 covered | 78 of 80 |
| w1550:004 | 60 of 679 | gtrV GTR | 1-4 | 5 strokes, 5 chords | 74 of 80 |
| w1617:003 | 427 of 621 | fillEleven KIT | 64-64 | row full, 16 steps | 77 of 80 |
| w1672:002 | 315 of 658 | bassT BASS | 43-44 | note complete, bars 1 and 2 | 74 of 80 |
| w1775:003 | 200 of 701 | fill3 SNARE | 44-44 | "B" + "AR 1"; one bar | 78 of 80 |
| w1847:002 | 439 of 896 | snrB1 SNARE | 55-58 | "sidest" + "ick"; bars 1 and 2 | 72 of 80 |
| w1865:002 | 297 of 566 | bassS BASS | 35-42 | eight rows for eight bars, as the comment lists them | 79 of 80 |
| w1919:003 | 43 of 637 | sA SNARE | 3-3 | note complete, bars 1 and 2 | 73 of 80 |
| w1960:003 | 29 of 772 | kA KICK | 3-14 | cut between heading and first part | 80 of 80 |
| w2005:002 | 458 of 668 | epSoar EP | 51-54 | bar full, 4 rows | 78 of 80 |
| w2063:001 | 452 of 792 | bassD BASS | 29-32 | "BAR 3" stands twice, see below | 80 of 80 |
| w331:003 | 396 of 649 | bLad BONE | 69-72 | "B" + "ONE"; same rhythm as trumpet and sax | 79 of 80 |
| w363:003 | 463 of 611 | kickClimb KICK | 47-50 | bars 1 to 4 in order | 77 of 80 |
| w510:003 | 149 of 597 | bassD BASS | 49-56 | bars 1 to 8 in order, note complete | 70 of 80 |
| w526:002 | 227 of 693 | padL SYNPAD | 25-28 | swell and 4 rows for 4 bars | 79 of 80 |
| w627:003 | 113 of 543 | hookV VIBES | 11-14 | bar full, same start as the row above | 79 of 80 |
| w659:002 | 88 of 566 | hookA TPT | 9-12 | stray bar mark, see below | 79 of 80 |
| w691:004 | 54 of 539 | bassA2x BASS | 19-20 | 13 strokes, 13 notes | 79 of 80 |
| w740:002 | 251 of 621 | tptV TPT | 25-28 | bars full | 80 of 80 |
| w858:003 | 382 of 799 | bassSb (copy) | 49-52 | note complete, positions rise | 71 of 80 |
| w874:003 | 241 of 640 | padB ORGAN | 19-22 | 4 bars full, swell also 4 bars | 79 of 80 |

## Scripts

In `newly-joined-songs-read/`: `load.py` (parts of an answer), `lint.py` (the counts), `view.py` and `real.py` (show a cut), `blind.py` (the 12 test cases, seed 84), `sens.py` (planted losses), `mid.py` (notes of a MIDI track). Start one with `python -X utf8 real.py w740:001`. They read `MidiGenesis-tmp/research-r/u751`; song text is not copied here.

## Plan, written before any cut was read

- Songs: the 60 in `MidiGenesis-tmp/research-r/u751/newly-joined.tsv`. Each came in two parts and was joined for the first time by build 751711186f.
- For every song the script takes the parts from `stream.jsonl` and the joined text, and shows the 12 lines before and after the cut. It also lists: beats per bar in the lines at the cut, patterns used but not defined or defined but never used, SECTION or header lines that stand twice, and lanes that neighbouring sections have and one section lacks. The verdict comes from reading, not from the script.
- Verdicts: whole; line or part missing; something doubled; cannot tell.
- Check of the method, done first and blind. The brief asks for 6 whole songs with one line removed and 6 untouched ones. If I read the songs first I would remember them, so the order is turned round: a fixed seed (84) picks 12 of the 60 songs and 6 of these lose one line within 12 lines of the cut, in a copy. I judge the 12 without the key, open the key, and only then read the true cuts of these 12. A song that turns out not to be whole itself is taken out of the count and named.
- The removed line is never empty and never a comment only; which kind of line it was is reported with each hit or miss.

## Second reading by the research lead (2026-12-23, 06:33 EST)

- I read the cuts of w1086:002, w526:002 and six more, drawn with seed 1223 (w2005:002, w1672:002, w962:003, w1244:002, w1439:003, w1140:003). All eight are whole.
- The two broken older joins did no harm: Music's filed charts of both already have the line break (`seam-read.mgchart`, `chart.mgchart`). Only the old `joined.txt` files are wrong.
