# MG-758 authored mock scripts (`mg.auto.mock_script/1`)

What this is: authored mock-provider scripts for the autonomy loop tests.
How to run it: nothing to run here; the autonomy loop tests read them (run with `ctest --preset
windows-msvc-release`).

Deterministic mock-provider scripts for the autonomy loop tests (`core.r6_auto_loop_mock_scripts`,
`core.r6_auto_loop_draft_only`): good_plan, refusal, malformed_mgl, breaking_repair, regressing_repair. Each names its
expected outcome and step sequence under `expect`. The mock is a test fixture only (label `mock`, 0 USD, nothing sent);
its replies are never model results. Format: specs/758-mg-758-autonomous-production-loop-controller/contracts/autonomy-loop.md.
