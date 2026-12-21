# Contract: key-estimate module (MG-736, R6-177)

The single key estimator of the product. Header `include/midigenesis/analysis/key_estimate.h` (namespace
`mg::analysis`, Qt-free, no I/O), implementation `src/analysis/key_estimate.cpp`, the only place in `src/` and
`include/` that holds key profile tables and the 24-key rotation (checked by CTest `core.r6_key_modes`).
`analysis::estimateKey` is a wrapper that returns the module's legacy fields. Procedure basis: section 12 of the frozen
theory definitions (`theory-definitions.md`); the API contract with types is
`specs/736-mg-736-single-key-estimate-module-with-shipped-and-note/contracts/key-estimate-api.md`.

## Options and defaults

| option | values | default | meaning |
|---|---|---|---|
| `mode` | `shipped`, `notes_only` | `shipped` | `shipped` is the historical estimate (KeyEvidence::NotesAndFinalChord); `notes_only` (KeyEvidence::NotesOnly) never reads the chord map |
| `profile` | `kk`, `temperley` | `kk` | profile set (table below) |
| `input` | `duration`, `count` | `duration` | weight per stored note: its duration in ticks, or 1 |
| `match` | `pearson` | `pearson` | Pearson correlation with the rotated profile (definitions D6); the only value |
| `bass_weight` | finite > 0 | 2.0 | multiplies the notes of Bass-role tracks |
| `final_root_boost` | finite > 0 | 1.25 | `shipped` only: multiplies the bin of the root of the last chord in stored order |

Errors: `key.invalid_option` (`bass_weight` or `final_root_boost` not finite or <= 0; the message names the field) and
`key.unknown_option` (an unknown option name or value in the JSON form, including profile `as` and any `match` other
than `pearson`). No estimate is computed on error. Drum and percussion tracks are never counted.

## Profiles (definitions section 12.1, index 0 = tonic)

| profile | mode | values | source | provenance | status |
|---|---|---|---|---|---|
| `kk` | major | 6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88 | Krumhansl and Kessler 1982, doi:10.1037/0033-295X.89.4.334 | music21, Essentia, partitura agree; 1982 table not read | `agreed_implementations` |
| `kk` | minor | 6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17 | same | same | `agreed_implementations` |
| `temperley` | major | 5.0, 2.0, 3.5, 2.0, 4.5, 4.0, 2.0, 4.5, 2.0, 3.5, 1.5, 4.0 | Temperley 1999, doi:10.2307/40285812 | Essentia (attributed to Temperley 1999); partitura (same values); 1999 table not read | `agreed_implementations` |
| `temperley` | minor | 5.0, 2.0, 3.5, 4.5, 2.0, 4.0, 2.0, 4.5, 3.5, 2.0, 1.5, 4.0 | same | same | `agreed_implementations` |

`temperley` here is the Krumhansl-Schmuckler procedure with the Temperley 1999 profile, not Temperley's segment-wise
1999 model. The Albrecht-Shanahan 2013 profile (`as`) is **not implemented**: its values are unverified (definitions
section 12.1, GAP) and the work is deferred to MG-876. When it is added, a whole-passage estimate with that profile and
Euclidean matching is still not the AS 2013 model, which reads the first and last eight measures.

## Result

| field | meaning |
|---|---|
| `key`, `score` | the reported key (D7): the first of `tied_keys`; its Pearson r |
| `tied_keys`, `tied` | every key within 1e-9 (absolute) of the best r, tonic ascending, major before minor; `tied` when more than one |
| `runner_up`, `margin` | the first key in D7 order among the best-scoring keys other than `key`; `margin` = score - runner-up score, 0 on a first-place tie |
| `defined`, `reason` | false with `empty` when the weighted vector sums to 0 (no notes, or only zero-duration notes with `input: duration`), false with `flat_distribution` when all 12 weights are equal and > 0 (after bass weight and boost); then `key`, `score`, `runner_up`, `margin` are null and `tied_keys` empty: a key is never invented |
| `legacy_key`, `legacy_score` | the estimate before MG-736: first strictly greater r from {C major, -2.0} in tonic order, major first; C major and 0 for undefined input |
| `mode`, `profile`, `profile_status`, `match`, `input`, `bass_weight`, `final_root_boost`, `final_root_boost_applied` | the options used; `final_root_boost` is null in `notes_only`; `final_root_boost_applied` is true only in `shipped` with a non-empty chord map |

Output keys are major or minor only. Callers that read the legacy fields: `analysis::estimateKey` and through it
`promptAdherence` (metrics), `brief_adherence` (realised and shipped keys) and structure adherence (`section.key_estimate`,
which reports a failed item "flat pitch-class distribution" when the section's `notes_only` key is null, FR-019). New
checks (MG-753, E52) read `key`.

## Documented differences from the plain procedure of definitions section 12

1. `bass_weight` defaults to 2.0 in both modes (the plain procedure uses 1.0; pass 1.0 to get it). It reads the track
   role only. A standard MIDI file gives a track the Bass role only through a GM bass program (32-39), so on the MG-725
   `.mid` fixtures it is a no-op, and an E52 bass-weight ablation is null on `.mid` input. Comparisons with the MG-728
   reference are made at `bass_weight` 1.0, and every such comparison states its input format (`.mid` or `.mgl`): on
   the 312 development passages whose `.mgl` declares a Bass-role track the `.mid` and `.mgl` estimates agree at 1.0
   and differ at 2.0.
2. `final_root_boost` (`shipped` only) multiplies the root of the last chord in stored order (it reads the declared
   chord map; `notes_only` never does).
3. The legacy fields keep today's argmax, which can differ from the D7 `key` on ties (augmented triad C, E, G# with
   `kk`: `key` C major, legacy Ab major), and C major, 0 for undefined input.

## Keys of bars and sections (MG-2696)

`analysis::keyOfBars` and `keyOfSections` (`include/midigenesis/analysis/key_phrase.h`; `studio theory key --bars A-B | --sections`) run this module, notes
only, on the notes that start in the bars. They add the best five keys, the weights of both thirds, the state of the mode and a text; ties name every
key. What may change an estimate, for every mode, profile and input, is checked by `core.key_invariance`; the values on planted songs by
`core.key_all_modes`. The accuracy on real songs is not measured (E52, MG-809).

## Bit-exactness

The legacy fields are bit-identical to the estimator before MG-736 on the Release builds with the project flags
(/fp:precise, no contraction): `core.r6_key_shipped_equivalence` compares 806 compositions x 2 modes against
`tests/r6/theory/key/shipped_golden.txt`, captured from the unchanged code. A mismatch on another compiler or flag set
is a finding, not an expected difference.

## Privacy and network

The module reads compositions only: no file, network or provider access, 0 USD; results hold only musical data.
