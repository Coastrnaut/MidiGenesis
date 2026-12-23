# Quickstart: MG-4182

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests`.
2. Run: `ctest --preset agent-ninja-release -R "^(core\.factory_run|core\.factory_seam_damage|core\.factory_interleave|cli\.factory_cli_route)$"`.
   Expected: all pass; the damage test prints its rate table by kind (no undamaged cut taken with a wrong MIDI).
3. Replay of 2026-12-22 (throwaway, outside the repo, no send): joinContinued(replies, "funk") over the 87 continued songs;
   expected near research's split (most as sent, some with a break, few held).
