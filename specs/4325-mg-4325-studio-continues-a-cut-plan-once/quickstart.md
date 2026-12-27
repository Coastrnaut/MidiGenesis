# Quickstart: MG-4325

Nothing here sends anything; the provider is the scripted test provider (named as a mock).

1. Build `mg_studio_tests` and `mg_tests` (Release, agent presets).
2. `ctest -R "gui.ai_song_flow_cut_plan|gui.ai_song_flow|ai\..*plan"`:
   - cut once: 2 sends, plan in review, "continuing once" seen in between;
   - cut twice: 2 sends, the cut-twice sentence, offline offered;
   - room for one: the sentence before the send, cut answer ends after 1 send;
   - continuation without answer (unknown): not sent again;
   - Compose route: cut answer gives 1 send and the note names the cut.
3. Planted faults, each turns its case red: continuation left off; a third send; the precheck removed; the repair sentence shown for a continuation; the resend with
   "rejected" on the Compose route.
