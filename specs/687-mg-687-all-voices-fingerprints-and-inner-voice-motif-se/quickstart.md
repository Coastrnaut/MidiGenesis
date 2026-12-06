# Quickstart: MG-687

From the slot root, through the build token:

```text
cmake -P cmake/msvc_env.cmake -- cmake --preset windows-msvc-ninja
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmake --build --preset agent-ninja-release & call exit %^errorlevel%"
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b ctest --preset agent-ninja-release -R \"^(core\.r6_all_voices_fingerprint|core\.r6_inner_voice_motif|core\.r6_development_detector|unit\.test_diversity)\" & call exit %^errorlevel%"
```

Expected: `r6_inner_voice_motif_check: OK` (every inner-voice planting found, negative controls empty, top1 equal to MG-680 on every planting) and `r6_all_voices_fingerprint_check: OK` (default fingerprint equal to the frozen pre-feature rule on 24 songs, all mode superset, batch equality).

## Evidence (slot run 2026-12-06, agent-ninja-release)

`ctest -R "^(core\.r6_all_voices_fingerprint|core\.r6_inner_voice_motif|core\.r6_development_detector)"`: 3/3 passed.

- `core.r6_inner_voice_motif`: hand-built middle voice (top2, transposed) and bass (bottom1, augmented 2/1) found, MG-680 top voice finds 0 of 2; inner_voice plantings found 96/96; negative control 0 occurrences in 96 deleted windows; top1 of the MG-680 track equal to the MG-680 report on 670/670 plantings; time on 24 songs: current analysis 6.685 s, all-voices analysis 0.020 s, ratio 0.003 (budget 2.0).
- `core.r6_all_voices_fingerprint`: voice split rules OK; 24 golden songs: top mode equals the pre-feature rule; units top 1971, all 2387; shared accompaniment similarity top 0.0000, all 0.5000.
