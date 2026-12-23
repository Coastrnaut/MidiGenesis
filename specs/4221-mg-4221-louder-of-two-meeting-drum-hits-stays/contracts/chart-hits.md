# Contract: `HITS louder`, the note and the rules versions

## The header line

- Form: `HITS louder`. Both dialects, chart version 1, 2 and 3. Before the first `PAT` or `SECTION` line.
- Effect: see [data-model.md](../data-model.md), "Which stays". Nothing else in the MIDI changes.
- `HITS` with another word or none: `chart.syntax.option` (error), "unknown option 'softer' on the HITS line (known: louder)".
- After the first `PAT` or `SECTION`: an unknown line there, as before.
- Twice: counts once.
- No song sheet, request text, help text or note tells anyone to write it before the owner has approved a text. The format reference
  (docs/mgl/chart.md) describes it, because it describes everything the reader reads.

## The note

- Code `chart.note.louder_hit_lost`, severity `note`, phase `check`, line = the first louder lost line. Last in the list.
- Message, a pattern hit stays:
  `lane SNARE, snare: the hit of line 7 is not in the MIDI because the softer hit of line 9 at the same place stays, at 3 step(s): section
  "Verse" bar 1 step 5 (120 lost, 40 stays), bar 1 step 13 (120 lost, 40 stays), bar 2 step 5 (120 lost, 40 stays). The small random timing
  shift of SEED decides which one stays. To keep the louder one, leave the softer one out there.`
- Message, a TAKE note stays: `... because the softer TAKE note of line 11 at the same place stays, at ...` and the last two sentences are
  `A TAKE note always stays.`
- Several louder lines: `the hits of lines 7 and 8 are not in the MIDI`; the lost loudness values are joined with `and`.
- Bars and steps count from 1 inside the section; a step is a sixteenth of the bar, of the louder lost hit's written step.
- One note per lane, drum, lost lines and staying line; every step is listed.
- Never in `midi-export`, `chart lint` or the CHART.
- `studio chart check-corpus` counts it for a CHART 1 chart in `marks_notes`, not in `raw_notes` or `source_notes`.

## Rules versions

| | chart version 1 | 2 | 3 |
|---|---|---|---|
| before MG-4187 | /3 | /4 | /6 |
| before MG-4187, a filled drum row | /7 | /8 | /9 |
| MG-4187 | /10 | /11 | /12 |
| MG-4187, a filled drum row | /13 | /14 | /15 |
| MG-4221 | /16 | /17 | /18 |
| MG-4221, a filled drum row | /19 | /20 | /21 |

A check made now names a version of the last two rows. `factory reprove` proves a record by the version it names and refuses an id
that is not in the table by name.
