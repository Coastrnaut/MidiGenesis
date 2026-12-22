# Data Model: MG-3051 (test only)

## FreshNotes
| Field | Rule |
|---|---|
| track | StableId |
| notes | (start, duration, pitch, velocity) of notes starting in [startBar, endBar), sorted by start then pitch |

## Cases
| Case | Expectation |
|---|---|
| rename track | equal |
| rename track and section | equal |
| rename, context arm on | equal |
| two tracks swap names (one only in letter case) | equal |
| seed 7 vs 8 | differ |
| seed 7 vs 7 | equal |
| bass alone vs bass+drums (basic arm) | bass equal |
| planted name-keyed, rename | differ -> oracle rejects |
