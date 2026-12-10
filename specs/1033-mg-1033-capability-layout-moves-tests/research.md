# Research: MG-1033

## R1 Blocker search
- Decision: a folder is blocked when a tracked active record names any of its files with a hash or as a governed
  entry: `tests/fixtures/pins-manifest.json` (paths and globs), `tests/governance/dispositions.json` (mutation groups),
  `tests/governance/r8/source-paths-allow.tsv`, `tests/r6/recorded-archives.json`, `tools/ledger/repath.cpp`
  registration paths, and research-owned checked guides under `docs/lab/reference/`. `specs/`, `docs/` (other than the
  checked guides) and `.autonomy/ledger.json` notes are history and do not block.
- Rationale: same rule as MG-1029 (spec clarification 2); editing a pin or a disposition row would change a governed
  record outside this feature.
- Alternatives: move and regenerate the pins manifest with a reason (rejected: a pin change needs its own reason and
  review; listed as later work).

## R2 Consumer search
- Decision: `git grep` over `cmake tools tests scripts .github src` and every `CMakeLists.txt` for the old folder as
  `tests/<old>` and in its relative forms (`r6/<name>`, `r7/<name>` after `${CMAKE_CURRENT_SOURCE_DIR}/`); each hit is
  updated, comments included. Fixture folders with the same tail (`tests/fixtures/r7/smf`) are not references.
- Rationale: relative forms (`${CMAKE_CURRENT_SOURCE_DIR}/r6/multikey`) were missed by a plain `tests/` search.

## R3 Test list comparison
- Decision: `ctest -N` names sorted and diffed; `--show-only=json-v1` properties of moved tests compared after
  replacing old with new folder paths in command arguments; equal means no other difference.
- Moved tests: every test whose command, working directory or registration file names a moved folder, plus tests
  registered from moved `.cmake` files (found from the json `backtrace` file list).

## R4 Catalog origin
- Decision: one row per new folder in `catalog_taxonomy.tsv`: `reg:<new>/<TAB><capability><TAB><r6|r7>`; the catalog's
  longest-prefix rule then keeps the origin. Rows for folders registered from `tests/cli/CMakeLists.txt` do not change
  the registration file and need no row; added anyway only where the moved folder registers tests itself.

## R5 Mutant
- Decision: plant a changed expected string in one moved test's script in a scratch copy of the build's command (not a
  committed change): run the moved `cli.r7_smf_*` style test with a wrong pass pattern or a modified copy of the
  script and confirm failure; record the command and output in `evidence/negatives.txt`.

## R6 Check implementation
- Decision: a CMake `-P` script (as `source_paths.cmake`), reading the move map and scanning text files with a walk
  that prunes `.git`, `.claude`, `build`, `node_modules`, root `out` and `r6-holdout*` (any case) before descending.
- Rationale: matches the MG-1029 check family; no new tool code.
