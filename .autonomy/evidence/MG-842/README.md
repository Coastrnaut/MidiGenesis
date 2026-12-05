# MG-842 (R6-266) evidence

Revision tested: 4afbc4e0e8d8a0ac0b85f6684fe1742409f7342b (branch feat/mg-842-build-slots-cmake, main 6f907ba04 merged
at merge commit 43634126c). Release build only; core-release build and tests: skipped (B6, gate covers). The real
`.claude/worktrees` slots were never touched; scripts/agent_slot.ps1 is byte-identical to main
(`git diff main -- scripts/agent_slot.ps1` empty). Home paths are redacted to %USERPROFILE%.

| File | Command | Exit | sha256 |
|---|---|---|---|
| red-phase.log | `cmake -DROOT=<root without cmake/agent_slot.cmake> -DWORK=<scratch> -P tests/r6/agent_slot/slot_{cmake,refusals}_test.cmake` (expected failures before the implementation) | 1, 1 | faa3e6ea059e5887662c87970c00d30d9a8069017e8c4b07e349c128045e446f |
| build-release.log | `cmake --preset windows-msvc && cmake --build --preset windows-msvc-release -j 8` (after merging main) | 0 | 66c7233c0f1f4dcf3af323caea521782c544e12e8f3c3d11a053431eabebd7df |
| count-check.log | `ctest --preset windows-msvc-release -N -R "^(governance\.r6_agent_slot_cmake\|governance\.r6_agent_slot_refusals)"`: Total Tests: 2 | 0 | 9aaeafaebd07497d97fa2d63d19f8668ca850fcfd94907ee10c77ed528aad27a |
| named-tests.log | `ctest --preset windows-msvc-release -R "^(governance\.r6_agent_slot_cmake\|governance\.r6_agent_slot_refusals)$" -j 2`: 2/2 | 0 | 2539eb4580c6384cd045a5ddc29feb61940eb837a3eb947b2705fc15495f6e40 |
| release-full.log | `ctest --preset windows-msvc-release -j 8`: 1318/1318, no rerun needed | 0 | 7397283bda08b166f93d127fc4bf131d22cc36e2fa59fbbe805d2b3ba17d8314 |
| ctest-names-before.txt | `ctest --preset windows-msvc-release -N` names at the feature base e60237bad (1311) | 0 | 74da4f0502f4a7108423df29fec1c0e54fb1992ec0b9041a686f53d52903249c |
| ctest-names-after.txt | the same after the feature and the merge of main (1318) | 0 | 4826e9f695f883e8b9ba9b1b3fa9e4cdd24534a80a3fda8b014b187fb8b09e45 |
| ctest-names.diff | names diff: +2 from MG-842, +5 from merged main, 0 removed or renamed | - | 2f52618a8d905a9e6dd83c247bb8ee5891443852257dc5b82bceb4ee0608dfad |
| portability-grep.log | grep for PowerShell, cmd, windows.h, Win32, below-normal, .NET, COM in cmake/agent_slot.cmake and tests/r6/agent_slot (none) | 1 (no match) | 8a2095d6b9acbe0bed6ffe46e0a8ecadab1b87479a6b484106eb545b5e89caa4 |
| parity-harness.sh | throwaway parity harness (PowerShell, never in CTest) | - | 5c844cd7b9971356faba04ba68126dc2758498731f45b1c45effce673cee18a3 |
| parity-run.log | `MG_PYTHON=<python> bash .autonomy/evidence/MG-842/parity-harness.sh <scratch>`: 20 steps, 1 differing (CORE, documented), parity OK | 0 | 9a9b8c6761a0513133ebfc82a2e7da445bbad173e5190284fade2c7bb44dd752 |
| parity-ps1.txt / parity-cmake.txt / parity.diff | per-step records and their diff | - | 30d68ffcacfbbe3aaa7960f694dc84e3157114116d111afcb6c0193d121336fc / f9f24d8b1db1b0e0cfa001c241620e370e1205677e8505a07f0635717b3f6c95 / 5ba39affc823f767c42ffbdccb31a9a7c28150c1ecaeb2b2ce41875aadaa54fe |
| parity.md | parity result, method, step table, the CORE difference | - | 12741f01d8c03a1185a05defcaa525135470888e040276da99cb738fda0d21f8 |
| switch.md | prepared switch-over (wrapper, doc edits, pre-switch check, rollback); not applied | - | 02aeb32028f611bc19b433c1c80e565a8f02655490678123a70368e13c90fc36 |

## Final run after the last merge of main (525be1a0d, merge commit 5872ee351)

| File | Command | Exit | sha256 |
|---|---|---|---|
| build-release-final.log | `cmake --preset windows-msvc && cmake --build --preset windows-msvc-release -j 8` | 0 | 1064e66571d0093276b9965b15268d81a9e9b4c010236d0de9007be2b6ff9cb5 |
| release-full-final.log | `ctest --preset windows-msvc-release -j 8`: 1325/1325 (both named tests included), no rerun needed | 0 | 4944a45767093e595af6f2b8f11c0b7fbcddf89336dfee88689afc24f7101ae1 |
