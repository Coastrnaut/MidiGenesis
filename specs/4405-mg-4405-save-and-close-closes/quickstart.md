# Quickstart: MG-4405

Build `mg_studio_tests` and `mg_core_tests`, then `ctest --preset agent-ninja-release -R "mg4405|session_controls"`.

Planted faults (C:/GIT/MidiGenesis-tmp/spec-handover/planted-4405-*.patch):

| Patch | Fault | Fails |
|---|---|---|
| not-connected | nothing listens to the button's request, as before | closesTheStudio, staysOpen |
| false-close | the button writes the record of a normal close, as before | staysOpen, core session_controls_check |
| text-hidden | the button's record leaves out the typed text, as before | staysOpen |
| reason-hidden | the state's sentence overwrites the reason, as before | notSaved |
| always-paused | Run controls call a cancelled run paused | staysOpen (cancelled run) |
| silent-stay | Run controls don't say that the window stayed open | staysOpen |

By hand: start a run, press Save & close in Run controls, open the song again.
