# MG-832 (R6-256) evidence: provider cancel and timeouts

Scripted providers only: zero real provider calls, zero outbound connections, 0 USD. No credentials, prompt text or
provider URLs in these files. Slot: .claude/worktrees/slot-1, branch feat/mg-832-provider-cancel-timeouts.

## Red before (tests written first)

Revision 1ebafcec (tests + resetCancel hook + role clock injection, old behaviour). Command:
`ctest --preset windows-msvc-release -R "^(core\.r6_cancel_is_per_request|gui\.r6_composer_cancel_stops_request|core\.r6_role_late_answer_kept)" --output-on-failure -j 3`
exit 8, 0/3 passed. Log red-before.log sha256 16ec49087217901d0fdf4c49fb19c1040bbd06eeea91ba8948172c989c9d51b5.
- core.r6_cancel_is_per_request: FAIL second.ok (the request after a cancel was refused, budget.cancelled).
- core.r6_role_late_answer_kept: FAIL ans.ok with a 60 s deadline and a 90 s answer (discarded, "time budget exceeded").
- gui.r6_composer_cancel_stops_request: cancel waited ~24 s for the provider; close took 30001 ms (QtTest text output
  gui-red-before.txt sha256 97f19f989ab2ecd5f6bf1ca3bcccf0453add0b6f84f5c7671e6f8b141796be8d; run with
  QT_QPA_PLATFORM=offscreen and -o).

## Green (after the final merge of main)

Revision 4fdb0fad72361bf7d29a1f31a8e5f9643ecc496e (main merged at 5cdf1d97).
- Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_cancel_is_per_request|gui\.r6_composer_cancel_stops_request|core\.r6_role_late_answer_kept)"`
  exit 0, Total Tests: 3. count-check.log sha256 729317e44aef120334f8c91dabc9ce19f190ce25c6fb1d846f31182642367eae.
- Named tests: `R6RX='^^(core\.r6_cancel_is_per_request^|gui\.r6_composer_cancel_stops_request^|core\.r6_role_late_answer_kept)' cmd //c 'start /belownormal /wait /b ctest --preset windows-msvc-release -R %R6RX% -j 8 & call exit %^errorlevel%'`
  exit 0, 3/3 passed. named-tests.log sha256 fdb8fe72c0c9935bb23aa8165548cfc3c6f1073427f54fcba808c39c74cf8a2b.
- Full Release ctest: `ctest --preset windows-msvc-release -j 8` (below normal) exit 8, 1286/1289 passed; failed under
  load: test_professional_mode, test_studio_pages, governance.r6_premerge_freshness. full-release-ctest.log sha256
  ceed25867e5ee8531bf18046038a3fc42f7a1774d113819c018da4a1adf1f44f.
- Reruns after the full suite: first rerun of the three (default parallelism) 3/3 passed; second rerun 2/3
  (test_studio_pages failed while running in parallel with test_professional_mode; full-release-rerun.log sha256
  ced9ebc798159f228021db17ba347468682ac9683891206738449cb39986e26e); test_studio_pages then passed 6 more times (3 x
  ctest -j 1, 3 x offscreen direct runs alongside test_professional_mode). Load-related; 7 of 8 reruns passed.
- Related suites (orch|role|composer|budget|provider|ai_song|claude|llm|consent|factory|fault|parallel|session|cancel|...):
  133/133 passed before the merge.
- Core-release build and tests: skipped (B6, the lead's gate covers them).

## Final run (after the last merge of main)

Revision eb298dc8 (main merged at 3c1dc792; earlier merges of 5cdf1d97 and 80484801 above).
- Count check exit 0, Total Tests: 3. count-check.log sha256 cb898dc56615a29a9731e39b926ebac145f3b3d5d930ab34e314646e442fa07d.
- Named tests exit 0, 3/3 passed. named-tests.log sha256 181c1ea06777f590662d5d6d6ee6af9e1aeca55d2573e3bbeafb0c812f004686.
- Full Release ctest (-j 8, below normal) exit 0, 1292/1292 passed. full-release-ctest-final.log sha256
  cda42f41e31442501b727f6f51878b2f26c7c6c2fb450740dc77270b408e65ba. (An intermediate run at 33f4281b failed only
  core.r6_tension_realised, a main-side pin issue fixed on main by fecadfad before this merge.)
- The count-check and named-tests logs above in "Green" were overwritten by this final run; their earlier hashes are
  kept above for the record.
