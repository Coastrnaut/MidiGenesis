# Contract: test-select (MG-1036)

## mg_repo_check test-select
```
mg_repo_check test-select --map FILE --listing JSON --changes FILE --out DIR --source-root DIR [--max-changes N]
mg_repo_check test-select --check-map --map FILE --listing JSON
mg_repo_check test-select --verify --selection DIR --junit FILE [--junit FILE ...]
mg_repo_check test-select --self-test
```
- Select: writes DIR/selection.txt, DIR/selected.txt and DIR/run.txt (removed first); last line
  `test-select: OK verdict=<v> selected=<n> run=<n> changes=<n>`; `--build-root` excludes build-tree paths from
  declared inputs; `--no-smoke` leaves the smoke set out of run.txt. Exit 0 for any verdict; 2 on input error (unreadable map,
  listing or changes; malformed map line, with `<file>:<line>`).
- Full-gate reasons: `unknown path <p>`, `mapped full <p> (map:<line>)`, `stale map row map:<line> (<selector>)`,
  `too many changes <n> > <max>`.
- Declared inputs: command args, ENVIRONMENT values (value after `=`, `;`-split), WORKING_DIRECTORY; a value counts
  when it is a path strictly below `--source-root` (required: the listing does not name the source tree).
- Check-map: exit 1 with `stale map row map:<line>` for each non-`full` row whose selector matches no listed test;
  last line `test-select check-map: OK rows=<n>` on success.
- Verify: exit 0 only for aggregate `pass`; 1 for `fail` or `incomplete`; 2 input error.
- Self-test: `test-select self-test: OK (<n> cases)`.

## cmake/test_select.cmake
```
cmake -DSOURCE=<repo> -DBUILD_DIR=<build> [-DCONFIG=Release] -DOUT=<dir> -DREPO_CHECK=<mg_repo_check>
      [-DBASE=<rev>] [-DMAP=<file>] [-DSMOKE=ON|OFF] [-DMAX_CHANGES=200] [-DDRY_RUN=ON] [-DJOBS=8] [-DCTEST=<ctest>]
      -P cmake/test_select.cmake
```
Steps each run: remove OUT/selection.txt, selected.txt, changes.txt, listing.json, junit-*.xml; compute changes (git);
write listing (`ctest --show-only=json-v1`); run test-select; refuse when run.txt is empty; unless DRY_RUN run one
ctest (`--tests-from-file run.txt`, or `-L ^tier_gate$` on full-gate) with `--output-junit OUT/junit-1.xml`; run verify
(OUT/verify.txt). Prints `test_select: <verdict> ... aggregate=<a>` and exits
non-zero when the verify aggregate is not pass or on any refusal (`test_select: REFUSED <why>`).

## CTest
- `governance.r8_test_select_selftest`: `test-select --self-test`.
- `governance.r8_test_select_fixture`: tests/governance/r8/test_select.cmake (prints `test_select_fixture: OK`;
  `SKIPPED:` when git is missing).
