# MG-506 Variant ranking - evidence (worktree agent, not a gate record)

Spec Kit: specs/506-mg-506-variant-ranking (specify, clarify, plan, checklist, tasks, analyze, implement, converge).
Converge appended T012 (a target-band criterion in the panel); done.

| Log | What it shows |
|---|---|
| configure.log | re-run of `cmake --preset windows-msvc` to pick up the new sources |
| red-phase-build.log, red-phase.log | build with stub definitions (the first attempt failed on a missing `<algorithm>` include in the test, fixed); `core.variant_ranking` and `test_variant_ranking_panel` FAIL; source revision on the first line of red-phase.log |
| build-release.log, ctest-release-targeted.log | Release build; `core.variant_ranking`, `test_variant_ranking_panel`, `oracle.multiobjective_ranking`, `test_ranking`, `test_diversity` (and `test_diversity_search`), `test_preference_model`, `core.preference_feedback`, `core.compare_metrics` (9/9) |
| build-release-converge.log, ctest-release-converge.log | after converge task T012 (2/2) |
| core-build-release.log, ctest-core-release.log | Qt-free core preset in Release, all five MG-502..506 core checks (5/5) |
| research-check.log | S894 registered |
| ux-capability-check.log | capability map: 0 orphans, 0 stale |
| ctest-governance-docs.log | `ctest -R "^(governance|docs)\."` on the final branch state (all five features) |

Measured in the core check on this host: 64 candidates with variety 0.3 ranked in about 100 ms (single runs; not a
performance claim beyond this fixture).

During implementation the panel test first flagged its own spoken name "nothing is approved" while scanning for approve
controls; the scan now checks button labels (the actions), not descriptions.

What the fixtures are: scripted candidates (mock flag set) and choices entered by the test as the person. The ranking
writes nothing and approves nothing; no provider was contacted.

Not run / not claimed: Debug build (lead gate and CI), full suites, screen-reader session, human walkthrough.
Configure logs: local user-profile paths replaced by `<user-profile>/`.
