# Contract: the grid of a reference in `score.screen`

- Input: `references[].ppq`, optional, "ticks per quarter note of start and duration; 480 is assumed when left out".
- Output: `screen.sources[].ppq` and `screen.sources[].ppq_source`.
- Refusal: `screen.ppq`, "source '<label>': ppq must be 1 to 32767", or "source '<label>': ppq 960 differs from the 480 of its song".
- A call without the field gives today's report plus the two keys.
- `studio screen` writes the same report, so its sources carry the two keys too, with `song`.
