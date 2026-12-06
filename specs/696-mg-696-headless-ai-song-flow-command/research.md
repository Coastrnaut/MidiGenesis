# Research: MG-696 headless AI song flow

- **Decision**: reuse the studio page's Qt-free calls in the page's order (src/gui/ai_song_flow.cpp). **Rationale**:
  C01-R3 needs the same steps and announcements; a second flow would drift. **Alternatives**: `runFullSongWorkflow`
  (MG-373 study workflow, different plan source and windows; rejected: not the studio flow).
- **Decision** (revised at implement, 2026-12-06, reversible lead decision): generation adopts the plan
  (`adoptAndStart`, the durable session the studio page starts) and commits the generation plan compiled with `--seed`
  through the studio's single compile path `ws::compilePlan` on the draft. **Rationale**: the studio page's
  role-proposal stage (`orch::Coordinator`, proposals staged for the person's per-proposal decisions in the window)
  needs the person in the window; it stays a studio feature. **Alternatives**: running the Coordinator headless and
  applying every staged proposal (rejected: it would decide for the person); linking the GUI service (rejected: Qt).
- **Decision**: provider calls only via MG-685 `dispatchProvider`. **Rationale**: one consent/budget/one-call pipeline.
- **Decision**: plan adoption at `generate`, approval at `approve` with `--approve`. **Rationale**: the studio's
  "approve plan" starts generation; step 5 is the person's decision on the generated draft.
- **Decision**: draft branch name `song-<brief sha12>`. **Rationale**: deterministic for resume and parity.
- **Basis**: Sandve et al. 2013 (doi:10.1371/journal.pcbi.1003285): record intermediate results and seeds; every step
  reports hashes and the seed.
