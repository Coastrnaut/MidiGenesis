# Quickstart: MG-3794

Build `mg_studio_tests` (preset agent-ninja-release), then
`ctest --preset agent-ninja-release -R "^gui\.critique\.finding_audition|^core\.(shell_|ia_)|^test_(finding_audition|ab_audition|keyboard_action_map|panel_help|studio_pages)$"`.
Expected: the two new tests pass; the A/B, keyboard and catalogue checks stay green. Runs offscreen without a device.
