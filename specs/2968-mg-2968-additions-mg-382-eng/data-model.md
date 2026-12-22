# Data Model: MG-2968

No stored data changes. Test-side values only.

## Counts

| Field | Source |
|-------|--------|
| branches | branch records (name, id, head) |
| maxSequence | highest version sequence |
| events | all events |
| decisions | all decisions |
| proposals | all proposals |
| sessions | all sessions |
| checkpoints | latest checkpoint id per branch |
| names | named versions |

Two Counts are equal only when every field is equal.

## Journey state

- Session 1: main (song + 2 edits), alternative "Darker" from main (2 edits, one undone), close.
- Session 2: reopen, switches, merge staging, restore on the alternative, close.
- Session 3: reopen, history search, assistant candidate, promotion, cleanup preview.
