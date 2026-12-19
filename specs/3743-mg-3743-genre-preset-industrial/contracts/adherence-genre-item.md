# Contract: unmatched genre item (midigenesis.adherence/1, prompt.items)

Added only when the prompt names a listed genre word and no preset matched:

```json
{"constraint": "genre", "requested": "punk (no preset)", "actual": "progressive_trance (default)", "hard": false,
 "satisfied": false, "reason": "no preset matches \"punk\"; the default preset progressive_trance was used; did you mean rock?"}
```

Every other item keeps its five keys; `reason` never appears elsewhere. Fallback notice of `generate --prompt`:
`notice: no genre word in the prompt matched a preset; using the default preset progressive_trance (see: midigenesis
aliases); "punk" names no preset (did you mean rock?)`.
