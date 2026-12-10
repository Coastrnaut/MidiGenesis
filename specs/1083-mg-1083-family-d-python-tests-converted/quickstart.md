# Quickstart: MG-1083 slice A

Build mg_repo_check through the token; then
`ctest --preset agent-ninja-release -R "^^governance\.r8_python_census" -j 8 --timeout 900`.
Expected: `python census: OK (...)` with a `FAMILY_D` count line per kind, and `python-census self-test: OK`.
