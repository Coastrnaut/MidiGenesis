# RESUME MG-2628
Done: specify..analyze, code (decompiler.cpp, decompiler.h), tests (overlap check pickup + MIDI route, backlog.r8_355.ac02), registration.
Next: build midigenesis mg_core_tests via token (-DSLOTS=5 -DMAX_WAIT=3000), run
ctest -R "^(backlog\.r8_355\.ac02|mgl\.r6_decompile_overlap_lossless|mgl\.decompile|cli\.mgl_decompile_overlap|cli\.mgl_import|cli\.mgl_plan_level_roundtrip|cli\.mgl_lint_summary_mg1723|governance\.(interface_index|r6_test_honesty|cmake_script_policy))$"
then core-step-dropped row for backlog.r8_355.ac02 if needed, evidence/, tick T002/T008/T009, converge, delete this file.
