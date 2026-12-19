# Quickstart: MG-1287

Build (agent preset) and run:

    ctest --preset agent-ninja-release -R "backlog\.cap_0001\." -j 8 --timeout 900

Expected: `ab_passage_audition_check: OK`. The program covers: bars 3-4 of B auditioned and equal to the whole render's
frames; report fields present; a repeat reused from the cache; a tiny limit refused before rendering; bad bars refused;
the planted skipped step fails the acceptance predicate.
