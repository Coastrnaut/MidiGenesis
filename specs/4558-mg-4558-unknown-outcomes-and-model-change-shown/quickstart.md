# Quickstart: check MG-4558 (offline, offscreen)

1. `ctest --preset windows-msvc-release -R "^backlog\.mg_4558\."`.
2. Expected: 2 uncertain attempts give the "2 requests with no known outcome, not resent" ending in 2 of 2 openings; a changed role is named before the first
   send; 0 requests sent before Start.
