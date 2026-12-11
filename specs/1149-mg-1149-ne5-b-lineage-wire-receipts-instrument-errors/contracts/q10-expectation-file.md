# Contract: expectation file and planted swap file

`tests/oracles/ne5/q10/expected.tsv`, transcribed by hand from q10-cases-v2.md before any code (Principle V).

```text
# source q10-cases-v2.md sha256 fdf8cb3a5a8de0cf87eca7506318e5df2fbd14e90db223363e20ce2da8107263
kind	id	arm	q10	cause	flags	verdict	membership
song	Q10-B01	both	1	none	-	-	-
song	Q10-B02	both	0	model	route_configuration_defect	-	-
...
set	Q10-P01	-	-	-	-	no-go	-
sens	Q10-S01	-	-	-	-	-	excluded
```

- Tab-separated; `#` header line pins the source sha256; `check` refuses `ne5.expect.source_mismatch` when it differs.
- 45 `song` rows (B01-B13, R7-1a..R7-7b, X03-X06), 5 `set` rows (P01-P05), 4 `sens` rows (S01-S04). X01 is a
  cross-reference with no fixture; X02 is the planted swap file.
- Arm `both` cases are built once with arm `GEN` unless the construction needs P+ (R7-5c); `flags` are the
  data-model.md vocabulary, comma-separated, sorted, `-` when empty.
- Expected counts over the 45 song rows: none 9, model 19, instrument 15, ambiguous 2 (the case file's Counts section).

## Planted swap file (Q10-X02)

`tests/oracles/ne5/q10/planted/expected-x02-swap.tsv` equals `expected.tsv` except that the cause of Q10-R7-6d is
`model` and the cause of Q10-R7-3a is `instrument`. `check` against it must exit non-zero and print exactly 2
mismatches (R7-6d, R7-3a).
