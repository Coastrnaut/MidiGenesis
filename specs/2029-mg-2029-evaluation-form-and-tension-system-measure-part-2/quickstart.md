# Quickstart: MG-2029

1. Build `mg_core_tests` (through the build token).
2. `ctest --preset agent-ninja-release -R "^evaluation\.form_inference$"`.
3. Expected: the output prints the planted-fixture score (at least 45/50) and "form_inference_check: OK".
