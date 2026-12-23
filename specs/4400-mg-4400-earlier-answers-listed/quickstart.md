# Quickstart: MG-4400

Build `mg_studio_tests` and `mg_core_tests`, then `ctest --preset agent-ninja-release -R "mg4400|mg4048"`.

Planted faults (C:/GIT/MidiGenesis-tmp/spec-handover/planted-4400-*.patch):

| Patch | Fault | Fails |
|---|---|---|
| returns-at-once | the action ends at the storing failure, as before | laterStoreFails, handOverFails, the core check |
| silent-window | the window says "Not created" for kept answers | handOverFails |
| button-only-opens | "Open approvals" doesn't try the hand-over | handOverFails |
| tab-not-updated | an open Approvals tab keeps its old list until Refresh | laterStoreFails |
| lost-answer-unsaid | the message leaves out the answer that couldn't be stored | laterStoreFails |

By hand: ask for three alternatives and lock the song file with another program after the second answer.
