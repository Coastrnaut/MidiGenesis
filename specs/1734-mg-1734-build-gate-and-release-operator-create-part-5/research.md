# Research: MG-1734 packaged start smoke

## R1 Planted package instead of a real package
- Decision: plant the synthetic package of `tests/repo_check/r6-281/package-files.txt` plus the install-time attribution
  page, and copy `mg_package_standin` over each planned program.
- Rationale: the product run builds no package; the existing install check proves this route works; the real start is
  covered by the gate zip-check step, linux-ci and the macOS bundle smoke.
- Alternatives: a real `cpack` zip in the test (needs the full install, minutes, Qt deployment; rejected); reading only
  the launch-plan table in C++ (does not prove the launch route or the failure; rejected).

## R2 Loader error stand-in
- Decision: optional `MG_STANDIN_FAIL_CODE` (decimal) used when the program is named by `MG_STANDIN_FAIL`; default 3.
- Rationale: 0xC0000135 (3221225781) is what a missing DLL gives on Windows; returning it from `main` gives the same exit
  status. Default unchanged keeps `governance.r6_install_without_python` identical.
- Alternatives: delete a planted DLL (stand-in is static and loads none, so nothing would fail; rejected).

## R3 Registration and lists
- Decision: register in `tests/repo_check/batches/r6-281.cmake`; Windows-only entry; core-step dropped row (the name
  does not match the core filter and the Qt-free build registers it); honesty entry keyed by the script name.
- Rationale: the governance checks named in the agent brief (dropped list, test honesty, cmake script policy).
