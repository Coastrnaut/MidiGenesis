# Contract: binding

```
accept.py CONTRACT --bin-dir DIR --out DIR [--coverage RECEIPT] [--trace FILE] [--build-id TEXT]
          [--credit-label LABEL] [--drop-sha SHA]
midigenesis factory binding-check BINDING --chart FILE --midi FILE [--rules-stamp STAMP] [--constants-sha256 HEX]
          [--coverage RECEIPT] [--require-coverage] [--verdict FILE] [--json]
```

binding-check: exit 0 bound (prints `bound <label>`), 5 refused (`binding.schema`, `binding.chart_mismatch`,
`binding.midi_mismatch`, `binding.verdict_mismatch`, `binding.not_strict`, `binding.stamp_mismatch`,
`binding.constants_changed`, `binding.receipt_missing`, `binding.receipt_mismatch`, `binding.label_invalid`), 2 usage, 3 a
file that cannot be read. Checks run in this order: schema, label, chart, midi, verdict, strict, stamp, constants, coverage.
