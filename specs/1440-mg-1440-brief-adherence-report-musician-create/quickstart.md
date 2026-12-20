# Quickstart: MG-1440

1. Build `midigenesis` and `mg_core_tests`.
2. `ctest --preset agent-ninja-release -R "^cli\.style_profile\.from_own_midi$"`: profile with tempo 90-110 (median 100),
   key E:major, three hashes; refusal without the declaration writes nothing; generate takes tempo 100 from the profile.
