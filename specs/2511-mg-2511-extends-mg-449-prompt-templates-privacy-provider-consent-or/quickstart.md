# Quickstart: MG-2511

1. `cmake --preset windows-msvc-ninja`; build `mg_core_tests` through the token.
2. `ctest --preset agent-ninja-release -R "^backlog\.r8_238\.ac01$|composer_templates"`.
