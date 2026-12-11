# Quickstart: validating RP-200

Run from the research worktree in Git Bash. F = docs/lab/research-review-audit/rp-200/f0-receipt-review.md

1. Row count: `grep -cE '^\| (1[0-2]|[1-9]) \|' $F` -> 12 in the rows section; `grep -c '^| 13 |' $F` -> 1.
2. No prose closure: every line with `| PASS |` also contains a 64-hex sha256 (`grep '| PASS |' $F | grep -vcE '[0-9a-f]{64}'` -> 0).
3. Reported state: `grep -c 'BLOCKED-UNKNOWN' ` in the rows section -> 3; FAIL in that column -> 9.
4. Counts line equals a recount of the Verdict column.
5. Handoff: every id in the Predecessors column appears in `specs/rp-200-12-f0-sub-check/handoff-engineering.md`.
6. Scope: `git diff --stat <base>..HEAD` lists only docs/lab/research-review-audit/rp-200/ and specs/rp-200-12-f0-sub-check/.
7. For a landed receipt: `git show <commit>:<path> | sha256sum` equals the table value.
