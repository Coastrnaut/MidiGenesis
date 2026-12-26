# Research: MG-5009

## Where the word is made

`src/analysis/originality_screen.cpp` writes the outcome in one line: no references gives `not_screened`, a hit gives `hit`, everything else
"clear". Whether a rule could run on the pair isn't asked. The three modes all give "clear" for a drums-only song, a drums-only reference
and a line of six eighth notes against itself.

## When can a pair be compared?

- **Decision**: a pair counts as compared when at least one rule that can decide a hit in the mode fits a line on each side.
- **Rationale**: "clear" says that a copy would have been found. If no rule fits, not even the song against itself is found.
- **Alternatives**: a fixed number of notes for all modes (wrong for All tracks together, which needs 8 beats and 3 pitches); the share of
  the song that was compared (a new number that nobody has checked).

| Mode | Rule | Song | Reference |
|---|---|---|---|
| Top line | overlap of 6-grams | 7 notes in one line | 7 notes in one line |
| Top line | equal run | 6 notes over 8 beats | 6 notes over 8 beats |
| Every voice | as Top line; steps need 8 notes and shape 7 in one voice, whose track then has a top line of 7 | the same | the same |
| All tracks together | matched passage | 8 notes, 3 pitches | 8 notes, 8 beats, 3 pitches |

The beats of a passage in All tracks together are measured in the reference, so the song's own tempo grid doesn't matter there.

## A report with a list only when it has an entry

- **Decision**: the key `left_out` is absent when every reference was compared.
- **Rationale**: ordinary reports keep their bytes, and stored hashes of them stay valid.
- **Alternatives**: always an empty list (changes every report).

## Readers

| Reader | Today | Change |
|---|---|---|
| window | any word but hit and clear is "not screened" | two sentences, list of references |
| `studio screen` | published list: hit, clear | five words, `left_out` described |
| assistant tool `score.screen` | its result check allows hit and clear only, so a new word would be refused | five words; the description's sentence waits for the owner |
| bundle export | passes the report on | none |
| comparison of detectors | any other word is "unknown" with a reason | none, tested |
| search for varied songs | passes the word on | none, tested through the report |
| album pair reference | passes the word on | none; the album's own verdict is MG-4006 |
| E32 | everything but "clear" is a found copy; a pair without values scores 0.0 | only a hit counts; such a pair stays in and is counted apart |

## E32 and old records

- **Decision** (ruling 401): "hit" counts as found, the four other words as not found; an unknown word stops the analysis. The planted records of an old
  simulator hold the word "flagged"; it still counts as found, so those records aren't rewritten. Pairs that could not be compared are counted apart.
- **Rationale**: the registered rules of E32 allow no exclusion by a value, and its recall is taken over all planted copies.
- **Alternatives considered**: leave such a pair out: rejected, both recalls could then only rise, and a type whose copies are all left out would vanish.
- **Limit**: a stored run in which some pair has no value at all would give another result when analysed again. Whether one exists wasn't checked.
  Therefore recorded runs aren't counted again (FR-011): they are checked with the version that recorded them, and only new runs use the new count.
