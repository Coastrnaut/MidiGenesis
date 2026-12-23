# Quickstart: MG-2596

1. `cmake --preset windows-msvc-ninja`; build `mg_core_tests` and `mg_repo_check` through the build token.
2. `ctest --preset agent-ninja-release -R "^backlog\.r8_323\.ac01$|^core\.provider_ops$|^docs\.audit_fields"`.
