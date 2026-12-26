# Data model: MG-4850

Batch folder (existing files): `run.json`, `ask.json`, `brief-pool.json`, `cells.json`, `consent.json`, `release.json`, `cells/`, marks.
New: `arm.json`, schema `mg.factory.arm/1`; reading it gives the label in `run.json`.

State of an opened batch, first match wins:

| Folder | State |
|---|---|
| a live runner of another program | elsewhere |
| no approval and no song tried | planned |
| no song without an attempt, and none uncertain, failed, refused or incomplete | done |
| STOP file | stopped |
| PAUSE file | paused |
| pilot not released, every pilot song tried, others not | waiting for release |
| songs without an attempt | paused (Resume goes on) |
| otherwise | incomplete (Rerun song) |

Beside the state, one fact: the approval holds or doesn't (missing, unreadable, another plan, older than 24 hours, another program,
another login, a waiting model change).
