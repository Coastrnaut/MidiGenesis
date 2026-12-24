# The 1,766 lines "outside": were they missing in the delivered MIDI? (R131, 23 December 2026)

**Yes, all but seven.** 1,759 of the 1,766 control lines that the simulation places outside their pattern left nothing in the
MIDI that was delivered: taking the line away gives the same file, byte for byte. Seven did sound; there the
simulation is wrong. In the other direction, 4 of the 1,610 lines "inside" were never played. So **1,763 of 3,376 control lines
(52.2%) had no effect, in the same 235 songs.** By the rule set before the count (at least 99%), the simulation is confirmed.
This is the MIDI of the old builder script, not of the program.

Plan, committed before any count: `emitted-loss-check-plan.md`. Scripts and rows: `C:/GIT/MidiGenesis-tmp/research-r/R131/`.

## Where the simulation and the MIDI disagree

| What | Lines | Why |
|---|---|---|
| Outside, but sounded: `industrial-189`, lines 695 and 696 | 2 | Three note lines above them were refused by the builder (`S` is not allowed on a guitar lane). The pattern stayed one bar long, so the lines fell into its first bar. The simulation counted the refused lines. |
| Outside, but sounded: `industrial-152`, lines 52, 53, 61, 62, 64 | 5 | The pattern holds only control lines, no notes. The builder gives it one bar, the simulation none. |
| Inside, but silent: `industrial-152`, lines 49, 50, 58, 59 | 4 | They stand in bars 2 and 3 of patterns of which only bar 1 is played. |
| Inside, sounded only in part | 18 | 13 bends and 5 dips: a slide mark on the same note (13) or a fall mark on it (5) bends the same track at the same time and overwrites a part. 35% to 78% of their points are in the file. |

## The count

"Nothing" = the song built without this line is the same file. Lines are the first replies' own.

| Songs | Outside | left nothing | sounded | Inside | sounded | in part | never played |
|---|---|---|---|---|---|---|---|
| Funk (200) | 150 | 150 | 0 | 252 | 252 | 0 | 0 |
| Industrial, one MIDI (96) | 906 | 899 | 7 | 781 | 767 | 10 | 4 |
| Industrial, bends rebuilt (70), today's MIDI | 531 | 531 | 0 | 474 | 467 | 7 | 0 |
| Joined from two answers (17) | 157 | 157 | 0 | 95 | 94 | 1 | 0 |
| 035, 102, 148: built text differs from the reply (3) | 22 | 22 | 0 | 8 | 8 | 0 | 0 |
| **All (386)** | **1,766** | **1,759** | **7** | **1,610** | **1,588** | **18** | **4** |

- **First MIDI of the 77 songs whose bends were rebuilt:** the older builder version gives it byte for byte. Its 603 outside lines left nothing, its 511 inside lines are there in full. So the rebuild did not cause the loss.
- **035, 102, 148:** joining and repair changed other lines; their control lines and the simulation's verdicts are the same in reply and built text.
- **By kind, outside:** 963 loudness ramps, 304 bends, 204 dips, 295 controller changes. 1,748 stand after the last bar of their pattern, 11 after the end of their bar, 7 are the errors above.
- **Reported at the time?** None of the 1,766 lines is named in the builder's remarks.
- **The 46 lines the simulation did not cover** all stand in copied patterns: 38 changed the file, 8 left nothing.

## Why this can be believed

- **Text and MIDI belong together.** 383 of 386 built texts equal the reply apart from line ends. The builder of that time, run again, gives the delivered MIDI byte for byte for 386 of 386.
- **The same count.** The simulation's own function, told only to note line numbers, gives 3,376 and 1,766 again, equal in all 386 songs.
- **Reading alone**, with an own MIDI reader and no builder: 1,706 outside lines are nowhere on their track, at any time; 7 are there; for 53 the same figure is there but belongs to another line that is played. Reading alone would therefore give 96.6%; the test by taking away decides the 53.
- **Nothing is left over.** Each of the 169,229 controller and bend events in the 386 files is explained by a played line, by `PUMP` or by a note mark. (A single bend point of a slide or fall could hide a stray one; a whole line could not.)
- **It finds what is there.** Of 1,606 inside lines that are played, 1,588 were found in full (98.9%; the plan asked for 90%).
- **Planted songs:** 12 of 12 as expected (three builder versions, four kinds: inside, after the last bar, after the end of the bar, brought inside by a copy).
- **Planted changes:** events of 100 outside lines put in: 100 noticed. Events of 100 inside lines taken out: none was still found at its place.
- Run twice: equal hashes (`lines.tsv` 94ded463…, `songs.tsv` 31b00994…). 24 lines read by hand, 12 from each group, seed 131 (`byhand.txt`): no disagreement.

## What did not go as planned

- The reader was changed after the first count, because of song 189 (refused `S` lines) and for note marks on lanes that take their notes from another lane. The test by taking away had shown the seven lines before that. The first rows are kept in `try1/`.
- The plan wanted "absent" for all 100 lines taken out. The verdict was "absent" for 52 and "cannot tell" for 45 (another line has the same numbers). Three were called "present": bends from 0 to 0, which look like the rest position of any other bend. For such lines only the second method counts.
- The second method uses the old builder and is not independent of it. I had read its source before writing the reader.
- Not checked: songs 001 to 014, the program's own export, what the model meant, whether a missing ramp can be heard. The paper's Appendix A says the program's export of these songs has the same events; I did not repeat that.

## What the paper may now say

The loss is no longer only simulated: matched line by line to the delivered MIDI, 1,763 of 3,376 control lines had no effect, and
nothing reported them. It stays a statement about the old dialect with the old builder script, one model, and written lines, not intentions.

Replacements for `docs/lab/paper/mgchart-manuscript.md` (⏎ = line break; each OLD stands there once, and the number of line breaks is kept).
The review of today (R129) has other new texts for lines 33, 85 and 1000; where both are wanted, its wording "by a simulation" is no longer needed.

- L85 OLD `measurably did not: under a simulation of its expansion, 1,766 of 3,376 control lines in 235 of 386 first-reply⏎   charts fall outside any scope where they could take effect, and nothing reported them` NEW `with its first checker, did not: 1,763 of 3,376 control lines in 235 of 386 first-reply⏎   charts left nothing in the delivered MIDI (section 5.3), and nothing reported them`
- L877 OLD `It is still a simulation: we have not matched each line to the emitted MIDI.` NEW `It is a simulation; section 5.3 matches each line to the delivered MIDI.`
- L906 OLD `The figure is not "1,766 confirmed emissions lost", nor "1,766 failures of intent".` NEW `The figure is not "1,766 failures of intent"; how many lines left nothing in the MIDI is counted in section 5.3.`
- L928 OLD `Two further steps would strengthen the legacy measurement without any model call.` NEW `Two steps strengthen the legacy measurement without any model call. The first is done, the second is open.`
- L930 OLD `The 400's delivered MIDI exists. Research's independent decoder can test, for⏎  each simulated-outside line, whether a matching event appears in its lane and range. This would be reported in two⏎  rows: absent in the harness-built MIDI, and absent in the product port's export. The 92 bend rebuilds stay in their⏎  own row until their pre-fix MIDI is pinned.` NEW `Each line was taken out of its text and the song built again with the builder of⏎  that time, which reproduces all 386 delivered files byte for byte. Of the 1,766 lines simulated outside, 1,759 left nothing and 7 sounded; of the 1,610⏎  inside, 4 were never played and 18 sounded only in part. So 1,763 of 3,376 lines (52.2%) had no effect, in the same 235 charts. A separate MIDI reader agrees⏎  wherever it can decide (all but 53 lines), and the first MIDI of the rebuilt bends gives the same result (`research-review-audit/emitted-loss-check.md`).`
- L1000 OLD `The legacy dialect measurably did not: 1,766 of 3,376 control lines in⏎235 of 386 first-reply charts fell outside scope under simulation, unreported, while under the same simulation none of⏎the 2,184` NEW `The legacy dialect with its first checker did not: 1,763 of 3,376 control lines in⏎235 of 386 first-reply charts left nothing in the delivered MIDI, unreported, while under a simulation that agrees with the MIDI in all but 11 of these lines none of⏎the 2,184`
- L1101 OLD `The legacy loss is simulated, not matched to emitted events.` NEW `The legacy loss is matched to the MIDI of the old builder script, not to the program's own export.`
- L1222 OLD `**Simulated, not emitted.** The legacy loss is a simulation of the expansion until the oracle matches it to MIDI.` NEW `**The old builder, not the program.** The legacy loss is counted in the MIDI of the builder script of that time.`
- L1252 OLD `via research-r/r5codex/answers.md | defensible (simulation) |⏎| 0 of 2,184` NEW `via research-r/r5codex/answers.md | simulation; in the delivered MIDI 1,763 without effect (emitted-loss-check.md) |⏎| 0 of 2,184`

The abstract (L33) may keep its sentence about the simulation, or say: `1,763 of 3,376 control lines, in 235 charts, left nothing in the delivered MIDI`.
