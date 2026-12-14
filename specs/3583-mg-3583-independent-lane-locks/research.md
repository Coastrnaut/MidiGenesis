# Research: MG-3583

**Where locks lose the lane.** The save check follows IDs (src/orchestration/state.cpp trackIdentityKey, MG-829). The lock summary (state.cpp lockSummaryOf) lists names; src/arrange/templates.cpp and src/workspace/document_bridge.cpp compare summaries by "track:<name>" keys. Decision: add IDs for ambiguous names only. Alternative: always list IDs; rejected, it changes every envelope hash and stored snapshot (MG-443 kept `regions` optional for the same reason). Alternative: replace names with IDs; rejected, agents and messages read names.

**Lane-level lock call.** Decision: `setLaneLock` with MG-3580 references. Alternative: reuse orch LockEdit (needs a whole state request); kept for orchestration, the lane call is for lane-level code (layouts, chart reader).

**Export.** MIDI has no lock field; per-port songs copy tracks whole (MG-3582 portSongs).
