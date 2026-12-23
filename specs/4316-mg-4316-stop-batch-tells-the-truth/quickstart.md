# Quickstart: checking MG-4316

A stand-in server on this computer and invented keys; nothing real is contacted.

1. Build `mg_core_tests mg_qt_tests mg_studio_tests` in Release.
2. Run the tests named in [spec.md](spec.md) and `test_batch_control`, `test_batch_resume`, `test_batch_stop`, `test_claude_batch_route`, `test_mg4286_every_page_account`, `test_budget`, `test_mg4280_compose_limits`: all green.
3. Read one record after "stop accepted" and one after "was stopped"; compare them with [data-model.md](data-model.md).
4. Planted faults: one build each, taken back afterwards. A fault that turns no test red, or another one, is a finding.
