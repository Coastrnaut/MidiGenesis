# Research: MG-858 release tools port

## Program starts
- Decision: CMake script drivers start git, gh, cmake, ctest and the probe; `mg_repo_check` reads their output files.
- Rationale: MG-836 rule (the C++ program starts no process) and the owner's portable rule (execute_process only).
- Alternatives: reading git objects directly (pack index parsing, worktree `.git` files) for commit existence:
  rejected, more code and not the same lookup as `git cat-file -e`.

## Commit existence
- Decision: two-pass driver (`revisions` mode prints the shas to look up, then `--known-commits`).
- Rationale: identical to the script's per-revision `cat-file -e <sha>^{commit}`; also covers unreachable objects.
- Alternatives: `git rev-list --all` list: misses dangling commits, large file.

## Regex semantics of the scans
- Decision: literal-first matchers with Python `\b`, `\s` and ASCII case-insensitive matching (batch header).
- Rationale: std::regex has no Unicode classes and is slow on 185 MB; the terms and key prefixes are ASCII.
- Alternatives: std::regex per line (slow, wrong `\b` on UTF-8); a regex library (not allowed: no new dependency).

## Quality harness
- Decision: `quality-gate negative` mode reproduces the 13 unittest cases in-process with the same needles.
- Rationale: "no harness stays in Python"; one process reads the tree once.

## Report strings
- Decision: the evidence strings of T10/T11 and the summary header name `mg_repo_check quality-gate scan`/`run`.
- Rationale: the old script no longer exists; verdicts unaffected; `check` keeps the report and summary in sync.
