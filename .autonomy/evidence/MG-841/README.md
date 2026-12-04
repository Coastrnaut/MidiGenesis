# MG-841 (R6-265) evidence

Revision tested: e9d240b2d5e3318eb1bbeef2194740a4d5a64356 (branch feat/mg-841-gate-workflow-preset, main merged at 7be640c2). Release build only;
core-release build and tests: skipped (B6, gate covers). No full gate run in the slot (lead safety rule): see
shadow-gate.md for the shadow gate the lead runs.

| File | Command | Exit | sha256 |
|---|---|---|---|
| red-phase.log | ctest --preset windows-msvc-release -R "^(governance\.run_gates_worktree\|governance\.r6_gate_workflow_manifest_equal\|governance\.r6_gate_workflow_resume)$" -j 3 (cmake/gate.cmake absent; expected 0/3) | 8 | 7478578bb4a3ef55c36999980a356f9000b43841d29fb495a421d72e0e0304fd |
| build-release.log | cmake --build --preset windows-msvc-release -j 8 (below normal, after merging main) | 0 | da1525fe6aa32261e2363ae12a34acf7bf5498e5ee50e927aeee80886035b827 |
| release-full.log | ctest --preset windows-msvc-release -j 8 (below normal): 1289/1291; governance.r6_premerge_freshness passed alone (load), governance.r6_pin_manifest failed (new fixture unclassified; fixed in e9d240b2) | 8 | 2d5bae7cfe61cb73e6d65a4e9b77ca9c62c30b13a1b5e041d5f95f81c4382657 |
| release-rerun.log | ctest --preset windows-msvc-release -R "^(governance\|docs)\." -j 8 after the pin fix: 170/170 | 0 | 129e2e0ebb1769a9f2ea57dc1cbe754124959e28644c04974cd6135e536e75df |
| count-check.log | ctest --preset windows-msvc-release -N -R "^(governance\.run_gates_worktree\|governance\.r6_gate_workflow_manifest_equal\|governance\.r6_gate_workflow_resume)": Total Tests: 3 | 0 | fea1743d7b31a5b97c2de67b99694474d93c6e47c6f5621c2d5b2b698a25cd80 |
| named-tests.log | ctest --preset windows-msvc-release -R <the three named tests> -j 8: 3/3 | 0 | e6054165e5781fabed8da69ff75c9efd21247129b3b9a3cbb892573b3eb42ae4 |
| portability-grep.log | grep for cmd/powershell/Win32 calls in cmake/gate.cmake and tests/r6/gate_workflow (none) | 0 | 292c1a7716428bee0ec722c091a5d7cc3ccf706577edbb381a231abe4d1f8960 |
| shadow-gate.md | shadow-gate commands, comparison, evidence plan and the prepared run-gates.ps1 switch | - | c25c802a28aa6597e2aa7d29b36a047fdbbbb29571d49e7770a5d654273ea7b5 |

## Final run after the last merge of main (fed79d96, merge commit 6e38df26)

| File | Command | Exit | sha256 |
|---|---|---|---|
| build-release-final.log | cmake --build --preset windows-msvc-release -j 8 (below normal) | 0 | b33e34d442502ee091edd35922ea59c9d466378b39e22bce4186beeb312e58cf |
| release-full-final.log | ctest --preset windows-msvc-release -j 8 (below normal): 1293/1294; test_studio_pages failed under load (GUI test, not touched here) | 8 | e0aefd0c8f25589b74b1ada3b101c952f30f754ce808bda2c7fe814ecc6d7843 |
| release-rerun-final.log | ctest --preset windows-msvc-release -R "^test_studio_pages$" alone: 1/1 | 0 | 2dcd9e861c5f2d2fb1716358e3e607d64acbde0bbb50c1948281ea79edba9415 |
Redaction note: red-phase.log home path replaced by %USERPROFILE% at merge (lead, privacy rule); sha256 updated above.
