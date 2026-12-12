# Quickstart: MG-1086

Build `mg_ledger` (agent preset through the build token), then run the targeted tests through the test token:

```
ctest --preset agent-ninja-release -R "^governance\.r8_spec_(lifecycle|history)_" -j 8 --timeout 900
```

Expected: `governance.r8_spec_lifecycle_merge` (AC04: retired after ordinary merge, cited ancestor kept after branch
deletion, squash case blocked), `governance.r8_spec_lifecycle_delete` (AC06: plan = dry-run = staged deletion, only
spec files removed, block codes), `governance.r8_spec_lifecycle_refusal` (owner rule: every unauthorized apply exits
3, real tree unchanged) pass, and MG-1003's four spec-history tests still pass.

Real waves (after X06 and an owner amendment only): map citations, `status`, `plan` per wave, `dry-run`, commit the
owner's authorization record naming the plan digest, `apply`, review `git diff --cached`, commit, merge without squash,
`status` again (all retired, 0 blocked). Not run by this feature.
