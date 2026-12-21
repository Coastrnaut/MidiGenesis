# Quickstart: MG-2243

```
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests mg_studio_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(core\.agent_findings|core\.r6_mgl_fixits.*|gui\.agent_findings.*|core\.r6_style_bands|core\.r6_genre_soft_ranges|cli\.r6_critique_check|core\.r6_critique_match)$"
```

Expected: all pass; the planted views (support dropped, whole-song finding navigating) are reported as caught by the
core check; fixits_check reports 15 codes and results.json gains the `mgl.arr.too_many_tracks` row.
