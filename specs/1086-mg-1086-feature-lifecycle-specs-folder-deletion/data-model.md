# Data Model: MG-1086

## Citation file (input, MG-1003)
`mg.r8.spec_citations/1`: revision, citations[] {id, commit, path, records[] {file, blob, sha256}}.

## Deletion plan (`mg.r8.spec_deletion_plan/1`)
| field | type | rule |
|---|---|---|
| schema | string | exactly `mg.r8.spec_deletion_plan/1` |
| head | string | 40-hex commit the plan was made at; dry-run and apply refuse when it is not an ancestor of HEAD (`SPEC_PLAN_STALE`) |
| features | string[] | sorted, unique feature ids |
| files | object[] | {id, path, sha256}; path starts with the feature's cited folder + `/`, is under `specs/`, has no `..`; sorted by path; non-empty |

## Authorization record (`mg.r8.spec_retirement_authorization/1`)
| field | type | rule |
|---|---|---|
| schema | string | exact |
| amendment | string | non-empty (the owner amendment text or reference) |
| wave | string | non-empty |
| approved_by | string | non-empty |
| x06_closeout | string | non-empty reference to the X06 closeout record |
| plan_sha256 | string | 64-hex, equals SHA-256 of the plan file bytes |
| features | string[] | equals the plan's features |
Must be inside the repository, tracked at HEAD, and its working-tree bytes equal the HEAD blob.

## Lifecycle state (per ledger feature with spec_path)
- active: folder present; no citation, or citation not verifying, or bytes differ from citation.
- cited: folder present; citation verifies at HEAD (reachable, blobs present, digests equal) and working-tree files
  equal the cited records exactly (same file set, same bytes).
- retired: folder absent at HEAD; citation verifies at HEAD.
- blocked: folder absent; no citation or the citation does not verify.
Transitions: active -> cited (cite after the last edit) -> retired (removal commit, ordinary merge); cited -> active
(edit); retired -> blocked (squash merge / lost ancestry).
