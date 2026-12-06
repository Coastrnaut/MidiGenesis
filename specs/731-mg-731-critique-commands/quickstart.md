# Quickstart: MG-731
1. `midigenesis_ws studio critique run --project P --json` → exit 0, critic independent, basis "diagnostic, not quality", thresholds, report.
2. Run it again → the same `report` bytes; `studio critique list --project P --json` → two records.
3. `studio critique run --critic role --provider mock:script.json --project P --json` → state staged, provider_class mock, main head unchanged.
4. `studio critique run --critic role --project P --json` → exit 7 `studio.critique.provider_required`.
5. Tests: `ctest --preset windows-msvc-release -R "^(core\.r6_studio_critique_run|cli\.r6_studio_critique)"`.
