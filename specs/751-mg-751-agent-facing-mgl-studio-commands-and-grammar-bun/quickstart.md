# Quickstart: MG-751

Build `agent-ninja-release`, then from the slot root:

```
build/windows-msvc-ninja/Release/midigenesis_ws.exe studio mgl grammar --format ebnf --json
build/windows-msvc-ninja/Release/midigenesis_ws.exe studio mgl diagnostics --explain mgl.sem.unknown_engine --json
build/windows-msvc-ninja/Release/midigenesis_ws.exe studio mgl fuzz --mode bytes --mgl tests/fixtures/r6/main/songs/main-01.mgl --seed 7 --cases 20 --json
build/windows-msvc-ninja/Release/midigenesis_ws.exe studio mgl repair --mgl tests/r6/mgl/fixits/golden/fixable.mgl --provider mock --info fix --json
ctest --preset agent-ninja-release -R "^(cli\.r6_mgl_grammar|cli\.r6_mgl_diagnostics_explain|cli\.r6_mgl_fuzz_modes|cli\.r6_mgl_repair_offline|mcp\.r6_mgl_grammar_tool)$"
```

Expected: the grammar text equals docs/mgl/grammar/mgl-1.ebnf; the explain entry has `fixable: true`; the byte fuzz
counts equal `midigenesis mgl fuzz --seed 7 --iterations 20 main-01.mgl`; the repair outcome is `repaired`; a
`--provider claude` repair exits 7.
