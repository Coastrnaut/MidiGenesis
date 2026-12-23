# Quickstart: MG-4037

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target mg_core_tests midigenesis`
2. Feature tests: `ctest --test-dir build/windows-msvc-ninja -C Release -R "^chart\.early_note" -j 8` (expect both pass:
   `chart_early_note_check: OK`, `chart_early_note_bytes: OK` with 240 identical exports).
3. Neighbours: `ctest ... -R "^(cli\.chart_|cli\.section_selectors|cli\.write_noop_overlap|chart\.)"` all pass.
4. By hand: a funk chart with `PAT push BASS len=2 late=-20` placed in its second section builds (before: refused
   "starts outside its bars"); see [contracts/early-note.md](contracts/early-note.md).
