# Quickstart: MG-3031

1. Build `mg_core_tests` and `midigenesis` (agent preset, through the build token).
2. `ctest --preset agent-ninja-release -R "^backlog\.mg3031\."`: planted folder with 5 attempts (built, not built,
   not posted, missing, differs) gives 5 entries each with exactly one link or reason; clean = false; files unchanged.
3. `midigenesis factory takes <song> --json` prints `mg.factory.takes/1`; exit 5 on the planted folder.
4. Interface index check prints 0 defects after catalogue regeneration.
