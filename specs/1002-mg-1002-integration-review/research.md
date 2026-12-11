# Research: MG-1002

- R1 Script form. Decision: `cmake -P` with git subprocesses. Rationale: plan entry names cmake/integration_review.cmake;
  CMake-only tooling rule; git is the source of truth. Alternative: mg_repo_check check (rejected: checks start no
  process, and this review must call git).
- R2 Read-only guarantee. Decision: only rev-parse, merge-base, rev-list, diff, log, cherry, cat-file; the tests take a
  snapshot of `git for-each-ref` and `git status --porcelain` before and after each run and compare. Alternative:
  trusting code review (rejected: not testable).
- R3 Cherry-pick recognition. Decision: `git cherry <candidate> <restricted> <base>` (a `-` line means an equivalent
  change exists in the candidate) plus `(cherry picked from commit <sha>)` lines in candidate commit messages.
  Rationale: picks made without `-x` are still seen. Alternative: trailers only (rejected: misses silent picks).
- R4 Allowed paths. Decision: exact file or folder prefix ending `/`; changes from `git diff --name-status -M
  <merge-base> <candidate>`, a rename counts both old and new paths. Alternative: globs (rejected: not needed; plan
  entries name files and folders).
- R5 Semantic review list. Decision: intersection of files changed pin..base and pin..candidate (first parent side
  excluded by using the merge base with the pin). Informational only.
- R6 Restricted ancestors. Decision: `git rev-list <candidate> ^<base> ` intersected with `git rev-list <restricted>
  ^<base>`; any element is RESTRICTED. A merge of the restricted branch therefore shows all its commits.
