# Research: MG-3775

- Decision: section state from the guided session's section tasks. Rationale: in a guided session every change waits
  for the person's approval before its task succeeds (MG-359), so task states are the durable approval record per
  section. Alternatives: composer proposal rows (not tied to sections, not durable per section); the plan's approval
  only (one value for the whole song).
- Decision: a task belongs to a section when its bar range overlaps the section's bars; song-wide tasks are left out.
  Rationale: the session's section tasks carry the section label and bars (TaskRegion); overlap also covers relabelled
  sections. Alternative: label match only (breaks when two sections share a label).
- Decision: parity through the shared decision functions. Rationale: `studio song` (src/cli/studio/studio_song.cpp)
  calls `orch::planValueDecisions` and `orch::applyPlanValueDecisions`; the window's `adoptAndStart` calls the same;
  comparing the window's stored decisions with them for the same plan and list proves both reach adoption alike. The
  CLI's own record is covered by `core.studio_song_accept_plan_value`. Alternative: running the CLI in the Qt test
  (links the CLI library into the studio tests; no extra evidence).
