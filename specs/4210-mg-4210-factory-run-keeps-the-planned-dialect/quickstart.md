# Quickstart: MG-4210

Everything runs offline with made-up songs and the stand-in for Claude Code.

1. Build `mg_core_tests`, `midigenesis`, `midigenesis_ws` and `mg_qt_tests`.
2. Run `core.factory_run`. Expected: the planned dialect is written, kept, used and protected; a plan without one keeps its bytes; the held cut
   names the missing dialect.
3. Run `cli.factory_cli_route`. Expected: `factory plan --dialect funk`, then `factory run` without the option, joins a song that is cut inside a
   line; `factory run --dialect industrial` ends with exit code 2 and no send.
4. The planted fault: take the new words out of the note and build again. `core.factory_run` must fail. Put the words back.
