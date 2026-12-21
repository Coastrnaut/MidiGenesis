# Data model

| Item | Fields read |
|------|-------------|
| Repair step | `revision_out` (the repaired song), `code` (empty when a song was made) |
| Check step | `revision_in`, `evaluation.checks[]` with `id` and `satisfied` |
| Re-check step | `reason` (`kept`, or the broken names), `code` (`orch.recheck.broken`) |

Order after a repair that makes a song: repair, check, re-check. The schema is `mg.auto.decision/1`, unchanged.
