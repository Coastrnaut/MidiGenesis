# MG-848 (R6-272) evidence summary: checks batch governance core

Branch feat/mg-848-checks-gov-core-arch (slot 5). Seven Python checks ported to `mg_repo_check` subcommands:
architecture, qt-free-core, qt-forward-decl, workspace-access, accessibility-claims, provider-privacy, threat-model.
The fifteen CTest registrations moved to tests/repo_check/batches/r6-272.cmake with the same names and pass expressions;
the 7 scripts and the 3 Python harnesses (test_arch_check.py, test_threat_check.py, test_provider_privacy_check.py)
were deleted in the switch commit 5a7be395f, after parity was recorded.

| Step | Command | Result | Log |
|---|---|---|---|
| Parity (scripts present) | `python -I .autonomy/evidence/MG-848/parity_run.py <mg_repo_check.exe> out/mg848/parity` | exit 0, 146/146 cases agree (7 current-tree cases + 136 planted + 3 self-test exits) | parity.md, tests/repo_check/parity/r6-272.json |
| Red step | planted trees (--plant), live-tree plant through CTest, one detection per check disabled | every planted violation exits 1; mutated self-tests fail, restored ones pass | red-planted.log |
| ctest -N names | before (base 2847ce486) vs after the switch | 1328 = 1328, diff empty | ctest-names-before.txt, ctest-names-after.txt, ctest-names.diff |
| ctest -N after merging main | merged 589fdba49 | 1329; the only added name is governance.r6_ledger_cpp_bind_diff (from main's MG-840); none removed | ctest-names-after-merge.txt, ctest-names-added-by-main.txt |
| Named tests | ctest -R the 15 batch tests + governance.r6_repo_check_batch_parity | 16/16 passed | named-tests.log |
| Portability | include list and literal-aware scan for platform, process, shell and network calls | standard library + repo_check headers only; 0 hits | portability.log |
| Configure + Release build after the merge | `cmake --preset windows-msvc`; `cmake --build --preset windows-msvc-release -j 8` (below normal) | exit 0 | configure-final.log, build-release-final.log |
| Full Release ctest | `ctest --preset windows-msvc-release -j 8` (below normal) | 1328/1329 passed; 1 failed: governance.r6_ledger_cpp_bind_diff | full-release-ctest.log |
| Rerun of the failure alone | `ctest -R governance.r6_ledger_cpp_bind_diff` | fails again: its cutover_docs case wants CLAUDE.md runbook lines that name mg_ledger. Main inherited it (MG-840 kept main's CLAUDE.md on purpose). Not a load timeout, and not in this batch's files | rerun-bind_diff.log |
| Core release build and tests | not run in the slot | skipped (B6, gate covers) | - |

The configure-time mg_core link check (cmake/MidiGenesisQtFreeGuard.cmake, CTest build.qt_free_core_guard) is unchanged
and passed in the full Release ctest. governance.qt_free_core and governance.architecture keep their names and verdicts; a
planted Qt include in src/core fails both (red-planted.log).

## Log sha256

```text
aa1232aae420bccf5aa7f1afeaf667ec906dbdbebdab59e48708eb3e44bfb9c5 *parity.md
b4c5be694c5931bfb03ee5951dea3dd7060dbff1deedf205b8e788e49aa2e88e *red-planted.log
87ddaee8b4a1b6d356382cd2b66c85eadd16ca666835ae57b7b5d431b573627a *ctest-names-before.txt
87ddaee8b4a1b6d356382cd2b66c85eadd16ca666835ae57b7b5d431b573627a *ctest-names-after.txt
e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855 *ctest-names.diff
01981579e27f0e5fa35727c1d9207bcdf5199e2401531c3cb9f6e55f44817a34 *ctest-names-after-merge.txt
776db9bb9e77ba64596fee7ec6bfdff7f8205c8456e42d586efa64aa9a44f642 *named-tests.log
368684676c4d1040f8b2604a7d85982ec6fb6f8bb3c4e71fa3e1d71240b7a55a *portability.log
8b3f05c645016286079ec34fefbc62e24ac5b1b72a831f40c3f174b7bfa9a174 *configure-final.log
c414d7c737a0dd6fcc31c03241b87c07b7dd77038aaf9a9a131046713c5ebfe3 *build-release-final.log
a64fb4fdff65610779ec1a83e743114910d6a9883dde7938905f75ec6ee0859b *full-release-ctest.log
3f3028591090dc1a0b4cbbc3cf5fb99bf9557a96491963c620a50a5106d5c874 *rerun-bind_diff.log
9a47afb65612f9b19f10bb0e8e63a64a664d6a2b3d0e13e14fe7a3055deba1c2 *tests/repo_check/parity/r6-272.json
```

Revision: evidence recorded at branch head after merging main (589fdba49 plus wording commit 283f96fce).
