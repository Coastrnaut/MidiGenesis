# Data model: MG-736

## KeyOptions

| field | values | default | notes |
|---|---|---|---|
| mode | `shipped`, `notes_only` | `shipped` | `shipped` == KeyEvidence::NotesAndFinalChord; `notes_only` == KeyEvidence::NotesOnly |
| profile | `kk`, `temperley`, `as` | `kk` | tables from the contract (frozen definitions 12.1) |
| match | `default`, `pearson`, `euclidean` | `default` | default = pearson for kk/temperley, euclidean for as |
| input | `duration`, `count` | `duration` | count = one per note onset |
| bass_weight | finite > 0 | 2.0 | multiplies notes of bass-role tracks; reads track role only |
| final_root_boost | finite > 0 | 1.25 | `shipped` only, on pc(last chord root); never applied in `notes_only` |

Validation: non-finite or <= 0 numeric option -> error `key.invalid_option` (names the field); unknown name in the
JSON form -> `key.unknown_option`. No estimate is computed on error.

## KeyEstimateResult

| field | type | notes |
|---|---|---|
| key | {tonic 0..11, mode major/minor} | reported key (today's argmax rule) |
| score | double | Pearson r or Euclidean distance |
| runner_up | key + score | best other key |
| margin | double | |score - runner_up.score| |
| tied | bool | more than one key within 1e-9 of score |
| tied_keys | list of keys | tonic ascending, major before minor |
| defined | bool | false for empty or flat input |
| reason | `""`, `empty`, `flat_distribution` | |
| mode, profile, profile_status, match, input | strings | options used; profile_status `agreed_implementations` or `unverified` |
| bass_weight | double | value used |
| final_root_boost | double or null | null in `notes_only` |
| final_root_boost_applied | bool | true only in `shipped` with a non-empty chord map |

Undefined input (`defined` false): key C major (tonic 0, major), score 0.0, for every option combination (the Pearson
path yields this today; the Euclidean path returns it without computing). It is a flagged result, not an error.

Relationship: `estimateKey(c, ev)` returns `KeyEstimate{result.key, result.score}` of the matching mode with default
options.

## ProfileSet

name, major[12], minor[12] (index 0 = tonic), citation (work, year, doi), provenance, status.

## Golden record line (tests/r6/theory/key/shipped_golden.txt)

`id=<set>/<name> evidence=<notes_and_final_chord|notes_only> tonic=<0..11> mode=<major|minor> score_bits=<16 hex>`;
header lines start with `#` (generator, source revision, date). Sets: `songs` (24), `dev-mid` (415), `dev-mgl` (360),
`baseline` (7).
