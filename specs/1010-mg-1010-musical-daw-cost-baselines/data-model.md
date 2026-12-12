# Data model: MG-1010

## Case table `mg.musical_cases/1` (cases.tsv)
`case	preset	tempo	key` — case unique (duplicate → exit 2); tempo > 0; key `NOTE:mode`, mode from the eight
supported modes (else exit 2).

## Musical baseline record `mg.musical_baseline/1` (musical_baseline.tsv)
Lines: `# schema mg.musical_baseline/1`, `# build <version json>`, `# binary_sha256 <hex>`,
`# listener_scope not auditioned (no listening in this baseline)`, header, one row per case (case order of the table):
`case preset requested_tempo requested_key measured_tempo tempo_changes tempo_deviation_pct pitched_notes drum_notes
in_scale_fraction out_of_scale status`.
- measured_tempo: `%.3f` or `default (no tempo event)` (deviation then computed against 120).
- in_scale_fraction: `%.3f` or `n/a` when pitched_notes = 0.
- status: `measured` | `failed (<why>)`.
No score, rank or grade column.

## Status record `mg.f06b_status/1` (status.tsv)
`acceptance	status	detail	needs_review` — AC04 measured / AC05 not evaluated / AC06 not evaluated; needs_review
`yes` for every row (Q-R8-2 sign-off later).
