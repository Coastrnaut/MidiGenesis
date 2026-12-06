# MG-701 evidence (R6-211, 2026-12-06, slot 8, feat/mg-701-amend1206, Ninja Release)

- Revision: 1986dddeb358065ef9c46b02aee84e12ab3c30d5
- Count check: `ctest --preset agent-ninja-release -N -R "^(governance\.r6_critique_validation_set)"` -> Total Tests: 1
- Named test: `ctest --preset agent-ninja-release -R "^(governance\.r6_critique_validation_set)$"` exit 0
  (named-test.log sha256 484b5dd75f495de3e8f5cb6ca6db4a2227489cfbe8ac6889ba275631cb10e0b6)
- `python -I scripts/experiments/validity.py critique test` exit 0: 11 planted defects reported, freeze order "no
  checker code yet" (critique-test.log sha256 b3197da9c7670225b9d67a9a35d77f1fef8d2e78802f4690634749691eab3c3b)
- Set: 600 statements (supported 200, contradicted 150, unsupported 50, not_checkable 200); manifest set_sha256
  27c515a9c6a251f7b1afb280f46046471b100e5bcfa129cc631a7e4cc7fbc388
  (to be recorded before R6-158 / MG-723 starts).
- Facts captured once with midigenesis_ws (Release, MSVC 19.51.36260.0, source commit 1c66d1d1) on the 24 R6-004 songs.
- Governance/docs run before the final main merge: 221/224; the three failures were merge staleness (command catalog,
  pin manifest: both fixed in this branch) and governance.r6_test_honesty (reasons for MG-706/729/gate tests, fixed on
  main by 69d29b093); final numbers in the group report after the main merge.
- Offline, 0 USD, no provider call.
