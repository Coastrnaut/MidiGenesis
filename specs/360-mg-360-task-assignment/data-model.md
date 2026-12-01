# Data model: MG-360 Task assignment

## Entities

**TaskScope**

- `region`: an MG-358 `TaskRegion`. This is either the whole song or a section with bars 1..100000.
- `tracks`: 0 to 64 track names. Each name is 1 to 64 bytes, unique, and contains no control characters.

**TaskAssignment**

- `role`: a built-in role profile id.
- `providerProfile`: `offline` or `pp_` followed by 16 lowercase hex characters. It must be `offline` when the role has `mayUseProvider == false`.
- `scope`: a `TaskScope`.
- `baseRevision`: an existing `rev_`. It must be on the first-parent history of the target branch.
- `constraints`: 0 to 32 intent constraints, validated by `validateConstraints`.
- `seed`: a 64-bit integer.

**AssignmentRecord**

- `task`
- `version`: starts at 1 and increases by 1.
- `assignment`
- `actor`: `user` or `system`.
- `reason`: up to 2000 bytes.
- `at`: the time of the assignment.

## Storage mirror (task row)

`scope` holds only the plan data, because it is limited to 4000 bytes. The current assignment is mirrored onto these task-row fields:

| Task row field | Mirrored content |
|---|---|
| `role`, `provider_profile`, `base_revision`, `seed` | The assignment's role, provider profile, base revision and seed. |
| `read_set` | `{"region":{...},"tracks":[...],"constraints":[ids]}` |
| `write_set` | `{"region":{...},"tracks":[...]}` |

The full assignment, including the constraint values, lives in each `task.assignment` event. An encoded assignment is at most 12 KiB, and a larger one is refused with `orch.assign.constraints`. On load, the newest event must match the row mirror; a mismatch is reported as `orch.session.corrupt`.

## Reassignable states

| States | Reassignable? |
|---|---|
| queued, ready, failed, interrupted, cancelled | Yes |
| running, waiting_approval, succeeded, uncertain | No (`orch.assign.state`) |
