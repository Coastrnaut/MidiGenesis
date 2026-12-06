# Data model: E17 seam baseline (MG-785)

## Realisation (song, seed, mode, plan set)

- `smf_sha256`, `realisation` {humanize: false, groove: 0} (asserted), `scored_notes` {identity_sha256, notes_sha256,
  tracks[]} from the seam report, `engine_fallback_sections` (from compile warnings), `transition_counts` {rule: n}.
- Validation: missing or false humanize/groove assertion or missing `notes_sha256` refuses every E17 number (M4a).

## Boundary

- `index`, `bar`, `section_after`, `cadence_subtype` (PAC, IAC, HC, PC, DC, none, null), `values` {seam.*: number|null},
  `unknown` {seam.*: reason}, derived `hit` (1 for PAC/IAC/HC, else 0; null counts 0), `defined` (subtype not null),
  `density_signed`, `density_abs` (notes per beat, from the SMF).

## Song record (song, mode)

- per seed: rate, undefined share, metric means; seed mean over paired seeds; `cadence_scope`; `void` (note identity of
  the unhumanised vs the default realisation in the same arm); `default_scope` (diagnostic).

## E17 result

- `outcome` (support, null, contrary, not_estimable), `reason`, `coverage` (for not_estimable), `primary` {metric,
  estimate (HL shift), interval, p_raw, mde, n_units, method, test, fallback_sign_counts, by_song}, `definability`,
  `defined_only`, `bounds`, `sensitivity` (without related pairs), `secondaries` [ {id, p_raw, ...} ], `strata`,
  `exploratory` {status, set_sha256, rows, manipulation_check, excluded}, `voids`, `exclusions`, `by_construction`,
  `attribution`, `adapter`, `seeds`.
