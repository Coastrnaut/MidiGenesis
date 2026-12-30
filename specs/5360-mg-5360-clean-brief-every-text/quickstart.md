# Quickstart: MG-5360

Build the targets `mg_core_tests` and `test_brief_personal_gui`, then with the test token:

`ctest --preset agent-ninja-release -R "^(core\.brief_personal|test_brief_personal_gui|core\.proof_e_flow)$"`

Expected: all pass. `test_brief_personal_gui` shows no window (offscreen) and uses a recording stand-in; no AI is called.
