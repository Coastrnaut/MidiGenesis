# Quickstart: MG-4052

Build mg_studio_tests (agent preset), then from build/windows-msvc-ninja/Release with Qt's bin on PATH and
QT_QPA_PLATFORM=offscreen:

    mg_studio_tests test_soundfont_check_at_use

or `ctest --preset agent-ninja-release -R "^backlog\.mg_4052\."`. Expected: 4 of 4 pass; the log lines name, per use, the
backend code and whether the banner was shown before the transport changed. See contracts/check-at-use.md.
