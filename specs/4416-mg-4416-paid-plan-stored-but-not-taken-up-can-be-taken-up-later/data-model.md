# Data model

**Flow record** (`mg.studio.song` record of the draft; one new optional field, no migration):

| Field | Meaning | Rule |
|---|---|---|
| `attempt` | the request that the plan comes from, or the last one sent | as today |
| `abandoned` | requests that were given up | also a newer request without a plan, when an older plan is taken up; a plan that is taken up after all is taken off this list |
| `set_aside` (new) | ID of the stored plan that `--abandon-stored-plan` passed over | written with the new request's ID; removed when any plan is taken up |

**States of the flow before the step "plan"**:

| Recorded request | `set_aside` readable | `--resume` |
|---|---|---|
| stored plan, readable | any | taken up |
| stored plan, damaged | yes | the one set aside is taken up; the damaged one is named |
| stored plan, damaged | no | refused: can't be read |
| failed, refused or unknown | yes | the one set aside is taken up; the newer request is named |
| failed, refused or unknown | no, and the one set aside is damaged | refused or unknown and not recorded: as today; failed: refused, can't be read |
| failed, refused or unknown | none | as today |

An older program ignores `set_aside`; it then treats the newer request as today.
