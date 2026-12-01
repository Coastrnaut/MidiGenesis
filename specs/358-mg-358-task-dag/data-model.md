# Data model: MG-358 Task DAG

## TaskKind

Each kind has a role and a set of prerequisite kinds.

| Kind | Role | Prerequisite kinds |
|---|---|---|
| form | form_specialist | none |
| harmony | harmony_specialist | form |
| motif | melody_specialist | form, harmony |
| bass | bass_specialist | harmony, motif |
| rhythm | rhythm_specialist | form |
| orchestration | orchestrator | harmony, motif, bass, rhythm |
| expression | expression_specialist | orchestration |
| review | reviewer | expression |

## TaskRegion

A region is either song-wide or a section.

| Field | Constraint |
|---|---|
| `song` | true for a song-wide region |
| `label` | sections only, 1..64 bytes, no control characters |
| `fromBar`, `toBar` | sections only, 1..100000, with fromBar ≤ toBar |

Two sections overlap when their bar ranges intersect. A song-wide region overlaps everything.

## PlannedTask

| Field | Constraint |
|---|---|
| `key` | `[a-z0-9][a-z0-9_.:@-]{0,95}`, unique |
| `kind` | a TaskKind |
| `region` | a TaskRegion |
| `role` | a built-in role profile |
| `prerequisites` | existing keys, at most 64 |

## TaskGraph

- At most 512 tasks.
- Always acyclic.
- Edges are (task, prerequisite) pairs and are stored once.
- MG-359 persists the edges as `task_dependencies(task_id, depends_on)`.

## Default plan keys

| Task | Key |
|---|---|
| Song-wide form | `form@song` |
| Song-wide harmony | `harmony@song` |
| Song-wide motif | `motif@song` |
| Section i (1-based, two digits) | `bass@sNN`, `rhythm@sNN`, `orchestration@sNN`, `expression@sNN` |
| Song-wide review | `review@song` |

In the table, NN is the section number i, for example `bass@s01`.
