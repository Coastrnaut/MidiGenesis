# Data model: Seam metrics (MG-756)

## SeamBoundary
| field | type | rule |
|---|---|---|
| index | int | 0-based, ascending tick |
| tick, bar | tick, int (1-based) | boundary B |
| sectionBefore, sectionAfter | string | section labels |
| values | map id -> double | only defined metrics |
| unknown | map id -> reason | every other id; values and unknown together hold all six ids |
| cadenceSubtype | string | PAC, IAC, HC, PC, DC, none, or "" when unknown; E17 reads it (value 1 only for PAC, IAC, HC) |

## SeamSongValue
| field | type | rule |
|---|---|---|
| raw, value | double | mean of defined boundary values; value = min(1, raw/12) for pitch jump |
| defined | int | boundaries with a value |
| unknown, reason | bool, string | `no_boundary` or `no_defined_boundary` |

## SeamReport (`mg.seam_report/2`)
boundaries, song (id -> SeamSongValue), key (notes_only, optional), cadenceScope, cadenceScopeFlags, consumerRule,
cadence_theory (v1), scored_notes (per track: index, name, notes, identity_sha256 = sha256 of the pitch sequence in
onset order, notes_sha256 = sha256 of the start:duration:pitch:velocity lines; song identity_sha256 and notes_sha256).
Invariant: for every boundary, |values| + |unknown| = 6 and the keys are exactly the six ids.

## Freeze record (`midigenesis.r6.seam_contract_frozen.v1`)
contract (path), sha256, recorded_utc (ISO-8601 Z), engine_features [MG-760, MG-766], deviations [{date, recorded_utc,
reason, old, new, e17_reference, approved_by, code {path: sha256 with CR removed}, fixture_reports_sha256}]. Chain:
deviation 0's old = sha256, deviation k's old = deviation k-1's new; the accepted code map is the last deviation's.
