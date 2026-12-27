# Quickstart: MG-3919

1. Build mg_core_tests through the build token (agent-ninja-release, `--target mg_core_tests`).
2. Run `ctest --preset agent-ninja-release -R "^backlog\.cap_0(211\.ac02|501\.ac05)_"` through the test token: both pass.
3. Touched area: `-R "template|arrange"`.
