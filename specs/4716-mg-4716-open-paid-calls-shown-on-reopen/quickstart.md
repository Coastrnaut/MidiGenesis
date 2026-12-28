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
| 7 | `.mgproj` opened by `openProject` with no workspace attached, open line under the key the panel would use | box shown | edge case, US1-6 |
| 8 | `calls.jsonl` with one CLI and one API record; `studio proof-d record` | fails `gen.arms_mixed`, names both arms | US2-1, SC-003 |
| 9 | shared journal with one settled and one held reservation; mock send for project A | A's journal holds the new reservation; shared file byte-identical, no `.quarantine` | US3-1, SC-004 |
| 10 | held shared amount pushes the request over the cap | refused before the open line, 0 sends | US3-2, SC-004 |
| 11 | projects A and B each send once | each journal holds only its own reservation | US3-3 |
| 12 | held and settled amounts in project B's journal; cap fits A's request only without them | refused `journal.over_pot` before the open line, 0 sends; red with the sum deleted and with a sum of the shared journal only | US3-4, SC-004 |
| 13 | the test holds the named limit lock; `limitLockWait` 300 ms | refused `journal.lock_timeout`, 0 sends, no open line; sends once the lock is free | US3-5 |
| 14 | real send with `failNextCloseForTest()`, known cost, then reopen | Booked group, no "still counts" for it | US1-5 |
| 14a | the same after a cancel and after a scripted HTTP 500 | NoKnownOutcome group with amount and "still counts", never "No amount is held" (plant P1) | edge case |
| 15 | an open call with a `resend` line naming it | stays Held with its amount, marked "sent again by you <time>" | edge case |
| 15a | the test seam between sum and reservation tries the lock from another thread | lock held (plant P3); during the scripted send another thread gets it (plant P5) | FR-008 |
| 15b | B's settled amount alone, and B's held amount alone, push A over | both refused `journal.over_pot` (plant P2) | US3-4 |
| 16 | all held calls mock | "mock, never charged" on each line, no "may have been charged" | edge case |
| 17 | window that asks no questions (smoke-test option) with a kept-edits message and open calls of each group | the kept-edits text kept, the count of Held + NoKnownOutcome appended, no box | US1-6, edge case |
| 17a | a workspace whose id is empty, open call planted under "studio-song" | notice shown (plant P4) | edge case |
| 18 | New Song in a window, open call planted for the new song's id beforehand | notice shown | US1-6 |

Details of texts and fields: [contracts/reopen-notice-and-journals.md](contracts/reopen-notice-and-journals.md),
[data-model.md](data-model.md).
