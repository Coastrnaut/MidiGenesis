# Quickstart: MG-4136

`ctest --preset agent-ninja-release -R "^(composer\.plan_length|cli\.plan_length)"`: all pass.

By hand: a brief file `{"schema": "mg.composer.brief/1", "prompt": "a calm piano piece, 90 seconds", "reading": 3}` with
`midigenesis_ws studio song create --project song --brief FILE --until plan --json`: the plan's translation has a `length` row "90 s".
