# Quickstart: validate MG-1093c

From the slot root, through the build token (CLAUDE.md slot rules):

1. Build Release: `cmake --build --preset agent-ninja-release -j 8` (wrapped in `cmake/msvc_env.cmake` and
   `cmake/build_token.cmake`).
2. Run `ctest --preset agent-ninja-release -R "^core\.composer_quickstart$|^core\.r8_reliability_paths" -j 8 --timeout 900`
   (test pool). Expected: all pass; `composer_quickstart_check: OK`.
3. Run `ctest --preset agent-ninja-release -R "^(governance|docs)\." -j 8 --timeout 900`; only the brief's known failures
   may fail.
4. `git grep -n reservedDeviceName -- src` shows no hit in `src/composer/`.
