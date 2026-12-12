# Quickstart: validating MG-1168

1. `ctest --preset windows-msvc-release -R "^governance\.header_comments"` passes.
2. Remove a comment above a public function in a scratch copy: the check fails naming file, line and function.
3. `mg_repo_check --list-commands` and `mg_repo_check --help` show the same descriptions.
4. Pinned files: `git diff --stat` over the pinned set is empty.
