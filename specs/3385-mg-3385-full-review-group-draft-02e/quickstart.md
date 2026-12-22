# Quickstart: MG-3385

Build `mg_core_tests midigenesis`, then
`ctest --preset agent-ninja-release -R "^(backlog\.mg3385\.|cli\.mg3385\.|cli\.prompt_fields\.|core\.prompt_)"`.
Expected: `control_sources_check <case>: OK`; the prompt-field tests unchanged.
