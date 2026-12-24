# Research: MG-1246

- Decision: `pmath::sqrt(x)` returns `std::sqrt(x)`. Rationale: IEEE 754 requires a correctly rounded square root, so
  the bits are already identical on every conforming platform; wrapping keeps the call rule exception-free and changes
  no output. Alternative: leave sqrt direct (rejected: the acceptance names sqrt).
- Decision: `pmath::log2(x)`: exact exponent for powers of two (frexp mantissa 0.5), else `pmath::log(x) * kInvLn2`
  with kInvLn2 = 1.4426950408889634 (binary64 of 1/ln 2). Rationale: deterministic, about 2 ulp. Alternative: port a
  musl log2 polynomial (rejected: more code, no musical gain at these magnitudes).
- Decision: convert every listed site; verify with the Windows X1 census (132 outputs), the goldens and the X8 table
  written before conversion. Rationale: any moved bit at a rounding tie shows up as a hash change. If a hash moves, the
  rule of the spec clarifications applies (versioned table or the site stays and is listed).
- Decision: the check is a C++ `mg_repo_check` check (tooling is C++, CLAUDE.md), with a comment stripper for `//`
  and `/* */` and a token rule (name preceded by a non-identifier, non-`.`, non-`::`-qualified-by-pmath character).
- Decision: X8 census as a CMake script like X1 (standard CMake only, portable). Presets progressive_trance,
  synthwave, ambient; seeds 1-3; any preset that has no lead role is replaced by the next preset that has one
  (recorded in the driver header).
- Decision: exp and pow stay direct calls in MG-1246 (outside the acceptance names sin, cos, log and sqrt) and are a
  follow-up. Rationale: the acceptance names only those four; converting more would widen the census for no claim.

## Engines changed and why Windows output should stay the same

Every row must be confirmed in the final test run: the 118 strategy fingerprints
(tests/fixtures/catalog_baseline_118.json, checked by `verifyBaselineFingerprints` in the strategy unit tests) were not
in the run of 2026-12-12. "Rounded" means the value may differ from the C library in its last bits, and only a value
that close to a rounding boundary could change a note; that is unlikely, not proven. "Same by construction" needs no
such argument.

| Engine or function | Function moved | Reason the output should not change | Status |
|---|---|---|---|
| `fourier_contour` | sin | scaled to the value range, then rounded to a scale pitch | rounded; must be confirmed in the final test run |
| `lissajous_two_voice` | sin | same mapping to scale pitches | rounded; must be confirmed in the final test run |
| `contour_wave` | sin | height rounded to a candidate pitch; 9 songs of the X8 census were equal before the merges | rounded; must be confirmed in the final test run |
| `canon_at_octave` | sin | the leader phrase uses the wave contour: height rounded to a candidate pitch; the phrase grid (MG-1263) is unchanged | rounded; must be confirmed in the final test run |
| `catalan_contour`, `collatz_melody` | log | fixed inputs, scaled and rounded to scale pitches | rounded; must be confirmed in the final test run |
| `poisson_onsets` | log | the gap is rounded to sixteenth steps | rounded; must be confirmed in the final test run |
| `harmonic_series_melody` | log2 | partials 1 to 16 only: powers of two are exact, every other partial is at least 0.01 semitone from a rounding boundary | rounded with a known margin; must be confirmed in the final test run |
| `sa_partial_ranking`, `sa_inharmonic_partials` | log2, sqrt | sqrt is the same call; log2 is rounded to a note, and the cents value is compared with limits | rounded; must be confirmed in the final test run |
| `sa_modal_contour` | sin, cos | rounded to a scale index and a velocity | rounded; must be confirmed in the final test run |
| `sa_beat_accents` | cos | rounded to a velocity | rounded; must be confirmed in the final test run |
| `expect_implication_realization`, `expect_leap_compensation`, `expect_phrase_arch`, `expect_controlled_surprise`, `expect_repetition_avoidance` | log | one constant, log(1.5), in a weighted choice; a last-bit change could matter only when the draw falls on the boundary | rounded; must be confirmed in the final test run |
| `is_beatty_hocket` | sqrt | same call, and the integer root is corrected afterwards | same by construction; must be confirmed in the final test run |
| `gv_correlated_timing` | sqrt | same call | same by construction; must be confirmed in the final test run |
| `humanize` (songs and the pipeline) | sin | phrase arc rounded to a velocity | rounded; must be confirmed in the final test run |
| expression specialist, `phrase_arch` shape | sin | offset rounded to a velocity | rounded; must be confirmed in the final test run |
| `templateDistance`, `contourCorrelation`, specialist `interval_entropy` | log2, sqrt | no notes written; a distance, a correlation and a value rounded to 3 digits | rounded; must be confirmed in the final test run |
| `contour_*` (6; `contour_wave` also has its own row), `ornamented_phrase`, `mirror_canon`, `crab_canon` | none (MG-1263 rewrote the phrase grid) | with `density_level` 0 the grid has the same starts, lengths and count, and the random draws keep their order | same by construction; must be confirmed in the final test run |
