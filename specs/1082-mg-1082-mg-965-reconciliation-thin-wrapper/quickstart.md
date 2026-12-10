# Quickstart: MG-1082 validation

Build `mg_repo_check` through the build token, then run through the test token:
`ctest --preset agent-ninja-release -R "^^(governance\.r8_python_census^|governance\.r7_thin_wrappers)" -j 8 --timeout 900`.
Expected: `python census: OK (...)`, `python-census self-test: OK`, `r7_thin_wrappers: OK (enforce, 0 sites)`.
By hand: `mg_repo_check python-census` prints the class counts; the Paper v1 report is
`evidence/paper-v1-comparison.md`.
