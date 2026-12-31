# Contract: `mg_evidence run-all --resume DIR --dev-bin X`

| Kind of DIR | Outcome | Exit |
|---|---|---|
| registered | refused, `evidence.refused.resume_mode`, nothing changed | 7 |
| unknown | refused, `evidence.refused.resume_mode`, nothing changed | 7 |
| development | as before | as before |
| no folder, or no journal.jsonl | as before | as before |

Messages (proposed; the owner approves the wording):

- registered: `refused: this run folder belongs to a registered run (<file>). Resuming it with --dev-bin would remove its
  records. Nothing was changed. Resume it with --bin-root, or start a new run folder.`
- unknown: `refused: <file or entry folder> doesn't say whether this run was a registered one, so resuming it with
  --dev-bin could remove its records. Nothing was changed. Start a new run folder.`

A folder that holds development results too gets the message for a mixed folder of MG-5367
(specs/5367-mg-5367-bin-root-resume-dev/contracts/run-all-registered-resume.md); code and exit code are the same.

`--resume DIR --bin-root B` isn't changed here; see MG-5367. A new run's journal starts with
`{"checksum":…,"event":"start","inputs_sha256":…,"mode":"registered"|"dev","seq":1,"stage":"plan"}`.
When a resume plans again (the registry changed, or the first plan record was damaged), that later `start` record of stage
`plan` carries the `mode` of the resuming programs too.
