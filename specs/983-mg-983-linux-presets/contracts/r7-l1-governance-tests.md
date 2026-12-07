# Contract: governance.r7_linux_presets and governance.r7_fp_flags

Both: `cmake -DROOT=<repo> -DWORK=<dir> -P tests/governance/r7/<name>_test.cmake`; self-test (planted inputs) first,
then the real tree; each defect prints `FAIL <what>`; success prints `r7_<name>: OK (<counts>)`.

- linux_presets: 7 planted preset files must each fail (missing linux-clang-core-release test preset; MinGW
  generator; `g++-13`; Linux preset without Linux condition; core preset with Qt ON; build preset pointing at the wrong
  configure preset; Windows preset inheriting a Linux preset). Real file: 22 Linux presets OK.
- fp_flags: 3 planted trees must each fail (`-ffast-math` in a CMake file; `-march=native`; flag file without
  `-ffp-contract=off`). Real tree: 0 forbidden flags, `-ffp-contract=off` present in the non-MSVC branch.
