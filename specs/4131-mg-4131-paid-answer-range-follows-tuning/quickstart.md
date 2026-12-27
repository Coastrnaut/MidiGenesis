# Quickstart: MG-4131

Build `mg_core_tests`, `mg_qt_tests` and `mg_studio_tests` in the slot, then:

```text
ctest --preset agent-ninja-release -R "^backlog\.mg_4131\."
ctest --preset agent-ninja-release -R "^(core\.r6_mgl_version_corpus|mgl\.tuning_table\.no_table_same_bytes)$"
```

Expected: all pass. By hand in the studio: open a song with a guitar, Edit > Tuning > Drop C, select two bars, "Vary with AI".
An answer with the low C waits in Approvals. A refused one says why, and AI activity lists it under "Refused AI answers".
