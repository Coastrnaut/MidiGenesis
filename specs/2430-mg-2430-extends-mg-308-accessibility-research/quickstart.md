# Quickstart: MG-2430

1. Build: `cmake --build --preset agent-ninja-release --target mg_core_tests mg_studio_tests` (through the build token).
2. Run: `ctest --preset agent-ninja-release -R "^backlog\.r8_157\."`.
3. Expect: `backlog.r8_157.wording` OK; `backlog.r8_157.ac01` passes with 1 "AI change applied" announcement, focus
   unchanged, 0 windows, 1 "not applied" on a refusal and 0 announcements for a manual edit;
   `backlog.r8_157.ac01_planted` passes by catching the MG-308 passed wiring (0 AI change announcements).
