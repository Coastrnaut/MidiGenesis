# MG-865 (R6-289) evidence summary: DAW import runners and owner device checks as CMake scripts

Branch feat/mg-865-oracle-wiring (slot 4), merged main 8e7b5db13 at d9d69f07624c. Five `cmake -P` owner scripts in
cmake/owner/ (owner_common, reaper_import, ableton_import, gpu_console_check, midi_device_check) replace the PowerShell
runners; `mg_repo_check owner-scripts` replaces scripts/owner_scripts_check.py. The switch commit eae35c2d3 moved
governance.owner_scripts and governance.owner_scripts_selftest to tests/repo_check/batches/r6-289.cmake and deleted
owner_scripts_check.py, owner-common.ps1, gpu-console-check.ps1, midi-device-check.ps1, run_reaper_import.ps1 and
run_ableton_import.ps1. Only scripts/owner/hyperv-clean-vm.ps1 stays PowerShell (helpers inlined).

| Step | Command | Result | Log |
|---|---|---|---|
| Parity (old files present) | `python -I parity_run.py <root> <mg_repo_check> <mg_owner_standin> <base>` | part A 14/14 equal (current tree, self-test, 12 planted); part B 20 runner cases, every difference named as intended | parity.md, tests/repo_check/parity/r6-289.json |
| Red step | driver with the dry-run guard disabled | 3 of 31 cases fail (dry run starts the stand-in) | red-planted-driver.log |
| ctest -N names | before (pre-feature) vs after the switch | 1328 -> 1329; only `+governance.r6_owner_tools_cmake`; the switch commit itself changes no name | ctest-names-before.txt, ctest-names-after.txt, ctest-names.diff |
| Count check | `ctest -N -R "^(governance\.owner_scripts\|governance\.owner_scripts_selftest\|governance\.r6_owner_tools_cmake)"` | Total Tests: 3 | - |
| Named tests | the 3 named tests + batch parity, owner_walkthrough(+negative), r6_pin_manifest | 7/7 passed | named-tests.log |
| governance/docs (before merge) | `ctest -R "^(governance\|docs)\." -j 8` | 187/191 before fixes; remaining failures are the ledger digest (below) | governance-docs.log |
| Configure + Release build after merge | `cmake --preset windows-msvc`; `cmake --build --preset windows-msvc-release -j 8` (below normal) | exit 0 | configure-final.log, build-release-final.log |
| Full Release ctest | `ctest --preset windows-msvc-release -j 8` (below normal) | 1326/1330 passed; failed: ledger_extend_negative, ledger_extend_round5_negative, final_reconcile, r6_premerge_freshness | full-release-ctest.log |
| Rerun of failures alone | `ctest -R` the 4 | r6_premerge_freshness passes (load timeout); the other 3 fail on one cause only: R5 digest of docs/lab/owner/owner-validation.md pinned in the ledger for MG-299 and MG-351 | rerun-failures.log |
| Core release build and tests | not run in the slot | skipped (B6, gate covers) | - |

## Lead action (ledger, not touched by this feature)

docs/lab/owner/owner-validation.md was rewritten for the CMake commands (hyperv section unchanged). Its sha256 is
pinned as real-validation evidence of MG-299 and MG-351. After merge, re-record both with the existing note, e.g.
`python scripts/ledger.py real MG-299 pending --evidence docs/lab/owner/owner-validation.md --kind owner-step --note "<existing note>"`
and the same for MG-351. CRLF working-tree sha256 at d9d69f07624c:
`971b1f553478695fbe0d3ffae4c8653d4fc29d7c820be4b19c5b5a9e7f76b182`. That fixes governance.final_reconcile,
governance.ledger_extend_negative and governance.ledger_extend_round5_negative.

## Log sha256

```text
a15de211e4eb8fc1a661ea3291656b5675a40862445a51cf9cf0e57fc2a5f3e7 *parity.md
b65bfc4f63f6e9ad0b47fc6460b104d0b9156a017ae4c5531f255ee75fdbeefa *red-planted-driver.log
87ddaee8b4a1b6d356382cd2b66c85eadd16ca666835ae57b7b5d431b573627a *ctest-names-before.txt
70926b0eace76f58bbaca720d395f2436b3d8fd1946d7cc520f88ecf00507c92 *ctest-names-after.txt
6dbb2cbf02ed56cb02022797a3873160ea83217726d3cda0326080361392a1a4 *ctest-names.diff
5023c35dbd521020cb3d9f9cd6ab30bbe886a96490244bd96b1b8f9b3f321448 *named-tests.log
35c0ba1dabea2cffd1604bd7cfaeadbd972962cbf717707416dbdb3d19559ddc *governance-docs.log
dcf4ba4ce264c36bb9f6b92cd9eaf86dc5641e037a7fb7eeaaaab3da6238632c *configure-final.log
5c8f49309a5d71448aac549a3955c5853602ec5185b78da6c3644385c0700ae9 *build-release-final.log
2f56f7aac32e65cbe0932a2bf282689d7d41aae8230d0566c4fc4bcb1fa2bd71 *full-release-ctest.log
5490841088a1477bd9bbac78e8cc901ab2ea301ab62acf851931d26875d9bfea *rerun-failures.log
e15bf68d8d32c0fd92c51d19476b7674d1eaf76b74b02c6886de906c20c0cf46 *tests/repo_check/parity/r6-289.json
```
