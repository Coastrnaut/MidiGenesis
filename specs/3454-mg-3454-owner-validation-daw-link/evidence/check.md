# Check: owner validation guide

Run on 2026-12-12 on branch `chore/lane-d-cleanup`.

| Check | Before | After |
|---|---|---|
| `docs/guides/daw-compatibility` in `docs/lab/owner/owner-validation.md` | 1 | 0 |
| The named page is tracked (`git ls-files`) | no | yes, `docs/lab/reference/guides/daw-compatibility.md` |
| `git diff --numstat` of the guide | - | 1 added, 1 removed |

The only digests of this guide in the repository are in a dated inventory and in two ledger records (MG-299 and MG-351,
`real_validation` evidence). The ledger digest (`00de9877f349...`) already differed from the file before this change, and no
check compares it. The ledger was not edited.

No build and no CTest was run. For the batch gate: `governance.owner_scripts`, `governance.owner_walkthrough` and `^docs\.`.
