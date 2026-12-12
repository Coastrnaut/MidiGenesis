# Contract: candidate-checks (MG-1052)

```
mg_repo_check candidate-checks trace --trace FILE [--out FILE]
mg_repo_check candidate-checks mutation --coverage FILE [--critical FILE] [--out FILE]
mg_repo_check candidate-checks performance --summary FILE [--targets FILE] [--baseline-tests JSON
              --candidate-tests JSON] [--retired FILE] [--out FILE]
mg_repo_check candidate-checks --validate-data [--critical F] [--targets F] [--retired F]
```
Defaults for --critical/--targets/--retired: tools/release/*.tsv under --root. Finding lines: `blocker <text>`,
`not_run <text>`, `miss <kind>/<step> median=<m> target=<t>`, `met ...`, `skipped-tests <n>`. Last line
`candidate-checks <mode>: status=<status> ...`. Exit 0 when a status was derived (any status), 2 on input error;
`--validate-data` prints `candidate-checks data: OK critical=<n> targets=<n> retired=<n>` (exit 0) or defects (exit 1).

```
cmake -DSOURCE=<checkout> -DWORK=<dir outside> -DREPO_CHECK=<exe> [-DCOMMIT=HEAD] [-DCONFIG=Release]
      [-DGENERATOR=..] [-DMAKE_PROGRAM=..] [-DCONFIGURE_ARGS=a;b] [-DTEST_REGEX=..] [-DEXTRA_REMOVE=p;q]
      [-DBUILD=ON] [-DTEST=ON] [-DEVIDENCE=<dir>] [-DGIT=..] -P cmake/disposable_candidate.cmake
```
Prints `disposable_candidate: status=<s> trace=<WORK>/trace.tsv` and, when bound, the MG-1051 bind line. Refuses
(`disposable_candidate: REFUSED`) a WORK inside SOURCE or an unknown commit. Exit 0 whenever a status was derived.
