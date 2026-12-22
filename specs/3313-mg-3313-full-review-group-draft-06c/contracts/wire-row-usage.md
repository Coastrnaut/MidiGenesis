# Contract: `usage` object of a `wire.jsonl` row (MG-3313)

| Case | reported | input_tokens | output_tokens |
|------|----------|--------------|---------------|
| provider reported n, m | true | n | m |
| provider reported 0, 0 | true | 0 | 0 |
| provider reported nothing | false | null | null |

Other files: byte-equal between a reported and an unreported run, except `wire.jsonl` and `manifest.json`.

Oracle (test `core.fullsong_records`): every row satisfies "reported false ⇔ both counts null"; a row with
`reported:false` and a number, or with no `reported` key and 0 for a request known to be unreported, is refused.
