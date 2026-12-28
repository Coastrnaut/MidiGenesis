# Quickstart: MG-5231

Prerequisites: the slot's Ninja build tree configured; build through the build token at -j 5; tests through the test token at
-j 8, offscreen, `--timeout 900`; the key-store exclusion list (spec-handover/mg-4716/w/work/keystore-ex.txt) as `-E`.

1. Build `mg_core_tests mg_studio_tests test_api_verb_route midigenesis_studio_core`.
2. `ctest -R "^(core\.api_verb_route|test_api_verb_route)$"`: case `answer_stored_first` (file before the close line through the
   seam; bytes equal; never replaced; not writable leaves the outcome as before; the pattern guard of markAnswerUsed); window
   cases (kill after the answer and reopen: the answer is back and the stand-in counts 0 after the restart; used after apply is
   not brought back; Delete; records dialog deletes; not writable: the box asks on close).
3. Plants R1-R7 (plan.md) are written as patches only; the integration run applies them.
