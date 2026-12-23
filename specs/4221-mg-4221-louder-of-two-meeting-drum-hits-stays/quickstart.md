# Quickstart: see the note and the line

Needs a Release build of this branch. Charts: `tests/fixtures/chart_hits` (made up).

1. **The note.** `midigenesis_ws studio chart check tests/fixtures/chart_hits/funk.loud_first.mgchart --dialect funk --json`
   gives `accepted: true`, rules `mgchart-check/16` and one `chart.note.louder_hit_lost` for lines 7 and 9 with three steps (SEED 1
   keeps the loud hit only at bar 2 step 13).
2. **The line.** Copy the chart, write `HITS louder` below `SEED 1`, export it with
   `midigenesis midi-export COPY --dialect funk --out x.mid`: four snare hits near 120. The check of the copy has no such note.
3. **Unchanged without the line.** `ctest -R "^(core\.chart_lossless$|core\.unspecified_order$|core\.chart_louder_hit_|core\.chart_rules_versions_|cli\.chart_louder_hit|cli\.chart_early_note_bytes|core\.chart_marks_)"`.
4. **The archive** (outside the repository): `midigenesis_ws studio chart check-corpus` with the program before and after this feature over the
   same lists; `accepted`, errors and warnings of each row must be equal. Keep only the counts.
