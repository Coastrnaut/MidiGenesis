# Quickstart: validate MG-743

From the slot root (Git Bash), through the build token:

```bash
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmake --build --preset agent-ninja-release & call exit %^errorlevel%"
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b ctest --preset agent-ninja-release -R r6_simrepr -j 8 & call exit %^errorlevel%"
```

Expected: `core.r6_simrepr_invariance`, `core.r6_simrepr_containment`, `core.r6_simrepr_deterministic` pass; each prints
`<program>: OK` and the invariance check prints the known-comparison counts per transform and representation.

Regenerate goldens only on an intended change (bump the version first):
`build/windows-msvc-ninja/Release/mg_core_tests.exe r6_simrepr_deterministic_check tests/fixtures tests/r6/autonomy/similarity_repr --write`.

See [contracts/similarity-representations.md](contracts/similarity-representations.md) for the table checked.
