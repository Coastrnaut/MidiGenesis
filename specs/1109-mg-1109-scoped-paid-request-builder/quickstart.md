# Quickstart: MG-1109 (mock and zero transport only)

1. Build Release through the build token.
2. `ctest --preset agent-ninja-release -R "^(evolution\.scoped_request|evidence\.r8_kit_scoped_)"` through the test
   token: goldens T_S and T_W, S-W one-member difference, determinism, dry-run spy 0, planted records, no promotion,
   bench untouched.
3. Never run the route against a provider here; `mg_real_run` with a registered study runs only after X06 and the
   owner's registration.
