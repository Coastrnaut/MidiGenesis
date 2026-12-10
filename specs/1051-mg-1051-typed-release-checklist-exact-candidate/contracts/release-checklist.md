# Contract: release-checklist (MG-1051)

```
mg_repo_check release-checklist --validate [--checklist FILE]
mg_repo_check release-checklist evaluate --checklist FILE --evidence DIR --candidate SHA40 --tree-clean yes|no
                                [--git-dir DIR] [--action merge|release|tag] [--tag NAME]
mg_repo_check release-checklist --self-test
```
- validate: `release-checklist: valid areas=15 kinds=<n>` (exit 0); defects `checklist: <problem>` (exit 1); unreadable
  2. Default checklist `tools/release/checklist.json` under --root.
- evaluate output: `area <id> <status>` + indented `uses <file>` / `reason <text>`; `reject <file>: <reason>`;
  `tags: <n> found` / `tags: not checked`; `tag <name> authorized|UNAUTHORIZED`; `note: recorders are declared, not
  authenticated`; `verdict <blocked|complete|incomplete>`; `decision <authorized: a | HOLD (why)>`; last line
  `release-checklist: verdict=<v> decision=<d>`. Exit 0; 2 on input error (bad candidate, unreadable or invalid record
  naming the file, unknown area/kind); with `--action`: exit 1 unless the decision is `authorized: <action>`.
  Never writes anything.

## cmake/release_candidate.cmake
```
cmake -DMODE=bind -DSOURCE=<checkout> -DEVIDENCE=<dir> -DAREA=<id> -DKIND=<kind> -DSTATUS=<status>
      [-DFILES=<abs;...>] [-DATTEMPTS=1] [-DRERUN_PASS=OFF] [-DRECORDED_BY=engineering] [-DNOTE=..] -P ...
cmake -DMODE=evaluate -DSOURCE=<checkout> -DEVIDENCE=<dir> -DREPO_CHECK=<exe> [-DCHECKLIST=..] [-DACTION=..] -P ...
```
bind: HEAD, cleanliness; refuses technical_pass/human_observed from a dirty tree (`release_candidate: REFUSED`);
copies FILES into `<EVIDENCE>/<area>-<kind>-<n>/`, writes `<EVIDENCE>/<area>-<kind>-<n>.json`; prints
`release_candidate: bound <area>/<kind> <status> candidate=<sha>`. evaluate: runs the subcommand with HEAD, tree state
and `git rev-parse --git-common-dir`; exit code passed through. Neither mode changes the checkout.

## CTest
`governance.r8_release_checklist_selftest`, `governance.r8_release_checklist_data` (validate real file),
`governance.r8_release_candidate` (tests/governance/r8/release_candidate.cmake, `release_candidate_fixture: OK`,
SKIPPED without git).
