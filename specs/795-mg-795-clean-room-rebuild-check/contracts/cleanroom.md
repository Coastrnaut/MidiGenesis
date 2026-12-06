# Contract: `evidence.py cleanroom`

```text
python -I scripts/experiments/evidence.py cleanroom --reference BUNDLE (--candidate BUNDLE | --commit SHA [--dev-bin DIR])
                                                    [--report-dir DIR] [--root DIR]
```

| Situation | Exit | stdout |
|---|---|---|
| comparison done (any verdict) | 0 | report JSON (`outcome`: identical, content_differs, invalid_bundle, cleanroom_failed) |
| missing `--reference`, both or neither of `--candidate`/`--commit`, `--dev-bin` without `--commit` | 2 | none; one `error:` line on stderr |
| a bundle path missing or not a zip | 3 | none |
| a bundle without a valid `bundle-manifest.json` | 5 | none |

Verdict rules:

- `invalid_bundle`: MG-791 `verify` of either bundle gives `bundle_mismatch`; content is not compared.
- `identical`: both content roots equal and every `content/` entry byte-identical in both zips.
- `content_differs`: at least one `content/` entry differs (offset = common prefix length) or exists on one side only.
- `cleanroom_failed`: a step of the clean room (worktree_add, configure, build, run_all, or a missing candidate bundle)
  exited non-zero; `failed_step` names it and `steps` carries its exit code.

Environment differences (`environment/` entries) are listed with the dotted names of the differing JSON fields and
never change the verdict.

Clean-room guarantees: `git worktree add --detach` only (no branch, commit, tag); the worktree is removed with `git
worktree remove --force` and `git worktree prune` in every case; the main checkout state (HEAD, branches, worktrees,
`git status --porcelain`) is recorded before and after and compared (`main_checkout.unchanged`).

Files: `cleanroom-report.json` (sorted keys, two-space indent, LF) and `cleanroom-report.md` in the report folder
(default `out/cleanroom/<run-id>-report/`, compare mode `out/cleanroom/compare-report/`), written atomically.
Offline; never reads out/r6-holdout.
