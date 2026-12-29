# Data model: MG-4399

One addition to the stored session record (`mg.composer.session/1`): a session with more than 64 changes keeps the first 64 in "proposals",
those that wait for a decision first, and the others in "more_proposals". Without more than 64 the record is as before. A program from
before this skips the second list; it would refuse a longer first one. When such a program saves the session again, the second list is
gone from the record; the versions stay stored.

| Name | Where | Meaning |
|---|---|---|
| unsaved answer | in memory | a waiting change (staged or restaged) of a session with at least one request, without an entry in `saved_`, or any waiting change while the session record's last write failed |
| `runBase_` | in memory | the version of the song at `docBase_`; set at a run's start and at an approval |
| `arrivedUnsaved_` | in memory | during a run: the changes of answers that arrived and are not (all) stored; an answer stored in full is taken off; a run that goes on after a decision starts with what still waits unsaved |
| `recordSaved_` | in memory | whether the last write of the session record worked |
| `recorded_` | in memory | the versions that the session record in the song names, taken from the record that was written |

States of a waiting change: unsaved -> saved (a try worked) -> approved or rejected; unsaved -> approved or rejected; unsaved -> discarded
(only by "Discard the answer").
