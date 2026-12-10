# Data model: MG-1037

## Refusal (SmfError)
| Field | Type | Rule |
|---|---|---|
| reason | text | existing reason text, unchanged |
| offset | integer | 0-based file offset per the Clarifications offset rule; -1 only for non-parse errors |
| track | integer | 0-based MTrk index; -1 for header and file-level faults |
| status | integer or none | running or current status byte when the fault occurred |

## Note tuple
| Field | Rule |
|---|---|
| track | text of the first FF 03 meta event of the track; empty when missing (then flagged) |
| index | 0-based MTrk index (recorded, never the key) |
| program | first program change value of the track, or `none` |
| pitch | note key 0-127 |
| onset | on tick × 480 / division (exact) |
| duration | off tick × 480 / division − onset (exact) |
| velocity | note-on velocity |

Sort order: index, onset, pitch, duration, velocity.

## Flags
| Flag | Fields | When |
|---|---|---|
| ppq_not_integral | track (index), tick (source), division | a note's on or off tick, or a tempo/meter tick, does not scale exactly |
| unclosed_note | track, tick (source onset), key | note-on with no off before end of track; tuple ends at EOT |
| unmatched_off | track, tick, key | note-off (or vel-0 note-on) with no open note |
| track_id_ambiguous | tracks (index list), reason `missing` or `duplicate` | among note-bearing tracks |

Flags sort by flag name, then track, then tick, then key.

## Contract case
Row of `contract/cases.txt`: `name mode fixture expected` where mode is `check`, `tuples`, `dump` or `region` (fixture's note onsets tested against the region given in the row), fixture is a
`mid/` name or a `planted/` corrupt file, expected is a file in `expected/`. Planted wrong expectations are listed
as `planted <case> <file>`.
