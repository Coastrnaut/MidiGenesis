# Research: Clean-room rebuild check

## Decision: detached git worktree, removed afterwards

- **Rationale**: a worktree gives a fresh source tree of exactly the commit without a second clone; `--detach` creates
  no branch; `git worktree remove --force` plus `prune` leaves no administrative entry (clarification Q1).
- **Alternatives**: `git archive` export (no .git, so the CLIs' source commit stamp would be missing); a second clone
  (slower, network-free but duplicates the object store).

## Decision: compare canonical content bytes, environment by field

- **Rationale**: MG-791 already separates content from environment; byte identity of the content part is the claim
  (Lamb and Zacchiroli 2022, doi:10.1109/MS.2021.3073045). Environment differences are expected (times, host, paths,
  binary hashes; clarification Q4) and are listed for audit only.
- **Alternatives**: comparing raw run folders (every timestamp would be a difference); comparing only the content roots
  (a mismatch could not be located).

## Decision: first differing offset as the common-prefix length

- **Rationale**: simple, exact and stable; the content files are canonical so offsets are reproducible.
- **Alternatives**: line/column (only meaningful for text; MIDI files are binary).

## Decision: build through the committed presets, Release only, 8 jobs, below-normal priority

- **Rationale**: clarification Q3 and the CLAUDE.md shared-CPU rule; the build preset is taken from the evidence build
  record so the clean room builds what the evidence build built.
- **Alternatives**: a fixed preset (would drift from the record).

## Sources

- Lamb, C. and Zacchiroli, S. (2022). Reproducible Builds: Increasing the Integrity of Software Supply Chains. IEEE
  Software 39(2). doi:10.1109/MS.2021.3073045.
- Peng, R. D. (2011). Reproducible Research in Computational Science. Science 334(6060). doi:10.1126/science.1213847.
