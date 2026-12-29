# Research: MG-4759

- **Decision**: prepare all, replace in order, put back on failure. **Rationale**: no common file system replaces two names in one
  step; preparing first removes the usual causes (disk full, no right to write) before anything changes.
- **Decision**: keep a copy of each earlier file until the set is in place. **Rationale**: only a copy can be put back, and if that
  fails the person still has it.
- **Alternatives considered**: write the project first and the plan second (moves the fault to the project); a journal that a later run
  repairs (a new stored state for two commands).
