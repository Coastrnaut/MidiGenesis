# Quickstart: Portability guard (MG-868)

Prerequisite: the Release tree is configured and `mg_repo_check` is built
(`cmake --build --preset windows-msvc-release --target mg_repo_check`).

1. Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_tooling_portable|governance\.r6_tooling_portable_selftest)"`
   prints `Total Tests: 2`.
2. Run: `ctest --preset windows-msvc-release -R "^governance\.r6_tooling_portable"` - both pass; the scan prints
   `tooling portable: OK (...)` with the allowlisted hits listed.
3. Planted hit by hand (scratch copy only): add `#include <windows.h>` to a file under a scratch `tools/` tree and run
   `mg_repo_check tooling-portable --root <scratch>`: exit 1, `DEFECT tools/...:1 [win-header] windows.h`.
4. Contract: [contracts/tooling-portable.md](contracts/tooling-portable.md).
