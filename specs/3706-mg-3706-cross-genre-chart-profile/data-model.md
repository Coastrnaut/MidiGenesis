# Data Model: MG-3706

## Declaration (`mg.range_declaration/1`, pinned resource)

| Field | Type | Rule |
|---|---|---|
| schema | string | `mg.range_declaration/1` |
| version | string | `declaration-v1` (a change is a new version) |
| declared_utc | string | ISO-8601 UTC; must precede the statistics' computed_utc (FR-003) |
| author | string | `research` |
| source | object | {path: docs/lab/research-review-audit/lakh-range-sides-v1.tsv, commit: 8dab39e11a, sha256: 20579869…} |
| rules_sha256 | string | 4478ee85… (research-lakh.md sections 1-9); amended_rules_sha256 2034d69f… (amendments 1-3) |
| terms[] | array | in sides-file row order; `family` assigned by id prefix per research-lakh.md section 12 |
| terms[].metric | string | registered metric id |
| terms[].side | enum | `lower` or `upper` (from `low`/`high`); `excluded` and `none` rows kept in `not_terms[]` |
| terms[].reason | string | one line, non-empty |
| terms[].family | enum | form, groove, development, texture, tension_harmony, melody (by id prefix, section 12: form = form.*, longform.*, seam.*, arrangement.section_contrast, song.section_contrast; groove = groove.*, rhythm.*; development = development.*, melody.motif_recurrence, interval.longest_repeat; texture = texture.*, other arrangement.*; tension_harmony = tension.*, harmony.*, voice.*, song.melody_*; melody = other melody.*, pitch.*, interval.*) |

## Genre statistics (input from MG-3705; fields consumed)

Per genre: `genre`, `tier`, `eligible` (bool), `n_fit` (folds 1-4), `rotation` (0), `quantile_rule`, `computed_utc`,
`lead_median_pitch_p50`, `spearman` (metric pair → rho). Per genre and metric: `n_known`, `unknown_share`, `p5`, `p25`,
`p50`, `p75`, `p95`, `p5_ci` [lo, hi], `p95_ci` [lo, hi], `mode_share`, `lead_rule` (`mg3706-highest-median-30pct-v1` or null). Plus the file's
`attribution` and its own sha256 (computed on read).

## Variant row (`mg.range_variants/1`, TSV, MidiGenesis-tmp only)

`source_sha256, op, seed, lane (chunk index and channel, the MG-3704 unit), status (ok|failed|no_lead), changed_notes, eligible (0|1), variant_sha256, message`.
Header lines (`#`) name the generator rule (R2), the operator readings (R3), the lead rule name `mg3706-highest-median-30pct-v1` and the genre median G.

## Screen record (`mg.range_screen/1`, committed per genre)

| Field | Rule |
|---|---|
| genre, declaration_sha256, statistics_sha256, e41_sha256, variant_table_sha256 (per set), determinism_sha256 | input pins |
| metrics[] | one per declared metric, in declaration order |
| metrics[].outcome | `kept`, `excluded`, `cut_cap` (beyond 8) |
| metrics[].rules | map rule id (S1..S9) → `pass`, `fail`, `n/a` |
| metrics[].first_failure | {rule, operator?, seed?, set?, count, denominator, share} or null |
| metrics[].c0_noise_floor | per set and seed |
| kept_order | metric ids of the profile, ≤ 8, in the section 12 round-robin order over the cluster survivors |

Rule ids: S1 excluded list/velocity/E-41 failures; S2 unknown ≤ 10%; S3 IQR > 0 and mode ≤ 80%; S4 determinism;
S5 edit robustness; S6 Spearman cluster; S7 chart-only preconditions; S8 velocity-dependent; S9 transpose/tempo holds.

## Range profile (`mg.range_profile/1`, pinned resource)

| Field | Rule |
|---|---|
| schema, name (`range-<genre>`), version (`range-<genre>-v4`), genre, tier | identity |
| fit_folds | [1,2,3,4]; held_out_fold 0 |
| quantile_rule | copied from statistics |
| terms[] | 3..8; metric, side, reason, bound, width (> 0), bound_ci, n_known |
| weights | equal (implicit: composite = mean) |
| unknown_rule | `term scores 0` |
| inputs | sha256 of declaration, statistics, screen record, E-41.json; rules_sha256 |
| attribution | Lakh MIDI Dataset (CC-BY 4.0, S1261), Million Song Dataset (S1262), tagtraum CD2/CD2C (S1263, research-only, non-commercial) |
| disclaimer | "outside the human range of transcriptions in this genre; not a quality measure" |
| gate | absent (the gate record is a separate MG-3707 document naming this file's sha256) |

## WeightProfile extension (in-memory)

`sides` (metric → lower|upper), `bounds`, `widths`; empty for every existing profile. `rangeProfile(p)` is true when
`sides` is non-empty. Term score (FR-012): lower `v >= b ? 1 : max(0, 1 - (b - v)/w)`; upper `v <= b ? 1 : max(0, 1 -
(v - b)/w)`; unknown → 0.

## State

Declaration (committed) → statistics (MG-3705) → variants (tmp) → scored table (MG-3703, tmp) → screen record
(committed) → profile (committed, pinned) → MG-3707 gate record. A new input at any step makes a new version downstream.
