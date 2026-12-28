# Quickstart: MG-4650

Build (named targets, through the build token and BUILD-ORDER.md):
`cmake --build --preset agent-ninja-release --target mg_core_tests mg_studio_tests`

Core (no provider): `ctest --preset agent-ninja-release -R "^backlog\.mg_4650\.core_" -j 8 --timeout 900`
- two earlier studio periods planted, a new period: a request over each limit is refused with ws.budget.song_exceeded, nothing inserted;
- a renewal after the earlier periods: only later rows and open reservations count;
- the other way's rows don't count; old "claude" rows and new "claude:pp_..." rows both count for Claude;
- the store refuses a read: reserve returns the store error, nothing inserted.

Window (offscreen, MOCK adapter, stand-in on 127.0.0.1):
`QT_QPA_PLATFORM=offscreen ctest --preset agent-ninja-release -R "^backlog\.mg_4650\.window_" -j 8 --timeout 900`
- restart: a window sends up to the limit, is closed, a new window of the same song is refused at once; the stand-in counts no
  more requests and the sentence names the song's total;
- two windows of one song share the limit;
- the attempt and audit rows name "claude:pp_...".

Expected: every case passes on the feature, and each plant (C:/GIT/MidiGenesis-tmp/spec-handover/mg-4650/) turns its case red.
