# Data model: MG-5022

No stored format changes.

| In memory | Meaning |
|---|---|
| kept changes (`runKept_`) | the changes stored during this run; after a resume also the earlier run's stored changes |
| carried ids (`carried_`) | those of the kept changes that come from the earlier run and weren't given again |

| Event | Kept changes | Carried ids |
|---|---|---|
| new run | emptied | emptied |
| resume | the earlier run's stored changes | all their ids |
| answer gives a carried change again | replaced in place | id removed |
| answer gives another change | added | unchanged |
| answer has the id of another earlier change | that one gets an id of its own | the new id instead of the old |
| run with a model completed | carried ones removed | emptied |
| run cancelled, failed or out of budget | unchanged | unchanged |
| a change is approved | undecided ones become withdrawn | unchanged |
