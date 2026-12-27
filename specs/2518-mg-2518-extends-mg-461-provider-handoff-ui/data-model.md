# Data model: MG-2518

## HandoffApproval (event `orch.handoff.applied`, subject = session id, schema `mg.handoff.approval/1`)

| Field | Type | Rule |
|---|---|---|
| approval | string | `ha_` + 16 lowercase hex (IdGenerator) |
| actor | `user` | only the person applies a handoff |
| at | UTC ms | event time |
| scope.session | session id | |
| scope.role | string | "" = every role |
| scope.keys | list of string | requested keys ("" list = every task of the role(s)) |
| scope.target | {profile, model} | profile `offline` or `pp_` + 16 hex |
| scope.moved | list of {task, key, assignment_version, from_profile, base_revision, context_sha256} | only tasks actually switched |
| scope.budget | string | budget label ("" for offline) |
| scope_sha256 | 64 lowercase hex | SHA-256 of canonical JSON of `scope` |

No prompt, response, credential, e-mail or path. A partial apply records only the moved tasks.

## HandoffStamp (CandidateProvenance.handoff, JSON `provenance.handoff`)

| Field | Type | Rule |
|---|---|---|
| approval | string | id of the matching approval |
| assignment_version | int ≥ 1 | the task's assignment version at launch |
| scope_sha256 | 64 lowercase hex | equal to the approval's |

Present only when the newest approval listing the task matches its current assignment version and profile.

## LaunchRequest / LaunchResult

| Field | Type |
|---|---|
| session, key | the task |
| approval | optional approval id the caller continues (must match, else `orch.launch.stale_route`) |
| consentConfirmed | bool, host's consent check for a provider route |
| result | stored candidate (record hash), route {profile, model, mock}, stamp |

Refusal codes: `orch.launch.done`, `orch.launch.in_progress`, `orch.launch.unresolved`, `orch.launch.not_configured`,
`orch.launch.consent`, `orch.launch.stale_route`, `orch.launch.not_found`; each sends nothing and creates no request.

## Task state moves (MG-357 lifecycle, system actor)

```text
queued --start (system)--> ready --launch--> running --work ok, candidate stored--> waiting_approval
running --work failed--> failed  (no retry, no resend)
```
