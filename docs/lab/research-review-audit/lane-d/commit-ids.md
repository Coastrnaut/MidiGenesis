# RP-291: commit ids in research frozen text after the 2026-12-05 history rewrite

Research, 2026-12-12 (EST), branch research/clean-d from 130dbf97c; reference `origin/main` 6ffe60140. Read-only check:
no file in this list was edited.

## Result in words

Every commit id in the research-owned frozen and generated files named by RP-187 now points to a commit that is part of
main's history. RP-187 (2026-12-05) re-pointed them, and the owner's same-day direction re-pointed the frozen files too.
Nothing is left to re-point, and no recorded hash needs refreshing. The commit map RP-187 used was kept by engineering
outside the repository; research no longer needs it (engineering ask LD-07 in [engineering-asks.md](engineering-asks.md)).
The in-repository `id-map.json` under engineering's plan folder is a different map (feature ids, not commit ids) and is
not part of this item.

## Counts

A "commit-like token" is a run of 7 to 40 lowercase hexadecimal characters with at least one letter and one digit, not
touching other letters or digits. Each was looked up with `git cat-file -t`; commits were then tested with
`git merge-base --is-ancestor <id> origin/main`.

| File | Tokens | Commits on main | Commits not on main | Other objects (blob or tree) | Not found |
|---|---:|---:|---:|---:|---:|
| docs/lab/round6/experiments-r6.md | 2 | 2 | 0 | 0 | 0 |
| docs/lab/round6/ledger-proposal.json | 12 | 12 | 0 | 0 | 0 |
| docs/lab/paper/preregistration.json | 1 | 1 | 0 | 0 | 0 |
| docs/lab/paper/exp/x8-plan.md | 3 | 1 | 0 | 0 | 2 |
| docs/lab/round6/prompts.md | 15 | 15 | 0 | 0 | 0 |
| docs/lab/round6/round6-plan.md | 13 | 13 | 0 | 0 | 0 |
| docs/lab/round6/tools/** (10 files with ids) | 40 | 40 | 0 | 0 | 0 |
| docs/lab/paper/ledger.json | 67 | 57 | 1 | 8 | 1 |

The "not found" and "not on main" tokens are not stale commit ids:

- `x8-plan.md`: `d5590d71` and `69333a75` are the first characters of the sha256 of two program files (line 17-18),
  not commits.
- `ledger.json`: `5baf8771c9354e0a` is the first part of a sha256 of `evidence-register.json`; `8555d5e46` is a commit
  on research/paper that is not merged into main; the 8 other objects are blob and tree ids cited as
  `blob:<id>@<rev>` locators.

## Frozen files unchanged

`git diff 130dbf97c -- docs/lab/round6/experiments-r6.md docs/lab/round6/ledger-proposal.json
docs/lab/paper/preregistration.json docs/lab/paper/exp/x8-plan.md docs/lab/round6/prompts.md
docs/lab/round6/round6-plan.md docs/lab/paper/ledger.json` is empty at this lane's head.
