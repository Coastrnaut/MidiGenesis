# Quickstart: MG-4716 validation

Prerequisites: a warm slot configured with `windows-msvc-ninja` (CLAUDE.md slot rules). Builds and tests go through the tokens,
Release only. GUI tests run with `QT_QPA_PLATFORM=offscreen`. Only the scripted mock provider is used; no network.

1. Build the touched targets:
   `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target mg_core_tests test_api_verb_route midigenesis_studio midigenesis -j 5`
2. Run the feature's tests:
   `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "core\.api_verb_route|test_api_verb_route|cli\.proof_d_record" -j 8 --timeout 900`

Target names are the expected ones; use the names in `tests/core/CMakeLists.txt`, `tests/qt/CMakeLists.txt` and
`tests/cli/CMakeLists.txt` if they differ.

## Scenarios

| # | Setup | Expect | Covers |
|---|-------|--------|--------|
| 1 | one planted open line for the song's project; reopen offscreen | one box, contract text naming the call; provider 0 requests; `calls.jsonl` and journals byte-identical | US1-1, SC-001, FR-003 |
| 2 | open lines for two other projects only | no box | US1-2 |
| 3 | dismiss, reopen | the box again | US1-3, FR-004 |
| 4 | read-only opening with an open line | box shown, no file written | US1-4 |
| 5 | no `claude-api/` folder | no box, no folder created | SC-002 |
| 6 | 25 open lines; one torn line | 20 listed, "and 5 more", unreadable sentence | edge cases |
| 7 | song file without a workspace, open line under the "studio-song" key | box shown | edge case |
| 8 | `calls.jsonl` with one CLI and one API record; `studio proof-d record` | fails `gen.arms_mixed`, names both arms | US2-1, SC-003 |
| 9 | shared journal with one settled and one held reservation; mock send for project A | A's journal holds the new reservation; shared file byte-identical, no `.quarantine` | US3-1, SC-004 |
| 10 | held shared amount pushes the request over the cap | refused before the open line, 0 sends | US3-2, SC-004 |
| 11 | projects A and B each send once | each journal holds only its own reservation | US3-3 |

Details of texts and fields: [contracts/reopen-notice-and-journals.md](contracts/reopen-notice-and-journals.md),
[data-model.md](data-model.md).
