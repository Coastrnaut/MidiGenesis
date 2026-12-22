# Quickstart: MG-3483

Build and run the bundle check program (from the slot root, through the tokens):

```
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^export\.bundle_safety$"
```

Expected: the new lines r1..r6 of tests/export/bundle_safety/expected.txt match: entry present with all five values (r1),
unknown SoundFont version (r2), other SoundFont gives another entry (r3), planted entry removed refused (r4), planted
other hash refused (r5), oscillator bundle has no entry and passes (r6). Existing lines unchanged.
