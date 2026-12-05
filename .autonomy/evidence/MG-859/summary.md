# MG-859 (R6-284) evidence summary

Revision: 9c713aca0 (branch feat/mg-859-goldens-repin-labbin, main merged at 989a683a0). Core presets: skipped (B6, gate covers).

| command | exit | log | log sha256 |
|---|---|---|---|
| ctest --preset windows-msvc-release -N -R "^(governance\.r6_update_goldens_report\|governance\.r6_repin_cause\|governance\.lab_bin_drop\|governance\.r6_repo_check_batch_parity)" | 0 (Total Tests: 4) | count-check.log | df36fa6b0d7ebf1564fc396e5b6668c14f9dd95e3c8fb5f054fc8d40c53720da |
| ctest --preset windows-msvc-release -j 8 -R (6 moved tests + batch parity + helpers) | 0 (8/8) | named-tests.log | 3166b732f58315353e65625427b9010989752af1f460743fd441352d26e845ff |
| ctest --preset windows-msvc-release -j 8 (full, below normal) | 0 (1330/1330) | ctest-release-full.log | b1dd4e6ce9f74843f65c98dcfc5466eeea80433cfc97e4ba3e2d310cabe4c71a |
| ctest --preset windows-msvc-release -R "^(governance\|docs)\." -j 8 (before main merge) | 0 (192/192) | - | - |
| parity old vs new | 71/71 equal | parity.md | 4d8058be6ef24aba3990290e552814d6e99c9a2565c92291d055209ab7e37008 |
| ctest -N names before/after | diff empty | ctest-names.diff | e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855 |

SC-004 grep of the new C++ and CMake files for windows.h, Win32 process calls, cmd and powershell: none (only the
"no cmd or powershell" comments and the generated env.cmd file name).
