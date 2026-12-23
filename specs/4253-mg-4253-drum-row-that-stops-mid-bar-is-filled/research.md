# Research: MG-4253

All measurements: build 9ad061f557 (before this feature), made-up songs, both dialects.

## R1: What does the reader do with such a row today?

- Finding: the hits are kept, and the pattern gets the bars the row reaches. Only the finding is an error. With `--legacy-reader`, which
  goes on after errors, rows of 36 and 33 steps (4/4) and of 46 steps (7/8) give the same MIDI as the rows filled with dots.
- One exception: 33 steps of half a sixteenth, the last one a rest. The row counted one bar and the filled row counts two, so the MIDI differed.
- Decision: keep the reading, count the bars from the unrounded length, and change the finding.

## R2: A rounded step size

- Finding: with `unit=1.3333` a row of 24 steps is 0.0008 sixteenths short of two bars and is refused today, because only the part over
  a whole bar is compared. With `unit=4/3` the same row is accepted.
- Decision: rows that are accepted today stay untouched. For the others the bar length is rounded to a whole number of steps when it is
  within 0.05 of one, and the row is counted in steps. Without this the row would get a wrong warning.

## R3: Error, warning or remark?

- Decision: a warning, with the code of today's error. `--strict-warnings` then works without a change, and people who search for the
  code find it. A new code would name the same finding twice.

## R4: The version of the check's rules

- Finding: the record of each attempt holds the version, and the re-proof compares it. A new version for all charts would make every
  archived song differ. The rules file says that a changed severity needs a new version.
- Decision: the new version is named only for a chart with a filled row. For all other charts both rule sets say the same.
- Alternative: leave the comparison of the version out of the re-proof. Rejected, because a proof should compare every field.

## R5: Who relied on the refusal?

- Joins (MG-3912, MG-4182): the error is evidence that text was lost at a seam. They keep the old reading, and with it the exact reason.
- Re-proof: see R4. The version in the archived record tells which reading made it.
- Steps and harness re-exports of a re-proof keep the new reading: they compare a MIDI file with its chart, and the MIDI of such a row is
  the same under both readings. A chart that could not be exported before is then confirmed, not refused.
- Charts edited by hand or by an AI: the check for new problems counts problems of any severity, so an edit that makes a row uneven is
  still refused there.
- The song sheet format of the import already accepts such a row with a remark.
