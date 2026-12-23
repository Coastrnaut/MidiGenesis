# Data model: MG-2498

## WalkStep
| field | meaning |
|---|---|
| number | 1-based, in walk order |
| kind | added, removed, changed |
| op | index into the patch list of that kind |
| note | stable id (removed, changed); 0 for added |
| track, bar, beat | where it sounds (new place for added and changed) |
| cue, label | "+"/"x"/"~" and one readable line |
| decision | undecided, accepted, rejected |

## ChangeWalk
- candidate (record hash), record, base (envelope), patch, steps, current (0-based index), counts.

## State transitions
- undecided -> accepted | rejected; either can be changed again until applied. Applying does not change the walk.
