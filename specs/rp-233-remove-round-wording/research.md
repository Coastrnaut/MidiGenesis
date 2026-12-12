# Research: wave 4 decisions

- **Decision**: measure with `wording.py` plus allow-list blanking (file, folder and name rows; registration paths).
  **Rationale**: the C++ check cannot be run (no binaries in this lane); `wording.py` documents itself as its
  emulation. **Alternatives**: running `mg_repo_check round-wording` (refused: no binaries).
- **Decision**: rank candidates by "rewordable" lines (hits left after blanking ids, paths, code spans and quotes).
  **Rationale**: most raw hits are ids such as R6-230 or OD-R8-16 that must stay; ranking by raw hits would pick
  files that cannot improve. **Alternatives**: raw count (rejected).
- **Decision**: reuse the waves 1-3 name mapping (Round 8 -> reengineering backlog / engineering master plan; Round 7
  -> the platform and tooling work; Round 6 -> the experiment work; Round 5 -> MG-612..643).
  **Rationale**: one vocabulary across waves. **Alternatives**: "cycle N" everywhere (rejected: numbers carry no
  meaning for a new reader).
- **Decision**: edits only on files present and identical on origin/main (PM scope addition), mirrored by applying
  the same patch on `research/clean-research-c1`. **Rationale**: the rewording must reach main.
- **Decision**: RP-234/RP-237 as proposals with reader counts from `git grep -l -F <path>` over the whole tree
  (holdout paths excluded). **Rationale**: renames need engineering's paired change and a gate.
