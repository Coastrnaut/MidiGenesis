# Quickstart: check MG-4610

1. Release build of the branch.
2. `ctest --preset agent-ninja-release -R "backlog\.mg4067\.|test_verb_reply_kept|backlog\.mg_5228\." -j 8` with QT_QPA_PLATFORM=offscreen and MG_NO_LIVE_CALLS=1.
3. Expected: all pass; the stand-in is started once per send.
