# MG-842 (R6-266) parity: cmake/agent_slot.cmake against scripts/agent_slot.ps1

Also the "slot-parity" evidence named in the R6-266 prompt (lead brief name: parity.md).

Result: **parity OK**. 20 scenario steps, 19 identical; the one differing step is the documented CORE option (B6).
Run in throwaway scratch repositories under the session scratchpad; the real `.claude/worktrees` slots were not
touched. scripts/agent_slot.ps1 is byte-identical to main (lead override).

- Revision: 4afbc4e0e8d8a0ac0b85f6684fe1742409f7342b (feat/mg-842-build-slots-cmake, main 6f907ba04 merged), both scripts copied
  from it (first run at 00bd4f9a gave the same result).
- Command (Git Bash): `MG_PYTHON=<python> bash .autonomy/evidence/MG-842/parity-harness.sh <scratch dir>`; exit 0.
- Tools: PowerShell 5.1 (`powershell -NoProfile -NonInteractive -ExecutionPolicy Bypass -File scripts/agent_slot.ps1`),
  CMake 4.4.0 (`cmake -D... -P cmake/agent_slot.cmake`), Git for Windows, Python 3.12 for the default pre-merge check.

| File | Content | sha256 |
|---|---|---|
| parity-harness.sh | the harness (evidence tool, never in CTest: it runs PowerShell) | 5c844cd7b9971356faba04ba68126dc2758498731f45b1c45effce673cee18a3 |
| parity-run.log | harness output (`steps: 20; differing steps: 1`, `parity: OK`) | 9a9b8c6761a0513133ebfc82a2e7da445bbad173e5190284fade2c7bb44dd752 |
| parity-ps1.txt | per-step record of agent_slot.ps1 | 30d68ffcacfbbe3aaa7960f694dc84e3157114116d111afcb6c0193d121336fc |
| parity-cmake.txt | per-step record of agent_slot.cmake | f9f24d8b1db1b0e0cfa001c241620e370e1205677e8505a07f0635717b3f6c95 |
| parity.diff | `diff -u` of the two records (only step 20) | 5ba39affc823f767c42ffbdccb31a9a7c28150c1ecaeb2b2ce41875aadaa54fe |

## Method

Two identical scratch repositories (fixed author/committer identity and dates, so every commit id is equal) with
scripts/agent_slot.ps1, scripts/premerge_check.py, cmake/agent_slot.cmake, an empty ledger (`{"features": []}`) and a
tiny `project(NONE)` with configure presets `windows-msvc` and `windows-msvc-core`. Each step runs one script per
repository; fixture edits are applied to both. Per step the record holds:

- exit class (0 or non-zero; step 9 also the exact code),
- normalised output: `agent_slot:` lines, list lines, `UNTICKED` and `premerge_check check: OK|FAIL` lines, with the
  repository path replaced by `<R>`, CMake's 80-column wrapping joined and PowerShell's repeated error-record copies
  dropped (each message kept once),
- slot state: branch or `HEAD`, full commit id, clean/DIRTY, build trees present, worktree count, every branch and its
  commit.

## Steps

| # | Step | ps1 = cmake |
|---|---|---|
| 1 | list (no slots) | yes |
| 2 | prepare new slot 1 with configure | yes |
| 3 | list | yes |
| 4 | prepare new slot 2, no configure | yes |
| 5 | list | yes |
| 6 | prepare on a dirty slot (modified file): refused | yes |
| 7 | release a dirty slot (modified file): refused | yes |
| 8 | list (dirty) | yes |
| 9 | (fixture: unticked checklist item committed on the slot's feat/mg-701-x branch) check: pre-merge fails, exit 1, `UNTICKED MG-701` | yes |
| 10 | release after the failed pre-merge check: refused, slot stays on its branch | yes |
| 11 | check after ticking: passes | yes |
| 12 | release: detached at main, build tree kept | yes |
| 13 | release a missing slot: message, exit 0 | yes |
| 14 | check a missing slot: refused | yes |
| 15 | slot out of range (9): refused | yes |
| 16 | prepare without a branch: refused | yes |
| 17 | prepare reuse of the released slot with a new branch | yes |
| 18 | release a dirty slot (untracked file): refused | yes |
| 19 | list | yes |
| 20 | CORE option | no (documented) |

Step numbers are those of parity-ps1.txt and parity-cmake.txt.

## The documented difference (step 20, CORE / -Core)

agent_slot.ps1 `-Core` prints the B6 deprecation warning and still configures `windows-msvc-core`; agent_slot.cmake
`CORE=ON` prints the warning (plus "The CMake slot script never configures the core preset.") and configures no core
tree (R6-266 design: "configure with the Release preset (no core preset, owner rule B6)"). Everything else in the step
(exit code, branch, commit, Release configure, messages) is identical.

## Cosmetic notes

- Both scripts print the platform path of a new slot (`file(TO_NATIVE_PATH)` in CMake, `Join-Path` in the ps1).
- Refusals exit 1 in both; PowerShell prints its error record around the message, CMake prints `CMake Error at ...`.
- Status lines go to standard output in both (CMake through `cmake -E echo`), refusals to standard error.
- The ps1 shows git's progress lines (standard error) for `worktree add` and `checkout`; the CMake script captures
  them and shows git's text only when git fails.
