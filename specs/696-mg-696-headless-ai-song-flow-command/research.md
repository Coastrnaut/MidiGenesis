# Research: MG-696 headless AI song flow

- **Decision**: reuse the studio page's Qt-free calls in the page's order (src/gui/ai_song_flow.cpp). **Rationale**:
  C01-R3 needs the same steps and announcements; a second flow would drift. **Alternatives**: `runFullSongWorkflow`
  (MG-373 study workflow, different plan source and windows; rejected: not the studio flow).
- **Decision**: generation through `orch::Coordinator` over the compiled generation plan (the core of
  `ComposerSessionService::start`). **Rationale**: the GUI service is Qt; its core calls are Qt-free. **Alternatives**:
  linking the GUI service (rejected: Qt in the studio library).
- **Decision**: provider calls only via MG-685 `dispatchProvider`. **Rationale**: one consent/budget/one-call pipeline.
- **Decision**: plan adoption at `generate`, approval of proposals at `approve` with `--approve`. **Rationale**: the
  studio's "approve plan" starts generation; step 5 is the person's decision on the staged changes.
- **Decision**: draft branch name `song-<brief sha12>`. **Rationale**: deterministic for resume and parity.
- **Basis**: Sandve et al. 2013 (doi:10.1371/journal.pcbi.1003285): record intermediate results and seeds; every step
  reports hashes and the seed.
