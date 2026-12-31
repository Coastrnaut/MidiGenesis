# How to check it

    ctest --preset agent-ninja-release -R "^(test_brief_panel|test_quick_start_wizard|.*composer_quickstart.*)$"

By hand, offline: type a description in a song, add the made-up text `sk-ant-fake0123456789`, wait 15 seconds, close the song without saving and open it again. The description is there without the made-up text.

Offline as well: open File > New song, type a description, press Next and Back, add the made-up text `sk-ant-fake0123456789`, press Next (refused) and Cancel. Open the window again: the description is there without the made-up text.
