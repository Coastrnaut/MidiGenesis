# Research: MG-3581

**Keep empty lanes on import: always or opt-in?** Decision: opt-in. Rationale: other DAWs write named empty tracks (marker, video, folder tracks); keeping them by default would change every existing import and its recorded hashes. Alternative: a marker written by the exporter; rejected, it changes every exported file's bytes.

**Where the 32 lives.** Decision: in the lane layout, not the song. Rationale: the SMF reader keeps 256 tracks (Codex: "a conductor plus 32 lanes fits"); a song limit would refuse existing imports. Alternative: validation error above 32; rejected.

**Channels in the document.** Decision: a starting value only; MG-3582 assigns at export. Codex: "Defer fresh routing to each output adapter."

**What already works.** Read at 1ca4de95a: project save keeps all tracks (core/score.cpp toJson writes every track); compositionToSmf writes every track with name and end; the mixer (src/gui/track_mixer.cpp:154) and track manager (src/gui/track_manager_panel.cpp:151-162) iterate the song's rows; role contracts (orchestration/role.h:37-38) are assistant roles; lock_check.cpp:21-23 limits only the text.
