# Data model: MG-581 Handoff and next steps

| Entity | Fields | Rule |
|---|---|---|
| Open item (row in `## Open work`) | ID, name, state, next step or hold | every not-pass ledger ID present; MG-010/MG-135 rows say "hold" |
| Owner action (row in `## Owner actions`) | ID, sub-gate scope, state, action | every pending/blocked real-validation sub-gate present |
| Limitation (row in `## Known limitations`) | topic, statement, evidence path | path exists; required topics present |
| Backlog item (numbered line in `## Future backlog`) | priority, work, source IDs/evidence | at least 5, each traceable |
| Checkpoint | file `.autonomy/checkpoints/YYYY-MM-DD-NN.md` | newest; links handoff; resume command; `Next action` |
