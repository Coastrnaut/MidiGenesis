# Data model: MG-4888

Events of the song workspace, subject = the version id.

| Kind | Schema | Written by | Meaning |
|---|---|---|---|
| `studio.proposal.staged` | `mg.studio.proposal/1` | role runs, part alternatives | the proposal exists |
| `candidate.rejected` | `mg.rejection/1` | window; now also `studio proposals reject` | rejected |
| `studio.proposal.rejected` | `mg.studio.proposal/1` | `studio proposals reject` (all versions) | rejected |
| `candidate.reinstated` | `mg.rejection/1` | window | the rejection is withdrawn |
| `studio.proposal.accepted` | `mg.studio.proposal/1` | accept, window promotion | accepted, final |

State of a version for promotion: the newest of `candidate.rejected`, `studio.proposal.rejected`, `candidate.reinstated`.

State of a proposal: staged → rejected (either rejection) → staged (withdrawn) → ...; staged → accepted (final).
