# Contract: the seventeen converted CTests (MG-971)

Command form: `$<TARGET_FILE:mg_core_tests> <program> [mode] --mg-evidence $<TARGET_FILE:mg_evidence> --midigenesis ...
--studio-core ... --python ${Python3_EXECUTABLE} --source <repo> [--scratch <dir>]`; output via HA `Report`.

| CTest | Program [mode] | Subject | Old file | Sites | Properties (main today) |
|---|---|---|---|---:|---|
| governance.r6_pipeline_plan | r6_pipeline plan | run-all --plan, registry check | test_pipeline_plan.py | 11 | TIMEOUT 900 |
| governance.r6_pipeline_order | r6_pipeline order | run-all | test_pipeline_order.py | 13 | TIMEOUT 900 |
| governance.r6_pipeline_not_run | r6_pipeline not_run | run-all | test_pipeline_not_run.py | 7 | TIMEOUT 900 |
| governance.r6_pipeline_reuse | r6_pipeline reuse | run-all reuse | test_pipeline_reuse.py | 7 | TIMEOUT 900 |
| governance.r6_journal_atomic | r6_journal_atomic | run-all journal | test_journal_atomic.py | 10 | TIMEOUT 900 |
| governance.r6_journal_resume | r6_journal_resume | run-all --resume | test_journal_resume.py | 15 | TIMEOUT 900 |
| governance.r6_journal_torn_record | r6_journal_torn_record | run-all --resume | test_journal_torn_record.py | 8 | TIMEOUT 900 |
| governance.r6_journal_kill_points | r6_journal_kill_points | run-all, --resume | test_journal_kill_points.py | 4 | four shards (`_2`.. `_4` beside it), `--shard K/4`, PROCESSORS 2, TIMEOUT 3600 |
| governance.r6_release_complete | r6_release complete | release assemble | test_release.py | 54 (shared) | TIMEOUT 900 |
| governance.r6_release_verify | r6_release verify | release check | test_release.py | (shared) | TIMEOUT 900 |
| governance.r6_release_reuse | r6_release reuse | release assemble reuse | test_release.py | (shared) | TIMEOUT 900 |
| governance.r6_evidence_build_record | r6_evidence_build record | build check record | test_evidence_build_record.py (+ planted.py 1) | 7+1 | TIMEOUT 300 |
| governance.r6_evidence_build_after_products | r6_evidence_build after_products | build freeze --check-only | test_evidence_build_after_products.py | 28 | TIMEOUT 300 |
| governance.r6_evidence_build_configurations | r6_evidence_build configurations | build, preflight | test_evidence_build_configurations.py | 10 | TIMEOUT 300 |

All LABELS governance; pass pattern `r6_<name>: OK` except evidence build (`evidence build <check>: OK`, `<check>` with
hyphens). Planted failing case per test: a torn journal, a changed reuse key, a missing stage, a release without a
bundle, a build input after the freeze, an incomplete record, an unknown freeze commit, a wrong configuration.
