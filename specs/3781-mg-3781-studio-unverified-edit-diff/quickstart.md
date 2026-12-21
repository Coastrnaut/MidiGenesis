# Quickstart: MG-3781

Build `mg_studio_tests`; run `ctest --preset agent-ninja-release -R "backlog\.cap_0247\.ac03|test_ai_verbs_gui"`.
Expected: after Apply of the mock drum edit the panel lists section s2, bars 5-8 and the changed lanes; the counts equal
a comparison of the song before and after; an undo adds the "changed since" line.
