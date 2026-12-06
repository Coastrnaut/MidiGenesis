# Data model: MG-736

## KeyOptions

| field | values | default | notes |
|---|---|---|---|
| mode | `shipped`, `notes_only` | `shipped` | `shipped` == KeyEvidence::NotesAndFinalChord; `notes_only` == KeyEvidence::NotesOnly |
| profile | `kk`, `temperley` | `kk` | section 12.1 of the frozen definitions; `as` deferred to MG-876 |
| input | `duration`, `count` | `duration` | count = 1 per stored note (times bass_weight on Bass-role tracks) |
| bass_weight | finite > 0 | 2.0 | multiplies notes of Bass-role tracks only; reads track role only (SMF: GM programs 32-39) |
| final_root_boost | finite > 0 | 1.25 | `shipped` only, on pc(root of the last chord in stored order); never applied in `notes_only` |

Matching is always Pearson (`match: "pearson"` in results). Validation: non-finite or <= 0 numeric option -> error
`key.invalid_option` (names the field); unknown name or value in the option-text form (including `as`) ->
`key.unknown_option`. No estimate is computed on error.

## KeyEstimateResult

| field | type | notes |
|---|---|---|
| key | {tonic 0..11, mode major/minor} or null | D7: first of `tied_keys`; null when `defined` is false |
| score | double or null | Pearson r of `key` |
| runner_up | {key, score} or null | first in D7 order among the best-scoring keys other than `key` |
| margin | double or null | score - runner_up.score (0 on a first-place tie) |
| tied | bool | more than one key within 1e-9 of the best |
| tied_keys | list of keys | tonic ascending, major before minor; empty when undefined |
| defined | bool | false for empty or flat input |
| reason | `""`, `empty`, `flat_distribution` | empty: sum of weights 0; flat: all 12 equal and > 0 (after bass weight and boost) |
| legacy_key | key | today's rule: first strictly greater r from -2.0 in tonic order, major first; C major when undefined |
| legacy_score | double | r of `legacy_key` (0.0 when undefined); bit-identical to today's `estimateKey` |
| mode, profile, profile_status, match, input | strings | options used; profile_status `agreed_implementations` |
| bass_weight | double | value used |
| final_root_boost | double or null | null in `notes_only` |
| final_root_boost_applied | bool | true only in `shipped` with a non-empty chord map |

Relationship: `estimateKey(c, ev)` returns `KeyEstimate{result.legacy_key, result.legacy_score}` of the matching mode
with default options. Existing callers read only these; new checks read `key`.

## ProfileSet

name, major[12], minor[12] (index 0 = tonic), citation (work, year, doi), provenance, status.

## Golden record line (tests/r6/theory/key/shipped_golden.txt)

`id=<set>/<name> evidence=<notes_and_final_chord|notes_only> tonic=<0..11> mode=<major|minor> score_bits=<16 hex>`;
header lines start with `#` (generator, source revision, date, preset). Sets: `songs` (24), `dev-mid` (415),
`dev-mgl` (360), `baseline` (7).
