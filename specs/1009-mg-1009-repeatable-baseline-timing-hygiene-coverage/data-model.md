# Data model: MG-1009

## Baseline record `mg.repeatable_baseline/1` (TSV)

```
# schema mg.repeatable_baseline/1
# build <version JSON line>
# binary_sha256 <hex>
case	preset	seed	file_sha256_1	file_sha256_2	event_sha256_1	event_sha256_2	status
```

- `status`: `match` (both pairs equal), `mismatch` (a pair differs), `failed (<why>)` (generation failed, no file,
  unreadable by the oracle). Rows sorted by case.
- Compare output (`compare.tsv`, `# schema mg.repeatable_compare/1`): `case	field	a	b	status`, or one line
  `different build: not compared` and exit 1.

## Timing manifest (input, MG-1008 `mg.timing_sample/1`)

Required: `schema`, `label`, `preset`, `configuration`, `jobs`, `host_id`, `comparable`, `not_comparable_reasons`,
`test_set` (null or {count, sha256}), `samples[]` with `step`, `kind`, `seconds` (number or null), `exit_code` (number
or null), `stale` (bool or null).

## Timing outputs

- `summary.tsv` (`# schema mg.timing_summary/1`): `side	host_id	preset	configuration	jobs	kind	step	count	median	min	max	raw`
  (`side` = `all`, `baseline` or `candidate`; raw values `;`-joined, input order; empty median when count 0). Sorted
  by side, then the key.
- `excluded.tsv` (`# schema mg.timing_excluded/1`): `side	label	step	reason`.
- `compare.tsv` (`# schema mg.timing_compare/1`): `host_id	preset	configuration	jobs	kind	step	baseline_median	candidate_median	ratio	flag`
  or a refusal `refused	<field>	<baseline value>	<candidate value>`.

## Coverage inputs

- Catalog `mg.capability_catalog/1` (MG-1007): uses `name`, `config`, `platform`, `capability`, `critical`.
- JUnit XML from `ctest --output-junit`.
- Mutation map `mg.mutation_map/1`: `group	killers	note`.

## Coverage outputs

- `denominator.tsv` (`# schema mg.coverage_denominator/1`): `scope	registered	executed	passed	failed	skipped	not_run`;
  scope = capability name, `CRITICAL`, `TOTAL`. Invariant: registered = passed + failed + skipped + not_run.
- `tests.tsv`: `name	capability	critical	outcome` for every catalog row of the selected config/platform.
- `mutation.tsv`: `group	killers	status	detail`.
- `summary.txt`: counts, not-run and non-passing critical names, defects, the F24 deferral line.
