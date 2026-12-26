# Quickstart: check MG-5022

Build `mg_studio_tests`. The studio runs offscreen with a scripted model; nothing is sent over a network.

`ctest --preset agent-ninja-release -R "^backlog\.mg5022\."` runs six tests: early ends and a finished run (six cases); Resume
without its model, through the button and the consent window; a run with the lead composer;
changes only in memory; offline work beside an earlier change; a failing store.

The feature must first be shown missing: with the start of today's code put back, the first three cases are red. With a replaced change added
as a second row, the test is red too. See [tasks.md](tasks.md).

`ctest --preset agent-ninja-release -R "^backlog\.(mg4749|mg_4147)\."` shows that pause, resume and approvals work as before.

The planted faults are patch files, kept outside the repository: `C:/GIT/MidiGenesis-tmp/w-4319/plant5022-01` to `-09`.
