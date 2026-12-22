# Quickstart: MG-2243

```
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests mg_studio_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(core\.agent_findings|core\.r6_mgl_fixits.*|gui\.agent_findings.*|core\.r6_style_bands|core\.r6_genre_soft_ranges|cli\.r6_critique_check|core\.r6_critique_match)$"
```

Expected: all pass; the planted views (support dropped, whole-song finding navigating) are reported as caught by the
core check; fixits_check reports 15 codes and results.json gains the `mgl.arr.too_many_tracks` row.

## Results

2026-12-21, slot 7, build/windows-msvc-ninja Release: all pass in one targeted run (32 tests, 0 failed apart from governance.interface_index before the index regeneration, see the last id). core.agent_findings (support text, planted view without support caught; whole-song target), core.r6_mgl_fixits (15 codes;
results.json gains the mgl.arr.too_many_tracks row: seeded 24, offered 24, applied clean 24, new errors 0),
core.r6_mgl_fixits_no_new_errors, gui.agent_findings.support_column, gui.agent_findings.whole_song_keeps_view,
test_agent_findings_panel, gui.mgl_editor.apply_fix_and_undo, core.visualization_integration; AC-2 proved by
core.r6_style_bands and core.r6_genre_soft_ranges; AC-4 by cli.r6_critique_check and core.r6_critique_match.
