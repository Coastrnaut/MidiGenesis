# Quickstart: MG-1083d validation

From the slot root, after the edits:

1. Census: `git ls-files --cached --others --exclude-standard > files.txt` then
   `build/windows-msvc-ninja/Release/mg_repo_check.exe python-census --root . --files files.txt` -> `python census: OK`.
2. Rebuild mg_repo_check through the build token (no_python_tooling.cpp changed).
3. Targeted ctest through the test token: `-R "^(governance|docs)\.|^evidence\.r7_(release|reproduce|cleanroom|run_all)"`
   -j 8 --timeout 900 -> all pass except the brief's known failures; log in evidence/targeted.txt.
4. `evidence/caller-proof.txt` shows import 0 and command 0.

## Run record (2026-12-10)

evidence/targeted.txt: 407 tests, 403 passed; failed only governance.r6_evidence_build_record, r8_dispositions,
r8_spec_readers, r8_loc_census (brief's known list). evidence.r7_release, r7_reproduce, r7_reproduce_tracks,
r7_cleanroom, r7_run_all, governance.r8_python_census(_selftest) and governance.r6_no_python_tooling(_selftest) passed.
Census before/after: 270 files (183 pending) -> 269 files (182 pending; 8 rows now pending MG-1085). Fixture blob
hashes equal evidence/fixture-hashes.txt.
