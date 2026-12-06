# Quickstart: definitions version 2 checkers

1. Build Release and run `ctest --preset windows-msvc-release -R "^(core\.r6_theory_voice_checkers|core\.r6_theory_cadence_checker|core\.r6_theory_v2_checkers|governance\.r6_theory_reference|governance\.r6_theory_definitions_v2)$"`.
   Expected: all pass; the new test reports 12/12 labels and reference agreement.
2. Run `ctest -R "^(governance\.r6_seam_contract_frozen|core\.r6_seam_metrics)$"`: passes only with the owner-approved
   seam deviation recorded (cadence part).
