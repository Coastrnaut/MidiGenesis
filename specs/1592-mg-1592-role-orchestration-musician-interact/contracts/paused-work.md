# Contract: paused work (MG-1592)

- `isPausedReason(reason)` is true for `budget` and `cancelled`.
- `pausedParts(report)`, `failedParts(report)`: disjoint, together all missing parts.
- `songOutcomeSentence`: `The song is paused: the budget is used up. 12 bar ranges are not written yet; what was
  written is kept. To finish it, compose again with a higher limit.` It never contains "failed" when no part failed. No
  resume is promised.
- `songOutcomeDetails(report)`: the lines `missing: ...`, `paused: ...`, `empty: ...` and `section: ...` that `compose`
  and `song.compose_draft` show below the sentence.
- Report JSON (additive): `outcome` may be `paused`; `sections`
  `[{"label","from_bar","to_bar","planned","written","paused","failed","empty","draft_branch"}]`.
- `sectionLines(report)`: `Verse (bars 17-48): 20 of 28 ranges written, 8 paused; draft parallel/batch-5`.
- `sectionsWithChanges(score, proposals)` -> sections with staged changes, song order, whole song last.
- `AiSongFlow::generationEndText`: says `paused` for the step limit and for a cancelled run, `failed` for a failure, then
  the roles not run and `Sections with changes waiting: verse (bars 9-24): 2.`
- `songOutcomeText(report)`: all that `midigenesis_ws compose` prints before the "composed" line. After a time stop: `time limit: ...`, `complete sections: ...`,
  `remaining parts (N):` and its list, then the same sentence and details as for any song that is not complete. `song.compose_draft` has no time limit; its note
  is made of the same sentence and details.
