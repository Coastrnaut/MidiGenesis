# MG-615 evidence summary

- red-phase.log: new tests fail before implementation (core.mgl_standalone, test_analysis 2 slots, test_mgl_compiler 1,
  test_mgl_corpus 1); pre-MG-615 the pop song reports theme recurrence unknown ("no motif or sections").
- green-targeted.log: 13/13 (MGL compiler/corpus, analysis, core MGL check, metric baseline/catalog, metric oracles, CLI corpus).
- green-core-release.log: Qt-free core Release, 82/82 matching "mgl|metric|analysis|oracle".
- release-suite.log: full Release suite without timing benchmarks, 1025/1032; the 7 failures are governance.ledger_validator,
  governance.round3/round4_migration_negative, governance.ledger_extend_negative, governance.handoff_negative,
  research.review_gate(_negative). They check the ledger/research inventory that main changed with the Round 5 ledger
  extension (e.g. test_ledger expects records to end at MG-611; review inventory lacks S1100+); MG-615 touches none of
  their inputs. governance-docs.log repeats them after reconfiguring on merged main (104/111).
- cli-spot-check.txt: pop song compiled and analyzed through the shipped CLI: theme HOOK 3 of 10 sections = 0.3; MIDI
  sha256 equals the corpus pin.
- hash-changes.md: kept and changed hashes.
- Limitations: host under parallel agent build load; no listening or model runs (none needed).
