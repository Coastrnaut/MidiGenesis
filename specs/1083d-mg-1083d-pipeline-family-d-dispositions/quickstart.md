# Quickstart: MG-1083d validation

From the slot root, after the edits:

1. Census: `git ls-files --cached --others --exclude-standard > files.txt` then
   `build/windows-msvc-ninja/Release/mg_repo_check.exe python-census --root . --files files.txt` -> `python census: OK`.
2. Rebuild mg_repo_check through the build token (no_python_tooling.cpp changed).
3. Targeted ctest through the test token: `-R "^(governance|docs)\.|^evidence\.r7_(release|reproduce|cleanroom|run_all)"`
   -j 8 --timeout 900 -> all pass except the brief's known failures; log in evidence/targeted.txt.
4. `evidence/caller-proof.txt` shows import 0 and command 0.
