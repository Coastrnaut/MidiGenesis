# Research: MG-5018

## R1: Where the fault is

- Finding (read, src/workspace/plan_bridge.cpp): `DraftBundle::set` adds up the lengths of the texts; `DraftBundle::parse` compares the length of the
  whole stored text with the same 4 MiB. Even four drafts of 1 MiB in plain letters pass the first and fail the second, by the bundle's own names
  and brackets.
- Finding: `readDrafts` then gives an empty bundle with a reason, and the next checkpoint of the window stores that bundle as the newest one.

## R2: Measure or raise

- Decision: measure the stored form, limit unchanged.
- Rationale: an earlier version refuses to read more than 4 MiB. A higher limit would move the loss to whoever opens the song with that version.
- Alternatives considered: raise only the reading limit and keep adding up texts (this version would be right, earlier ones not); a shorter
  escape for line breaks (changes the format).

## R3: How to measure

- Decision: the project's JSON writer writes the changed draft once and its length is counted; the sum of the others is remembered.
- Rationale: the length can't differ from what is stored, because the same code writes both.
- Alternatives considered: counting the characters that get longer (a second copy of the writer's rule, which can go out of step).

## R4: What may change above the limit

- Decision: a change is taken when the stored form doesn't get longer.
- Rationale: with a plain limit, a person with an old bundle of 5 MiB could not even shorten a text.

## R5: How much must be readable

- Decision: six times 4 MiB, and 1 MiB for the names of the drafts.
- Rationale: the longest form of one byte is six bytes (a control character), and an earlier version took at most 4 MiB of text.
- Alternatives considered: no limit (a damaged or foreign text of any length would be read into memory).

## R6: Non-English letters

- Finding (read, src/core/json.cpp, `escapeString`): bytes from 0x20 on are written as they are, so such letters don't get longer. A test covers it.
