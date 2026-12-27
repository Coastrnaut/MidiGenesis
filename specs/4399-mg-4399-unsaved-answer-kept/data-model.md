# Data model: MG-4399

No stored format changes.

| Name | Where | Meaning |
|---|---|---|
| unsaved answer | in memory | a waiting change (staged or restaged) of a session with at least one request, without an entry in `saved_`, or any waiting change while the session record's last write failed |
| `runBase_` | in memory | the version of the song at `docBase_`; set at a run's start and at an approval |
| `arrivedUnsaved_` | in memory | during a run: the changes of answers that arrived and are not (all) stored; an answer stored in full is taken off; a run that goes on after a decision starts with what still waits unsaved |
| `recordSaved_` | in memory | whether the last write of the session record worked |

States of a waiting change: unsaved -> saved (a try worked) -> approved or rejected; unsaved -> approved or rejected; unsaved -> discarded
(only by "Discard the answer").
