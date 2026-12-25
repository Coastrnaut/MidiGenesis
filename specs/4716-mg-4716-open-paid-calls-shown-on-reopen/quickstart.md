# Quickstart: MG-4716 validation

Build and test through the tokens (CLAUDE.md slot rules), Release, agent Ninja preset:

1. `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target mg_core_tests test_api_verb_route midigenesis_studio`
2. `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "core\.api_verb_route|test_api_verb_route|proofd" -j 8 --timeout 900`

GUI tests run with `QT_QPA_PLATFORM=offscreen`.

| Case | Expect |
|------|--------|
| planted open line for the song's project, studio reopened offscreen | 1 message box with the contract text naming the call; scripted provider 0 requests; call file and journals byte-identical |
| open lines for other projects only | no box |
| no `claude-api/` folder | no box, no folder created |
| CLI file with one API record, `studio proof-d record` | fails `gen.arms_mixed`, names both arms |
| shared journal with one held reservation; send for project A | A's journal gets the reservation; shared file byte-identical |
| held shared amount makes the request exceed the limit | refused before the open line, 0 sends |

The target names in step 1 are the expected ones; use the names in `tests/qt/CMakeLists.txt` if they differ.
