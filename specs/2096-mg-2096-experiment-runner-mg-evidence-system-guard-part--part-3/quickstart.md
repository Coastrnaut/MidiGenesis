# Quickstart: Package check refuses test-only libraries (MG-2096)

Prerequisite: a Release build of `mg_repo_check`.

1. `ctest --preset agent-ninja-release -R "^backlog[.]cap_0490b[.]ac01_refuse_test_dll_in_package$|^governance[.]qt_attribution$"`;
   expected: both pass.
2. By hand: copy an installed package to a scratch folder, add an empty `bin/Qt6Test.dll`, run
   `mg_repo_check check-package <folder>`; expected exit 1 and the line of [contracts/check.md](contracts/check.md).
