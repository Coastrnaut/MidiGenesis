# Quickstart: MG-3844

```text
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests midigenesis
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^core\.(mg3844_theme_entry_energy|genre_profiles\.blocks_and_energy_entry)$"
```

Expected: both pass; the new check lists the changed profiles (old and new MIDI hash, track, sections) and reports the
planted early theme rejected. The MG-2964 check reports 0 theme statements below threshold. See
[contracts/theme-entry.md](contracts/theme-entry.md) and `converge.md`.
