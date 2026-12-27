# Research: MG-1836

## R1 Path matching
- Decision: same path relative to the worktree root (Clarifications Q1), matching `mg_evidence backup --from <worktree>`
  (MG-1807 keeps relative paths).
- Alternatives: hash anywhere in the backup (needs a full backup scan; deferred to a later id).

## R2 Where the guard lives
- Decision: mg_repo_check subcommand plus a CMake cleanup script, as the test name `repo_check.` suggests.
- Rationale: the check is read-only (repo_check convention); removal stays in the script.

## R3 Index reading
- Decision: header exactly `path,sha256,bytes`; 64 lowercase hex; bytes decimal; anything else is a malformed index
  (exit 2, named) — the MG-3456 writer produces exactly this.
