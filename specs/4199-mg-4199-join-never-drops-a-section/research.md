# Research: MG-4199

## R1: hold, or keep both copies?

- **Decision**: hold when a `SECTION` line is among the lines that come again.
- **Rationale**: the same text can mean a form (Verse, Chorus, Verse, Chorus) or a mistake (the model wrote its last lines again). Removing
  loses music in the first case, keeping doubles it in the second. Only a person can tell.
- **Alternatives considered**: keep both copies (wrong when it is a mistake, and nobody would look); compare the lines after the repeat (they
  differ in both cases); count sections against a plan (a reply carries no plan).

## R2: how the fault was found

The damage test of MG-4182 cuts invented songs and joins them again. In its first run, 3 cuts at a line end without any damage gave a song
that was two sections short. MG-3912 FR-028 (b) had named section lines among the lines that "add no notes the second time".

## R3: the restart

- **Decision**: a last reply that begins with the first line of the whole answer and is a whole song is taken alone.
- **Rationale**: among the joined songs of f200, research found one where a removed line was a section line, g924 cell 2. There the model had
  started over, and the last reply was right. With the hold alone, this song would now be held for no gain.
- **Alternatives considered**: ask only for a `SONG` line at the start (that is the rule `last_alone` of MG-3912; here text stands before
  `SONG`, so it does not apply); accept a restart without `END OF SONG` (it may be cut short, so it is held).

## R4: the cut between CHART and SONG

A last reply that begins with `SONG` normally starts the song again. The damage test also cut between the `CHART` line and the `SONG` line,
and the `CHART` line was lost.

- **Decision**: when the earlier replies hold a `CHART` line and no `SONG` line, the cut is a cut like any other.
- **Alternatives considered**: ask for an earlier `SONG` line. That was tried first; research's replay of stored replies then joined comments
  to three whole songs that had been used alone before.

## R5: songs made before

Read on 2026-12-22, without writing: outside f200, 1,821 attempt records, 22 of them joined and 12 held, all in test runs; none has a section
line among its removed lines. In f200, research read the joined songs and found g924 cell 2 alone, which was joined rightly. So no song is known
that lost a section.
