# Quickstart: MG-3776

Build `mg_studio_tests` (agent-ninja-release), then:
`ctest --preset agent-ninja-release -R "^gui\.(plan\.tempo_reset_vs_override|plan_preview\.metre_conflict_before_generation)$"`
Expected: both pass; the first reads "tempo reset" at bar 17 and "tempo override" at bar 9; the second reads the
metre-conflict line on the plan card at plan review while the song has no notes.
