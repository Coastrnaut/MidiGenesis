# Quickstart: MG-4536

Build (after the lead's word, through the build token, -j 5):
`cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target mg_evidence mg_core_tests midigenesis midigenesis_studio_core -j 5`

Test (test pool): `ctest --preset agent-ninja-release -R "^evidence\.run_all_(resume_rerun_all|skips_.*)$|^governance\.r6_pipeline_" --timeout 900`

Expected: `run_all_resume_rerun_all: OK`. With `C:/GIT/MidiGenesis-tmp/spec-handover/planted-MG-4536-resume-plans-rerun-false.patch`
applied on a scratch copy and mg_evidence rebuilt, the test fails on its reuse and summary checks.
