# Quickstart: MG-1445

1. Build `midigenesis` (agent-ninja-release, target midigenesis).
2. `ctest --preset agent-ninja-release -R "^cli\.adherence\.unmeasured_listed$"`: generates a song, runs the prompt
   "a dreamy ambient piece in C major at 90 bpm", a JSON brief with `asks`, `role_ranges` and `chromaticism`, and an MGL
   brief with GENRE and two TEMPO statements; checks every ask is listed, each status, and met = count of met rows.
3. Regression: `ctest -R "^(cli\.adherence|core\.brief_adherence|mcp\.r6_evaluate_adherence)$"` pass unchanged.
