# Data model: `mg_evidence cleanroom` (MG-953)

## Clean-room report (midigenesis.r6.cleanroom_report.v1)

| field | type | rule |
|---|---|---|
| schema | string | constant |
| mode | compare \| dev \| registered | compare with `--candidate`; dev with `--dev-bin`; else registered |
| commit | string \| null | full sha from rev-parse; null in compare mode or when the revision does not resolve |
| worktree | string \| null | `out/cleanroom/<run id>/src` relative to the root (volatile timestamp); null in compare mode |
| steps | [{name, exit_code}] | in run order; names from {worktree_add, configure, build, build_output, run_all, bundle, compare, worktree_remove} |
| failed_step | string \| null | first step with exit_code != 0 |
| reference, candidate | {bundle, content_root} \| null | bundle file name only |
| content_differences | [{path, kind, offset?}] | kind bytes (with offset), missing_in_reference, missing_in_candidate |
| environment_differences | [{path, fields}] | fields: JSON leaves, `[i].leaf` for JSON lines, `bytes` or `missing` |
| invalid | [{bundle, mismatches}] | sides that do not verify |
| worktree_removed | bool \| null | true only when the src folder is gone |
| main_checkout | {before, after, unchanged} \| null | checkout states |
| outcome | identical \| content_differs \| invalid_bundle \| cleanroom_failed | |

## Checkout state

head (string), branches (sorted refnames), worktrees (sorted, root-relative or `<external>/<name>`), status (porcelain
lines).

## State transitions (commit mode)

created -> worktree_add -> [configure -> build -> build_output] (registered) -> run_all -> bundle -> compare ->
worktree_remove (always) -> report written. Any non-zero step skips to worktree_remove; the outcome becomes
cleanroom_failed.
