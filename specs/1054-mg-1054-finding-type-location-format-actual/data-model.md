# Data model: MG-1054

## FindingLocation
| Field | Type | Rule |
|---|---|---|
| track | int | index into `Composition::tracks`, -1 = song-wide |
| trackName, role | string | empty when song-wide |
| position | string | MG-513 `bar.beat.tick` of startTick |
| startTick, endTick | Tick | half-open; endTick >= startTick |
| section | string | label of the declared section containing startTick, else empty |
| noteIds | vector<StableId> | sorted ascending |
| text() | string | `T<track>:<position> [<start>,<end>)` or `song:<position> [...]` |

## Finding
| Field | Type | Rule |
|---|---|---|
| code | string | dotted lower-case (`key.mismatch`, `tempo.mismatch`, ...) |
| severity | enum Hard / Advisory | |
| status | enum Met / Violated / Ambiguous / NotEstimable / NotStated | |
| requested, actual | string | `actual` may be a label (`default 120`) |
| evidence | string | notes, event_map, metadata, default |
| confidence | optional<double> | key correlation |
| location | FindingLocation | |
| message | string | one line, no quality claim |
| extra | Json object | tied_keys, margin, declared, third_share, count, reason |

## FindingRequest (from AdherenceBrief)
key (optional KeySignature), tempo, metre, lengthBars (sum of section bars), sections (label, bars, silent,
requiredRoles, excludedRoles), roleRanges (role, low, high), requiredRoles (song), excludedPitchClasses,
chromaticism (none | passing | free).

## KeyVerdict
status, rule (`tonic_and_family` | `tonic_and_pitch_class_set`), realised key text, reason, tied keys, margin,
third share, target_in_tie.

## Validation
role_ranges: role known, 0 <= low <= high <= 127; chromaticism in {none, passing, free}; silent is boolean.
Errors `adherence.brief.type` / `adherence.brief.value`.
