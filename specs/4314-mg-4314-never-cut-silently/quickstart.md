# Quickstart: check MG-4314

No AI is contacted. The tests use scripted providers and a server on this computer.

## Build and run

```powershell
cmake -P cmake/msvc_env.cmake -- cmake --preset windows-msvc-ninja
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests mg_qt_tests mg_studio_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "never_cut"
```

## What to see

| Check | Expected |
|---|---|
| A text of 20,001 bytes on each route | one request, all bytes there |
| A text of exactly 400,000 bytes that ends with a letter of more than one byte | one request, unchanged |
| One more byte | no request, nothing booked, `privacy.text_too_long` |
| The planted old default (`planted-4314-old-default.patch` in the hand-over folder) | the tests of the routes fail |

## By hand, with a mock

Start the studio, open a song with more than 20,000 bytes of chart text, open the tab AI verbs and prepare a change. The size
stands below the text. With a text over 400,000 bytes, **Send** answers with the message of
[contracts/refusal.md](contracts/refusal.md), and no question for consent appears.
