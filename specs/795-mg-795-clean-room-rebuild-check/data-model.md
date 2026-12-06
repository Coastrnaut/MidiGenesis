# Data model: Clean-room rebuild check

## Clean-room report (`midigenesis.r6.cleanroom_report.v1`)

| Field | Type | Meaning |
|---|---|---|
| schema | string | `midigenesis.r6.cleanroom_report.v1` |
| outcome | string | `identical`, `content_differs`, `invalid_bundle` or `cleanroom_failed` |
| mode | string | `compare` (two given bundles), `dev` (`--dev-bin`, never of record) or `registered` (built here) |
| commit | string or null | full sha of the clean-room commit (null in compare mode) |
| reference | object | `{"bundle": file name, "content_root": sha256}` |
| candidate | object or null | the same for the candidate bundle |
| content_differences | list | `{"path", "kind": "bytes"/"missing_in_candidate"/"missing_in_reference", "offset"}` (offset only for `bytes`), sorted by path |
| environment_differences | list | `{"path", "fields": [dotted names]}` (`["bytes"]` for non-JSON), sorted by path |
| invalid | list | `{"bundle": "reference"/"candidate", "mismatches": [...]}` from MG-791 verify |
| steps | list | `{"name": "worktree_add"/"configure"/"build"/"run_all"/"compare"/"worktree_remove", "exit_code"}` |
| failed_step | string or null | the first failed step (verdict `cleanroom_failed`) |
| worktree | string or null | worktree folder relative to the root |
| worktree_removed | bool or null | the folder and its git entry are gone |
| main_checkout | object or null | `{"before": state, "after": state, "unchanged": bool}`; state = head, branches, worktrees, status |

Validation: `identical` requires equal content roots and an empty `content_differences`; `content_differs` requires a
non-empty list; environment differences never change the outcome.
