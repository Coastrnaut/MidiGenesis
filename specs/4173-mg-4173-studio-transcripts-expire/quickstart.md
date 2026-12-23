# Quickstart: MG-4173

No build or test run is made in this change (lead instruction, 2026-12-22); the combined build runs these:

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target test_privacy_payload test_provider_studio
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "^(test_privacy_payload|test_provider_studio)$" -j 8 --timeout 900
```

Expected: both pass. Scenarios proved (see spec): US1 start-up and after-write expiry; US2 lowering with the
preview count, decline keeps everything, 0 deletes all studio transcripts; US3 undated, foreign and
undeletable files named, foreign and outside files byte-identical.

Manual look (optional): set "Keep transcripts" to 7, plant an 8-day-old session file in the transcript folder,
restart the studio, read the transcript note.
