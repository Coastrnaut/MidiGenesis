# Quickstart: MG-1414

Build (agent-ninja-release) and run `ctest --preset agent-ninja-release -R "^gui\.album_panel\."` with
QT_QPA_PLATFORM=offscreen (set by the test). Expected PASS: the panel export and the CLI export match.
