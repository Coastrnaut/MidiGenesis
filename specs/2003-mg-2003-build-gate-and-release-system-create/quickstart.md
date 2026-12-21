# Quickstart: MG-2003

`ctest --preset agent-ninja-release -R "^governance\.hashed_files_lf$"` prints the success line of
[contracts/hashed-files-lf.md](contracts/hashed-files-lf.md).

An existing Windows checkout keeps its files as they are until they are written again. To renew them in a clean tree:
`git rm --cached -r -q docs/lab scripts/experiments`, then `git reset --hard -q`.
