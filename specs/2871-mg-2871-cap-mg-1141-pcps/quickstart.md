# Quickstart: MG-2871

Build `mg_core_tests` and run `ctest --preset agent-ninja-release -R "^backlog\.mg2871\."`. Expected
`mg2871_truncation_diagnosis_check reply|batch|stages: OK`, with every planted wrong diagnosis printed as
`planted fault (...): caught`. See [contracts/truncation-diagnosis.md](contracts/truncation-diagnosis.md).
