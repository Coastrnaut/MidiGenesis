# Quickstart: MG-1051
1. Build mg_repo_check (token). 2. `ctest ... -R "^governance\.r8_release_"` (test token): three tests pass.
3. Validate: `mg_repo_check release-checklist --validate` prints `valid areas=15`.
4. On a candidate checkout: bind the gate log (`-DMODE=bind -DAREA=tests_build -DKIND=gate_manifest
   -DSTATUS=technical_pass -DFILES=<gate log>`), then `-DMODE=evaluate`; expect `verdict incomplete` and `decision HOLD`
   until all areas and an owner authorization exist.
