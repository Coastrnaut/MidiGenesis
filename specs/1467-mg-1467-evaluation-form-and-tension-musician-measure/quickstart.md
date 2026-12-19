# Quickstart: MG-1467

1. Reconfigure (new source files are globbed) and build `agent-ninja-release` through the build token.
2. `ctest --preset agent-ninja-release -R "^backlog\.cap_(0144|0166)\."` → two passes printing `section_texture_check: OK`.
