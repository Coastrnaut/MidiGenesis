# Research: RP-170

## R1 History extraction
- Decision: `git log origin/main -n 2000 --no-merges --numstat --format=<sentinel>%H|%P|%ad|%s` with `-M` rename detection, plus `--diff-filter` flags from `--name-status` to drop A/D/R.
- Rationale: one pass yields per-file added/deleted lines and status; numstat gives lines per re-pin.
- Alternatives: libgit2/pygit2 (not stdlib), per-commit `git show` (slow).

## R2 Hash-only test file diffs
- Decision: for modified files under `tests/` that are not otherwise fixture-class, fetch `git show -U0 <sha> -- <path>` and accept the file as hash-only when every removed/added line, after replacing runs of 16+ hex digits with a token, pairs up identically.
- Rationale: matches "diff only changes hex hashes" and ignores whitespace-neutral reorderings poorly but conservatively (undercounts).
- Alternatives: semantic C++ parsing (overkill).

## R3 Feature branches
- Decision: for each merge commit M on the first-parent line of origin/main, branch commits = `git rev-list M^2 ^M^1`.
- Rationale: standard definition; equals the commits the merge brought in.

## R4 Failed gates
- Decision: regex over subject and body for `gate (fail|failed|red)|failed gate|re-?gate|second gate|gate failure`; a re-pin is post-failed-gate if its own message matches or one of the 5 preceding first-parent-order commits matches.
- Rationale: no machine gate log in git; messages are the only durable trace. Undercount acknowledged.

## R5 Trigger attribution
- Decision: subsystem = `src/<dir>` (or `scripts`, `tests`, `docs` top dirs) of non-fixture files in the same commit; for separate re-pin commits, the nearest earlier non-fixture commit in the same branch (or, outside branches, the previous commit on first-parent order).

## R6 Time cost
- Decision: separate re-pin commit 10 min, co-changed re-pin event 2 min, post-failed-gate re-pin adds 30 min (share of an extra gate cycle). Stated as assumptions, adjustable.
