# Quickstart: MG-2742

Build: `cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests midigenesis midigenesis_ws`

Test: `ctest --preset agent-ninja-release -R "^backlog\.r8_469\.ac0[123]$"` - 3 tests pass.

Expected: ac01 render/analyze print one `warning [import.meta_unsupported]` line for the lyric file and the MG-879 tempo
line for tempo_1us.mid, nothing for a clean song, with identical stdout; ac02 the no-EOT file imports 3 notes with
`import.missing_eot x1` and validate refuses it with midi.missing_eot; ac03 the three defaults files give 1, 1 and 0
notes naming 3, 1 and 0 defaults.
