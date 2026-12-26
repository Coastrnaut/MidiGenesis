# Research: MG-4577

## R1. What each finding says today (by reading at 59a1d5d98b)

| Finding | Place today | New |
|---|---|---|
| silence | time of the first | bars |
| copied_bars, equal_chorus | none | longest run |
| clashes | up to 6 times with lanes | bars with lanes, total |
| machine_off | first time | bars with lane |
| range | first time for each lane | bars with lane |
| stuck_note | time of the longest | bars with lane |
| three_hands | none | bars |
| unreadable, warnings | text with line | chart lines |
| length, few_lanes, own_parts, track_layout, no_end, flat_loudness | none | whole song |
| read-back stuck_notes, keyswitches, kick_bass_lock | none | bars |
| read-back swing, ghost gap, hat spread, chop lengths, horn stabs | none | whole song, with lanes |
| read-back "not measured", "not applicable" | none | no place |

## R2. In the sentence or beside it?

- **Decision**: beside it. **Rationale**: the judge is a port of an older one; its tests compare sentences, and records store them.
- **Alternative**: rewrite the sentences under a new rule name `mg.factory.judge/2`. Cleaner to read, but every reader and stored comparison moves.

## R3. Which run of copied bars?

- **Decision**: the longest. **Rationale**: one hint that shows the pattern; the total is given. **Alternative**: all copied bars; often half the song.

## R4. Proving old songs again (after the second reading, by reading at 59a1d5d98b)

- `factory reprove` makes the record anew and compares every field; one more field gives `reprove.decision_differs`. **Decision**: a mark in the record.
  **Alternative**: ignore the new fields in the comparison; then a wrong place would never be found.

## R5. The longest run

- By research's script: with the model A B A C D B A E and the first equal bar, the run has 2 bars in place of 8. **Decision**: a fixed distance.
  **Alternative**: allow overlap; a loop of one bar would then "repeat itself" from bar 2 on, which tells nobody anything.

## R6. Texts for an AI

- Research read the factory's prompts, briefs, cells, notes and review scripts and found no judge sentence in them. Open: studio windows, MCP tools and the
  rest of `src/ai`. **Decision**: a requirement with a test, and T001 stays.
