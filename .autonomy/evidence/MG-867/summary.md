# MG-867 (R6-291) evidence summary

Revision: f55807fc999c99c579cd045f0a256c5b562384f4 (feature branch after the final merge of main 17546753e). Offline, 0 USD. Core-release
build and tests: skipped (B6, gate covers).

| step | command | exit | log | log sha256 |
|---|---|---|---|---|
| retired verdicts (base 2ec72406) | `python -I .autonomy/evidence/MG-867/record_retired.py` | 0 (17/17 pass) | retired/*.log, retired-records.json | per row in docs/lab/engineering/rounds/round6/retired-checks.md |
| red retired-checks (before deletion) | `mg_repo_check retired-checks --files <git ls-files>` | 1 (156 defects) | red-retired-checks.log | e0dc9afb4a3e70d08d4543c7fa1ebadc57dae4255f46585bd23a05444f3be8b3 |
| red round6 migration (first driver run) | `ctest -R governance.round6_migration` | failed (2 of 59 cases) | red-round6-migration.log | 92e7e2e42706df375f226c8557d10b8af9b0dd5b61bdf94b316a125d0289035c |
| parity (Python vs C++) | `python -I parity_r6m.py out/parity` + `mg_repo_check round6-migration --self-test --parity` (job driver) | 60/60 equal | parity.md | 7e3fa3190ab42fc21090c49383e18aefc749c22002908c5235d09bbe7fc1ab45 |
| count check | `ctest --preset windows-msvc-release -N -R "^(governance\.r6_retired_checks_recorded\|governance\.round6_migration\|governance\.r6_repo_check_batch_parity)"` | 0 (Total Tests: 3) | count-check.txt | dc50ea3a6f3cfd32c104347ecc12f7663e0a92b4e10d74f3b705dd1628647f27 |
| named and touched tests | `ctest --preset windows-msvc-release -j 8 --timeout 900 -R <named + touched>` | 18/19 then 19/19 after the quality-gate self-test count fix (f55807fc9; full suite below) | named-tests.log | 485d6b69c337340809cfcdd2954b59295ae2ca193e6792c0e15d01284cb56223 |
| full Release ctest | `ctest --preset windows-msvc-release -j 8 --timeout 900` (below normal) | 0: 1318/1318 passed (2 skipped by design: musicxml xsd without schema tooling) | full-release-ctest.log | f0aad817f021c8beb03ecf1212814e155d8805bd892c033b28b95a21c704c75e |
| ctest -N diff | before ctest-names-before.txt, after ctest-names-after.txt | 17 removed + 1 added by MG-867 (other lines from main) | ctest-names.diff | 35d30366591e6afd910f68165e1687262b6926cf93c69e46c4c361099647a535 |
| FR-008 | `git diff --stat main...HEAD -- .autonomy/ledger.json specs/ docs/lab/` | only spec folder, retired-checks.md, quality-gate report T05 | historical-records-unchanged.txt | 1be8610cd642f30c961be52d75314075293d12df3a2414be4060f0fb2c29ee2f |

Reference scan on this revision: `retired checks: 17 records, 7 scripts, 0 defects`.
