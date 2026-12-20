# Data model: MG-1010

## Case table `mg.musical_cases/2` (cases.tsv; `/1` with the first four columns stays accepted)
`case	preset	tempo	key	meter	form` — meter `N/D` (N 1..64, D a power of two 1..64) or `-`; form an inline
`label:bars,...` list (label without `:`, `,`, `;`, tab; bars 1..2048) or `-`; else exit 2. Case unique (duplicate → exit 2); tempo > 0; key `NOTE:mode`, mode from the eight
supported modes (else exit 2).

## Musical baseline record `mg.musical_baseline/2` (musical_baseline.tsv)
Lines: `# schema mg.musical_baseline/2`, `# build <version json>`, `# binary_sha256 <hex>`,
`# listener_scope not auditioned (no listening in this baseline)`, header, one row per case (case order of the table):
`case preset requested_tempo requested_key measured_tempo tempo_changes tempo_deviation_pct pitched_notes drum_notes
in_scale_fraction out_of_scale requested_meter measured_meter meter_changes measured_bars requested_sections
measured_sections sections_match roles status`.
- measured_meter: first time signature at tick 0 (`N/D`) or `default 4/4 (no time signature)`; meter_changes counts
  the other time-signature events. A meter event starts a new bar.
- measured_bars: the bars up to the latest note event under the meters in effect: a note-off (or velocity-0 note-on)
  at bar position p needs ceil(p) bars, a sounding note-on needs floor(p) + 1 (its bar counts even if partial).
- measured_sections: per marker in tick order, `label:bars:pitched` (bars to the next marker or to measured_bars,
  integer when whole, else `%.3f`; pitched = pitched note-ons with tick in the section), joined by `;`; `-` if none.
- sections_match: `-` when no form; `yes` when the measured `label:bars` list equals the form; else `no`.
- roles: track-name text of each track holding a note event, file order, `;`-joined (`(unnamed)` without a name;
  tab, newline and `;` become `_`), `-` when none.
- measured_tempo: `%.3f` or `default (no tempo event)` (deviation then computed against 120).
- in_scale_fraction: `%.3f` or `n/a` when pitched_notes = 0.
- status: `measured` | `failed (<why>)`.
No score, rank or grade column.

## Status record `mg.f06b_status/1` (status.tsv)
`acceptance	status	detail	needs_review` — AC04 measured / AC04-modulation not evaluated (generate has no modulation
request: one --key) / AC05 not evaluated / AC06 not evaluated; needs_review
`yes` for every row (Q-R8-2 sign-off later).
