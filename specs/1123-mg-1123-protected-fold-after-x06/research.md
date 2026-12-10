# Research: MG-1123

## R1 Resolving folded files
- Decision: one `git cat-file --batch` child process per verifier run.
- Rationale: the count record requires resolution from git objects; a batch process is one child for all rows.
- Alternatives: libgit2 (rejected: new dependency); working tree (rejected: files are deleted).

## R2 Licence texts after the fold
- Decision: marker-delimited byte-exact blocks with sha256 in the marker; install extracts and verifies.
- Rationale: the owner approved folding "complete" into the notices; packages must still ship full licence files (LGPL obligations).
- Alternatives: keep separate files (rejected: owner's words); ship the whole notices file as the licence (rejected: original file names expected by the install layout).

## R3 dependencies.json target
- Decision: `resources/licenses/dependencies.json`.
- Rationale: MG-1113's resource convention; out of the count's scope (`.json` outside `docs/`).
- Alternatives: `tools/repo_check/data/` (rejected: the product's package metadata also refers to it).
