# Data model: Album checks (MG-695)

## Album (mg.album/1) additions
| Field | Meaning |
|---|---|
| order_profile | optional catalogue name; absent = no profile chosen; written only when set |
| arc_template | any catalogue name (was only `classic-v1`) |

## OrderProfile
name, rule (text). Catalogue: classic-v1, rise-v1, arch-v1.

## ArcBaseline
| Field | Meaning |
|---|---|
| outcome | `scored` or `no_profile` ("no profile chosen") |
| profile, rule | chosen profile |
| observed_score | score of the album order (lower is better) |
| orders | orders compared (n! up to 8 tracks, else 10,000) |
| method | exhaustive or sampled |
| seed | RandomStream seed (sampled only meaningful) |
| distribution | score -> count |
| percentile | 100 x (worse + equal / 2) / orders |
| best_score, worst_score | over the compared orders |

## AlbumChecks
palette {outcome, violations[{track, part, program}], tracks[{track, outcome}]}; signature {outcome, signature,
tracks[{track, outcome, bar}]}; outcomes pass | fail | not_applicable | not_measured.

## DuplicationScreen
representation, n, version, threshold {value, status provisional|caller_set}, outcome (clear | flagged |
not_applicable), pairs[{a, b, resemblance, containment_a_in_b, containment_b_in_a, flagged}], not_measured[].
