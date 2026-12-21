# Contract: `studio song lineage --track N --bars FROM-TO --notes`

The answer is the MG-3048 record plus:

```json
"note_origins": [
  {"note": 2, "start": 0, "bar": 1, "pitch": 43, "version": "rev_..", "author": "user", "candidate": "rev_..",
   "candidate_hash": "..", "accepted_in": "rev_..", "changed_since": false, "unknown": ""}
]
```

One entry per note of the phrase, by start, then pitch. `candidate`, `candidate_hash` and `accepted_in` are "" for a note that was not
accepted from a candidate. Without `--notes` the key is absent.

# Contract: preview of a partial acceptance

- `held`: changed notes in the selected tracks that sound across the first or last bar line of the selection; `taken` when they start
  inside it. The summary names those that are not taken.
- Problem `held_note`: a taken note sounds together with another note of the same pitch and track, and neither song nor candidate has
  that pair. Accepting is refused with `cand.partial.unsafe`.
