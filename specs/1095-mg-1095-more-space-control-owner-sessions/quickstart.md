# Quickstart: check MG-1095

1. Through the test token: `ctest -R "^(core\.more_space|gui\.more_space_control|governance\.owner_sessions)"` (GUI
   with `QT_QPA_PLATFORM=offscreen` and a timeout).
2. Remove the approval file and reconfigure: `gui.more_space_control` asserts the control is absent.
3. Open the Studio, select busy bars, choose "More space": the diff lists notes per track; Accept, then Undo restores.
4. Session files: `governance.owner_sessions` passes; paths nobody ran are "not run" in the README.
