# Quickstart: MG-3381

Build `mg_core_tests midigenesis`, then:
`ctest --preset agent-ninja-release -R "^(backlog\.mg3381\.|core\.prompt_key|cli\.prompt_key_|cli\.prompt_fields\.)"`
Expected: all pass; `cli.prompt_key_bare` prints `prompt key: E major (tonic stated "in E"; mode not stated, major by default)`.
Planted fault: set `modeStated = true` for every key in compilePrompt; ac01 and the two CLI tests fail.
