# Data model: The replay report compares the source commit

No stored data changes. Two entries of the report are new.

## Source commit result

| Field | Meaning |
|---|---|
| state | same, different, unknown |
| recorded | the version's commit, or "unknown" |
| this_build | the running program's commit, or "unknown" |
| reason | one sentence |

Rules, in this order:

1. A side is empty or "unknown": unknown; the reason names the side (the version first).
2. The commits without the dirty mark differ: different.
3. A side has the dirty mark: unknown.
4. Otherwise: same.

## Build answer

| Four build values | Source commit | Build answer |
|---|---|---|
| unknown | any | unknown |
| different | any | different |
| same | same | same |
| same | different | different |
| same | unknown | unknown |

## First difference

| Field | Meaning |
|---|---|
| track, track_name | number of the part in the file (from 0) and its name |
| bar, beat | of the earlier of the two events, counted from 1 |
| recorded, replayed | `tick`, `event` and, for a note, `note`; a side without an event is absent |
| text | one sentence with the same facts |

When the two files count time in different units, the parts cannot be compared event by event: `track`, `bar` and `beat` are
absent and each side's `event` names its unit.
