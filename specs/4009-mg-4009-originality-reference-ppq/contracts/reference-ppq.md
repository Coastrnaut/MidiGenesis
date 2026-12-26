# Contract: the grid of a reference in `score.screen`

- Input: `references[].ppq`, optional. Its text for an AI, "ticks per quarter note of start and duration; 480 is assumed when left
  out", is on the branch `feat/mg-5009-wording` and waits for the owner; the field doesn't join without it.
- Output: `screen.sources[].ppq` and `screen.sources[].ppq_source`.
- Refusal: `screen.ppq`, "source '<label>': ppq must be 1 to 32767", or "source '<label>': ppq 960 differs from the 480 of its song".
- A call without the field gives today's report plus the two keys.
- The refusal comes before anything is built or screened.
- `ppq_source` is `stated` or `assumed` for every reference of this tool, `song` for one that was read from a song file.
- Album report: `screen.hit_tracks` names tracks that hit by overlap or by the exact run.
- `studio screen` writes the same report, so its sources carry the two keys too, with `song`.
