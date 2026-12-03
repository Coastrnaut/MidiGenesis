# MG-642 evidence: real song production check

Built and tested with mock providers only. No real provider and no LM Studio were contacted, and no key file was
read. The real run and the acceptance record (spec SC-006) are the lead's remaining step; see
docs/round5/mg642-real-run.md.

- `red-phase.log`: test-first red. The new test did not build against the pre-MG-642 harness (`mgrv::kHardCapUsd`
  missing).
- `green-phase.log`: Release QtTest totals, which are test_real_song_production 11/11 and test_real_validation_connect
  10/10. It also has the targeted Release ctest (118 tests; 3 governance Python tests timed out at 600 s under host
  load and passed when rerun alone), the Qt-free core-release build with core.batch_campaign, prompt_kit,
  pairwise_judge and album (6/6), and the dry run against the committed spend ledger.

Dry-run numbers (claude-opus-5-5 prices read 2026-12-01):
- The ledger has 63.453581 USD committed.
- The stop line is 2.40 USD (80% of 3.00).
- The worst case is 1.565030 USD for the song plus 0.089920 USD for the album bible.
- Verdict: accepted.

Real-run evidence goes to `.autonomy/evidence/MG-642/real-song/` (see the runbook).
