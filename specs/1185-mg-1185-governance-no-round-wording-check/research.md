# Research: MG-1185

## R1. Where the check lives
- **Decision**: a `--check` mode of `mg_repo_check round-wording` (MG-1184), reusing its matcher, allow-list union and
  registration-path read. **Alternatives**: a separate subcommand (two copies of the rules; rejected by FR-006).

## R2. Ratchet file
- **Decision**: `docs/lab/history-words/engineering-ratchet.tsv`, rows `area\tlive_lines\tlive_paths`, `#` comment
  lines allowed (first line `# commit <sha>` of the measurement). Initial values = MG-1184's `--write-baseline` on the
  merge tree. An area present in the tree but missing from the file counts as allowed 0.

## R3. "Only goes down"
- **Decision**: `--base REV` reads the base ratchet with `git show REV:docs/lab/history-words/engineering-ratchet.tsv`
  and fails when any value in the working file is higher, or an area row was added with a value above 0. CTest passes
  the base from the environment variable `MG_ROUND_RATCHET_BASE` (gates and CI set the merge base with main); when it
  is unset the base is `HEAD`. A base without the file (first introduction) skips this rule.

## R4. "New lines first"
- **Decision**: lines in files changed against the base (`git diff --name-only REV`) are printed first, then the rest;
  this needs no second inventory of an old tree. **Alternative**: diff two inventories (slow; rejected).

## R5. Stale allow-list rows
- **Decision**: a row covering no tracked match is printed as `stale allow-list row: <kind> <value>` (warning, exit
  unaffected).
