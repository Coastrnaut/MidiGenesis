# Quickstart: check MG-5022

Build `mg_studio_tests`. The studio runs offscreen with a scripted model; nothing is sent over a network.

`ctest --preset agent-ninja-release -R "^backlog\.mg5022\."` runs four cases: Cancel; Cancel and reopening; closing during the resumed run; a
resumed run that finishes.

The feature must first be shown missing: with the start of today's code put back, the first three cases are red. With a replaced change added
as a second row, the test is red too. See [tasks.md](tasks.md).

`ctest --preset agent-ninja-release -R "^backlog\.(mg4749|mg_4147)\."` shows that pause, resume and approvals work as before.
