# Quickstart: MG-687

From the slot root, through the build token:

```text
cmake -P cmake/msvc_env.cmake -- cmake --preset windows-msvc-ninja
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmake --build --preset agent-ninja-release & call exit %^errorlevel%"
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b ctest --preset agent-ninja-release -R \"^(core\.r6_all_voices_fingerprint|core\.r6_inner_voice_motif|core\.r6_development_detector|unit\.test_diversity)\" & call exit %^errorlevel%"
```

Expected: `r6_inner_voice_motif_check: OK` (every inner-voice planting found, negative controls empty, top1 equal to MG-680 on every planting) and `r6_all_voices_fingerprint_check: OK` (default fingerprint equal to the frozen pre-feature rule on 24 songs, all mode superset, batch equality).
