# Quickstart: validate MG-1429

Prerequisites: slot configured with `windows-msvc-ninja`; build through the build token.

1. Build: `cmake --build --preset agent-ninja-release --target mg_qt_tests test_fluidsynth_loader fake_fluidsynth` (through the token wrapper).
2. Test: `ctest --preset agent-ninja-release -R "qt.fluidsynth.non_ascii_soundfont_path|test_fluidsynth_loader|backlog.cap_0061" --timeout 900`
   with `QT_QPA_PLATFORM=offscreen`.

Expected: the `Klänge` SoundFont resolves to `fluidsynth.ok` and renders non-silent audio through the substitute; the mock encoding fixture
reports `soundfont.path_encoding` naming `ä`; the missing fixture reports `soundfont.missing`; the ASCII refusal reports `soundfont.load_failed`;
neither of the last two mentions encoding. Existing loader slots stay green.
