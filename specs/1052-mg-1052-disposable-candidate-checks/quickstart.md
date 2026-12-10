# Quickstart: MG-1052
1. Build mg_repo_check (build token); run `ctest ... -R "^governance\.r8_(candidate_checks|disposable_candidate)"`
   (test token): three tests pass.
2. Release operator, after the paid window, on a clean candidate checkout:
   `cmake -DSOURCE=<checkout> -DWORK=<outside> -DREPO_CHECK=<exe> -DEVIDENCE=<evidence> -P cmake/disposable_candidate.cmake`
   then `release_candidate.cmake -DMODE=evaluate`: area native_kit uses the candidate_run record.
3. Mutation and performance: run MG-1009 `coverage-denominator` / `timing-summary`, then
   `candidate-checks mutation|performance`, and bind the report with `release_candidate.cmake -DMODE=bind
   -DKIND=mutation_map|performance -DSTATUS=<status printed>`.
