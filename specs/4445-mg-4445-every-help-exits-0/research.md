# Research: Every --help prints to the output and exits 0

- **Decision**: record the work of MG-4144 as it stands; build nothing. **Rationale**: its check asks every command of the
  three lists, which is more than AC-1 wants. **Alternative**: a second check for this id; it would repeat the first.
- **Decision**: no planted fault is run. **Rationale**: decision 494, outside the five risk areas. **Alternative**: build
  with one command that returns 2; a reader can see the comparison in the check instead.
