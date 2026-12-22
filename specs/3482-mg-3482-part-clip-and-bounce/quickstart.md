# Quickstart: MG-3482

Build mg_core_tests through the build token, then `ctest --preset agent-ninja-release -R "^backlog\.mg3482\."`.
Expected: ac01 (clip name and notes; unknown part and section refused) and ac02 (WAV length for two lead-in/tail choices,
silent lead-in, an empty part is silent, negative times refused) pass. Files go to the system temp folder only.
