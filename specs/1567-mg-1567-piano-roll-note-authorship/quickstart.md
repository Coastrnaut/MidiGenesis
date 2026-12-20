# Quickstart: Who wrote each note

1. Build `mg_core_tests` (agent Ninja Release, build token) and `mg_studio_tests` for the view.
2. Run `ctest --preset agent-ninja-release -R "backlog.cap_0200.ac01"`.
3. Expected: after a model version touching 3 of 16 notes, exactly those 3 are "model"; after a person's edit of one of
   them, exactly 2 remain "model"; labels carry "AI"; see [contracts/authorship.md](contracts/authorship.md).
