# Quickstart: diverse candidate archive

Prerequisites: the Release Ninja build (`build/windows-msvc-ninja/Release`).

1. Build `mg_core_tests` (through the build token).
2. Run `ctest --preset agent-ninja-release -R "^backlog\.cap_0437\.ac01_choose_diverse_candidate_archive$"`.
   Expected: pass. The check stores six candidates with two near-copy pairs, chooses the archive (four kept), checks every
   kept pair below 0.8, the reasons for the left-out ones, that each kept member opens as a draft with its record's hash,
   and that the workspace is unchanged. See [contracts/candidate-archive.md](contracts/candidate-archive.md).
3. Planted fault: keep every candidate (skip the similarity step). Expected: the check fails on the pairwise line.
