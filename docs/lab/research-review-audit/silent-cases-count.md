# How often does the export leave something out without a word?

Research lead, 2026-12-23, 02:16 EST. Five cases were found by reading the code (`mgchart-paper-code-statements.md`, S3 and S5 to S8). Here each was tried with a made-up chart, and
its number in the real songs was counted.

**Program:** 1996e5c352. The five files that read and write charts are the same there, on main 86b04d6225 and on the gated commit 5a4c65af3e.
**Songs:** all recorded answers in `MidiGenesis-tmp/f200`: 824 attempts, 819 with an answer, 700 of them a readable song (the joined text where there is one).

| Case | Made-up chart: with the fault, against without | Said something? | Real songs |
|---|---|---|---|
| Text after END OF SONG | a second part with a pattern and a section: not one note of it | no | 0 of 819 answers, also between the parts of a joined one |
| A layer whose lane already plays in the section | 9 notes instead of 16 | no | **5 songs, 8 sections, 214 source notes without their doubled voice** |
| A note moved out of 0 to 127 | by `up=60`: 7 notes instead of 8; in a layer: 14 instead of 16 | no | 0 (95,500 uses of a pattern and 2,304 derived or layer lines read) |
| A bend of more than two half steps | asked for 3, written 2 | no | 0 of 394 bends |
| A control in a pattern bar that no use plays | the bend is missing | no | 0 of 3,481 control lines |

**The layer case matters.** The author writes, for example, `LAYER SAX from TPT steps=-2 in "Peak"` to double the trumpet and also places a short saxophone stab in that section. The stab
cancels the whole layer. In song f200-042 this happens to the saxophone in both peaks and to the trombone in the second: 7 notes play where 29 more were asked for. The other songs are
f200-049, 053 and 055 and w1687 (cell 1). The rule is written in `docs/mgl/chart.md` ("skipped in a section where pattern uses already placed notes"), but the author gets no message. 124 of the 700 songs use layers.

## How it was counted

The scripts are in `silent-cases/`. They read the text by the rules of `docs/mgl/chart.md`; each was first tried on made-up songs with and without the fault. For the layer case the notes were counted
in the program's own list of written notes (`--occurrences`), by section and track.

## Limits

- The number 214 counts the source notes. A few may be too short for a layer's own limits; none of the eight lines has such a limit.
- For the control case, the number of bars in a pattern is worked out from the text. 90 control lines stand after the last notes; for those the program gives a warning.
- A doubled voice that is missing is a fact about the text and the MIDI. Nobody has listened to say whether it is heard.
- The 400 older songs are not in this count.
- Not counted here: two hits on one pitch (MG-4221) and `mute KIT` (MG-4222).
