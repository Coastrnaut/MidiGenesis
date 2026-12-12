# Quickstart: MG-1053
1. Re-run `cmake --preset windows-msvc-ninja` (new check source and batch file).
2. Build `mg_repo_check` through the build token.
3. Through the test token: `ctest --preset agent-ninja-release -R "^governance\.r8_docs_" -j 8 --timeout 900`, then
   `-R "^(governance|docs)\."`.
4. Expected: `docs-count self-test: OK`; the disposable-repository test exits 0. Do not run `docs-count` on the live
   tree as a gate (F43 does that).
