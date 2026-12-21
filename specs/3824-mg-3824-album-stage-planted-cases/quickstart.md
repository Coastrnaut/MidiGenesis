# Quickstart

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -R "mg_3824"
```

Expected: `backlog.mg_3824.ac01_album_stage_planted_cases` passes and prints label and place of 14 cases.

To change a file: change it, run `mg_core_tests album_stage_cases_check <folder> --hashes`, put the printed values and a new version into
`cases.json`, and add the version's sha256 to the test.
