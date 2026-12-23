# Data model: MG-3055

## RoleCommitment
| Field | Type | Rule |
|---|---|---|
| role | text | required, non-empty |
| writes | list of text | empty = every track |
| merge_position | integer | >= 1 (else `orch.commitments.position`) |
| depends_on | list of text, optional | absent = not declared (old route); duplicates checked once |

## RoleCommitmentRecord
| Field | Type | Rule |
|---|---|---|
| schema | text | `mg.role_commitments/1` (else `orch.commitments.schema`) |
| base_tracks | list of text | track names of the base song |
| roles | list of RoleCommitment | required array |

## Check report
- `roles[]`: role, merge_position, declared, dependencies[] {track, met, source (`base_song`|`role`), satisfied_by,
  reason (`missing_track`|`later_writer`|`self_dependency`)}; ordered by merge position, then role name.
- `findings[]`: {role, track, reason, message}; `ok` = no finding.

Errors: `orch.commitments.malformed` (not an object, roles not an array, a name or track not text),
`orch.commitments.schema`, `orch.commitments.position`.
