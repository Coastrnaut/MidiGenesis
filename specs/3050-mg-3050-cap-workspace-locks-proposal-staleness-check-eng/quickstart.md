# Quickstart: MG-3050

Build `mg_core_tests mg_studio_tests midigenesis_ws`, then:

    ctest --preset agent-ninja-release -R "^(backlog\.mg_3050\.|gui\.merge\.stale_parts_shown|backlog\.cap_0534\.ac02|core\.workspace_stale_accept)"

- `backlog.mg_3050.ac01_proposal_states`: the six states with their reasons; nothing is recorded.
- `backlog.mg_3050.ac02_conflicting_stale_refused`: the acceptance agrees with every state; plain acceptance on a moved song is still `ws.service.stale`.
- `backlog.mg_3050.ac03_merge_flags_dependent_parts`: both directions flagged, the unrelated merge and a respelled chord not. Chords are merged with a bar range (`--bars`, or the window's "Bar range").
- `gui.merge.stale_parts_shown`: the merge window shows the sentence.
