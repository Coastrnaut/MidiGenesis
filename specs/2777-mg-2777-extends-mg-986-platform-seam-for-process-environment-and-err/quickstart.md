# Quickstart: MG-2777

1. Re-run `cmake --preset windows-msvc-ninja` (CMake files changed).
2. `ctest -R "^backlog\.r8_504\.ac0[1-6]$"` -> 6 pass; `ctest -R "^(core\.r7_platform_seam|core\.composer_quickstart|core\.r7_campaign_identity)$"` -> pass.
