# MG-647 (R6-010) evidence

Revision tested: `fce74622a1f8f853db0ed01624ac1e3a24701a78` (branch feat/mg-647-objective-conflict, main merged at b37a0e36). Slot: .claude/worktrees/slot-8. Offline, synthetic pools only, no provider, 0 USD.

| Step | Command | Exit | Log | sha256 |
|------|---------|------|-----|--------|
| red phase (tests before implementation) | `cmake --build build/windows-msvc --config Release --target mg_core_tests -j 8` | 1 (LNK1120: 10 unresolved externals) | red-phase-build.log | `bbe952cb96e8db1bdca11835f642340cff794cf2ed6f01f8258a9cf2e79149f0` |
| core tests target build | `cmake --build build/windows-msvc --config Release --target mg_core_tests -j 8` | 0 | build-core-tests.log | `65f89a21bd37fb45fa1563598c86da3da51561f3886cf8b02af3aa3323c329a7` |
| Release build (pre-merge) | `cmake --build --preset windows-msvc-release -j 8` | 0 | build-release.log | `1ed7aa073532689e5127e598a81d45847a2d60f718d8a409a94bd2cc1a9f97cd` |
| named tests + existing ranking suites (8/8) | `ctest --preset windows-msvc-release -R ^(core\.r6_objective_conflict\|core\.r6_chebyshev\|core\.r6_unknown_policy\|test_ranking\|oracle\.multiobjective_ranking\|core\.melody_guards\|.*mcp_evolution\|.*mcp_evaluation) -j 8` | 0 | tests-release.log | `f6242502703399567ff13799a5b3d52f9c632338ab4ddbc7bd92fd2def57ead7` |
| configure after final merge | `cmake --preset windows-msvc` | 0 | configure-final.log | `998e58a2121bde415eedfed0693c26ec805e0eea64f37f8e98f46cda2570f657` |
| Release build after final merge | `cmake --build --preset windows-msvc-release -j 8` | 0 | build-release-final.log | `8d1966b66bb6eb39823786c0ff0d078a4c061d4deb133406ec0dffc8395f5ec6` |
| full Release ctest after final merge (1203/1203) | `ctest --preset windows-msvc-release -j 8` | 0 | full-release.log | `cd57856678864382ae08f6a45912130add02c3368822b58e1e5a499609a09179` |

Test-count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_objective_conflict|core\.r6_chebyshev|core\.r6_unknown_policy)"` -> Total Tests: 3.

Core-release build and tests: skipped in the slot (B6, the lead's gate covers). The three checks are mg_core_tests programs linked only to mg_core, so they run in the core preset too.
