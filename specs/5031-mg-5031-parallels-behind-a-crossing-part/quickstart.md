# Quickstart: MG-5031

1. Build `mg_core_tests` and `midigenesis_ws`. Run `ctest -R "mg_5031|mg_4190|voice_consistency|theory_check|merge_conflict"`. Expected:
   all pass; `core.r6_theory_voice_consistency` prints how many parallels it found by part in main-12.
2. Plants in C:/GIT/MidiGenesis-tmp/spec-handover, one at a time: `planted-mg5031-by-rank-only.patch`, `-found-twice` and `-doubled-part`
   turn `backlog.mg_5031.third_part_crosses` red; `-not-marked` turns it and `backlog.mg_4190.ac04_values_kept` red.
