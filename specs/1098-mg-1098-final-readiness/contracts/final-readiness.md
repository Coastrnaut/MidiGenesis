# Contract: cmake/final_readiness.cmake

```
cmake -DMODE=lineage     -DSOURCE=<checkout> -DEVIDENCE=<dir> -DLEDGER=<mg_ledger> -P cmake/final_readiness.cmake
cmake -DMODE=integration -DSOURCE=<checkout> -DEVIDENCE=<dir> -DBASE=<ref> -DREVIEW=<review.json> -DGATE_MANIFEST=<file> -P ...
cmake -DMODE=ci          -DSOURCE=<checkout> -DEVIDENCE=<dir> -DRUNS=<win.json;linux.json;macos.json> -P ...
cmake -DMODE=signoff     -DSOURCE=<checkout> -DEVIDENCE=<dir> -DFILE=<signoff or owner authorization json> -P ...
cmake -DMODE=handoff     -DSOURCE=<checkout> -DEVIDENCE=<dir> -DBINARIES=<path;...> -DCOMMANDS=<file> -P ...
cmake -DMODE=record      -DSOURCE=<checkout> -DEVIDENCE=<dir> -DREPO_CHECK=<mg_repo_check> -P ...
```
- Each bind mode prints `final_readiness: bound <area>/<kind> <status>`; refusals print `final_readiness: REFUSED
  <reason>` and exit 1; usage errors exit 2.
- handoff: writes `protocol_handoff.json`, then the content check; a forbidden key prints `final_readiness: REFUSED
  handoff key <key>` and deletes nothing (the file stays for inspection, marked refused).
- record: exit code of the evaluation with `--action merge` (1 unless `authorized: merge`); writes readiness.txt.
- No mode merges, tags, pushes or writes into SOURCE.

CTest: `governance.r8_final_readiness` (`final_readiness_fixture: OK`; SKIPPED without git).
