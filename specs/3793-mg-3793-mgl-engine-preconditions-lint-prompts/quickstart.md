# Quickstart: MG-3793

Build `mg_core_tests midigenesis`; run
`ctest --preset agent-ninja-release -R "^(core\.mgl_lint_engine_preconditions|ai\.prompt_kit_ranges|core\.studio_song_plan_prompt|core\.prompt_kit|core\.mgl_lint|core\.mgl_validate_engine_preconditions|ai\.prompt_kit_lessons|core\.songwriter_guide)$"`
plus the fix-it golden tests. Expected: the new tests OK; no existing pin changed.
