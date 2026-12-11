# Research: MG-1003

## R1 Citation commit
- Decision: `git rev-list <rev> -- <folder>` (newest first), take the first commit where `git ls-tree <c> -- <folder>`
  is non-empty; bounded to the first 50 touching commits.
- Rationale: matches Clarification 1; skips the deleting commit; deterministic.
- Alternatives: `git log -1` (would pick the deleting commit); first-parent only (misses records added on merged
  branches through ordinary merges, which are reachable).

## R2 Reachability vs presence
- Decision: presence by `git cat-file -e <c>^{commit}`; reachability by `git merge-base --is-ancestor <c> <rev>`.
  Absent object -> `SPEC_UNAVAILABLE` (checked first); present but not an ancestor -> `SPEC_UNREACHABLE`.
- Rationale: AC02 says object presence alone is not ancestry; AC03 needs unavailable reported distinctly.

## R3 Digest
- Decision: `git cat-file blob <c>:<path>` raw bytes, SHA-256 via sha256.h.
- Alternatives: Git blob id (SHA-1, not the project's digest; kept as `blob` field for reviewers).

## R4 No network
- Decision: prefix every call with `-c protocol.allow=never` (blocks every transport, including lazy fetch of a
  partial clone) and never call fetch/pull/clone.
- Alternatives: environment GIT_NO_LAZY_FETCH (runGit has no env parameter; config flag is sufficient).

## R5 Census
- Decision: `git ls-files` under the scanned roots (or a `--files` list for tests); a reference is literal `specs/` on
  a line whose first non-blank characters are not `//`, `#`, `*` or `/*`; compare with the declared list.
- Rationale: static and fast; indirect readers are MG-1006's job (dynamic trace), so the list carries
  `complete: false`.

## R6 Tests on disposable repositories
- Decision: CMake drivers create repositories under the build tree with local identity, a minimal ledger
  (`.autonomy/ledger.json` with a few features) and spec folders; shallow clone through `git clone --depth 1
  file://...` (local file transport only in the test setup, not in the tool).
- Note: `protocol.allow=never` in the tool makes the tool itself unable to use even `file://`.
