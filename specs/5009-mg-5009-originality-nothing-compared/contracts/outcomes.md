# Contract: outcomes of the originality screen (MG-5009)

Adds to `midigenesis.originality_screen/1`; the schema name stays, because every report that could be written before and was true keeps its bytes.

- `outcome`: `hit`, `clear`, `not_all_compared`, `not_compared`, `not_screened` (see [data-model.md](../data-model.md)).
- `left_out`: `[{source, reason, text}]`, absent when every reference was compared.

Example, a song against a melody and a drums-only reference, no hit:

```json
"left_out": [{"reason": "reference_no_pitched_notes", "source": "drum loop", "text": "the reference has no pitched notes to compare"}],
"outcome": "not_all_compared"
```

`studio screen` gives the word in `result.outcome` with exit 0 for all five. `score.screen` gives the same report in `screen`.

E32: a pair counts as found by the screen when `a_vs_b` or `b_vs_a` is `hit`; the four other words count as not found, and an unknown word stops the analysis
(`entry.validation.unknown_outcome`). `secondary.pairs_not_compared` `{guard: {planted, negative}, screen: {planted, negative}}` is written only when a pair could
not be compared. No pair is left out for a missing value.
