# Quickstart: MG-1018

1. Configure through the build token: `cmake --preset windows-msvc-ninja` (prints no resources error).
2. Build `agent-ninja-release` through the build token.
3. Tests (test token, `-j 4 --timeout 900`):
   `ctest --preset agent-ninja-release -R "^(governance\.r8_resources|evidence\.build_record|core\.(pianoroll_palette|shell_|prompt_kit)|design\.tokens|governance\.ia_catalogue|docs\.artwork)"`
4. Expected: the manifest test reports 11 refusals and 1 pass; the digest test reports 18 equal digests.
5. Manual negative: rename `resources/design/icons/play.svg` in a scratch copy and run the script mode; it fails naming
   `design.icon.play`.
