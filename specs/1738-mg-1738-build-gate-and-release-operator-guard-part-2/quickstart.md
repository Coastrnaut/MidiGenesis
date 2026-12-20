# Quickstart: Licence register primary sources (MG-1738)

1. Build `mg_repo_check` (agent-ninja-release, through the build token).
2. `ctest --preset agent-ninja-release -R "^(governance\.distribution|backlog\.cap_0271\.ac02_licence_register_primary_sources)$"`
3. Expect `distribution self-test: OK` twice; the planted cases register_licence_* report as expected.
4. Read rows 11, 14 and 15 of review-register.md: each names a primary source with its SHA-256.
