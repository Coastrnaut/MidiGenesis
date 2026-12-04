# MG-646 (R6-006) evidence: per-metric validity record

Revision tested: `c1807be508533c7d282f1ad82848e38e60c2cd4c` (feat/mg-646-metric-card after merging main 2e3e1258). Slot build: windows-msvc-release only
(Debug and windows-msvc-core-release skipped per lead overrides; the lead's gate covers them, B6). Offline, 0 USD.

| step | command | exit | log | sha256 |
|---|---|---|---|---|
| red (core) | `ctest --preset windows-msvc-release -R "^core\.r6_metric_validity$" --output-on-failure` (cards blank) | 8 (fails as required) | red-core.log | 328ea9930fbedb3d58c3558749e4bb75d67e2abf7e0ea28a2b61cbba445d755d |
| red (governance) | `python -I scripts/metric_validity_table.py check` (export without cards, no table) | 1 (fails as required) | red-governance.log | 5c84b8a596b824bf2b197214ea09b370f1e63568d1e9b7813e675002b4ac7fd7 |
| count check | `ctest --preset windows-msvc-release -N -R "^(core\.r6_metric_validity\|governance\.r6_metric_validity_table)"` | 0, Total Tests: 2 | count-check.log | e6a4335cb769146e7a2a1f371fdc7cdbf115486e2dd38eb971643c3bec8b36b6 |
| named tests | `R6RX='^^(core\.r6_metric_validity^\|governance\.r6_metric_validity_table)' ctest --preset windows-msvc-release -R %R6RX% -j 8` (below-normal) | 0, 2/2 | named-tests.log | 6b4502bb035883ed765e5b194d647c60410a7d639ebeeed58ac72daccd1de014 |
| governance check | `python -I scripts/metric_validity_table.py check` | 0 (118 metrics, 5 checked, 0 literature-only, 113 unchecked; 7 self-checks) | governance-check.log | 5eb896474a29b2b6e0825ee82afa504caf39187da42e7d0608fc17c3544078b7 |
| full Release suite | `ctest --preset windows-msvc-release -j 8` (below-normal) | 8: 1199/1201 (test_professional_mode, core.workspace_version_diff_standalone failed under load) | full-release.log | 386b1f98091aa0cef07f55a9369f1ab568c8eef6cb70811556d60c1006847013 |
| load rerun | the two failures alone | 0, 2/2 | full-release-rerun.log | 4123dd6d0e81ea40fd2f4bc495127f76d016f8c7a6b7f01a7217ce3884fa01f8 |

Generated evidence file: docs/lab/engineering/rounds/round6/metric-validity.md sha256 6b3ae0fc8ef128b5d059c84645145c902adacc01facef9ea8b0fc32f2912e546
(as written, LF). Registry export docs/metrics/metric-registry.json regenerated with `mg_core_tests metric_tool write-docs docs/metrics`
(`core.metric_baseline` passes). No credentials, keys or personal paths in these logs.

## Final run after merging main 06411907 (revision `96542e311887ae767af62f9d47f5c970338804a4`)

Re-configured (`cmake --preset windows-msvc`, main changed tests/CMakeLists.txt), Release build exit 0.

| step | command | exit | log | sha256 |
|---|---|---|---|---|
| named tests | `ctest --preset windows-msvc-release -R "^(core\.r6_metric_validity\|governance\.r6_metric_validity_table)$"` | 0, 2/2 | named-tests-final.log | 3210f2ddb1ea752bd8b9e7d6003edf9ff4e0e2638696a7e5e447a4035110431d |
| full Release suite | `ctest --preset windows-msvc-release -j 8` (below-normal) | 0, 1206/1206 | full-release-final.log | 97978529e1e039c1784062b80a66be989104c3a6c6f19decc56b54ff5673460d |
