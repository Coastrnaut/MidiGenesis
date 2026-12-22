# Contract: MG-3032 album run log names and chain

| Record kind | Field | Expected |
|-------------|-------|----------|
| every record | run | the run's log run |
| album_budget | evaluation.split[].track | album track ids, album order, each once |
| album_track (first pass) | evaluation.track, evaluation.branch | id, `auto-album/run-N/<id>`, album order |
| album_stop | evaluation.run, evaluation.branch, evaluation.track_branches | N, `auto-album/run-N`, track branches in album order |
| all | verifyDecisionChain | intact, checked = record count |
| planted | stop run + 1; track id changed; record removed; two track records swapped | chain broken at the changed position; edited names also fail the naming check |
