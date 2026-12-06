# Quickstart: MG-671

1. Build Release; `ctest --preset windows-msvc-release -R "^(core\.r6_recurrence_ceiling|core\.r6_campaign_guards|cli\.r6_campaign_guard_flag)"` -> 3 pass.
2. `midigenesis campaign tests/cli/fixtures/r6_campaign_guard.json --dir out/g-on` and with `--guard off --dir out/g-off`;
   compare `jobs/*/result.json` `guard.state`, `guard.flaggedTotal`, `guard.selected.overCeiling`.
