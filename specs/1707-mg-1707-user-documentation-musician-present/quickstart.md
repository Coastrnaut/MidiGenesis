# Quickstart: MG-1707

Build `mg_studio_tests` (through the build token), then run
`ctest --preset agent-ninja-release -R "backlog\.cap_0253\.ac01|gui\.(studio_pages|panels_tab)" -j 8 --timeout 900`
and `mg_repo_check user_guides --root <slot>` and `ctest -R docs\.jargon_check`.
Expected: all pass; changing one word of a definition in the guide makes the new test fail and name the word.
