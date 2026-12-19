# Quickstart: MG-3727

```sh
cmake --build --preset agent-ninja-release --target mg_evidence mg_evidence_contract_options_test
ctest --preset agent-ninja-release -R "^evidence\.contract_options_"
```

Expected: `planted` passes (good line accepted, missing option and unknown command found and named) and `tree` passes
on the repository's specs folder.
