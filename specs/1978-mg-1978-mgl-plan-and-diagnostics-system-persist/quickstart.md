# Quickstart: MG-1978

1. Build Release (agent build through the build token).
2. `ctest --preset agent-ninja-release -R "^(mgl\.plan_duration_fit|cli\.mgl_validate_brief_duration|core\.llm_song_plan_divergence|mgl\.genre_style_field|core\.r6_studio_song_flow)$"`
3. Expected: the 3-minute brief with the 1-minute fixture plan prints the notice (core flow and CLI JSON) and the
   `mgl.sem.brief_duration_mismatch` warning; the fitting plan and the brief without a length print none.
