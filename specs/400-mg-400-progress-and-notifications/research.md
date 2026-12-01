# Research: MG-400 Progress and notifications

Sources S724 (new), S720 and S721 (MG-397); note docs/round3/research/notifications.md.

- Decision: routine results are status messages that never take focus; errors that need no immediate decision are
  banners, not dialogs. Rationale: S724 (WCAG 2.2 Understanding SC 4.1.3) - status messages inform about results,
  waiting, progress and errors without changing context; they must be exposed to assistive technology without moving
  focus. The Qt equivalent is an accessible Alert event on the banner. Alternatives: message boxes (take focus, modal
  spam); status bar only (S721: easily overlooked, unsuitable for crucial errors).
- Decision: banner content follows the MG-313 trust language (what happened, what is safe, what is not saved, actions).
  Rationale: docs/round3/ux/trust-language.md and messages.json; S720 (visibility of system status).
- Decision: job summary shows actual counts by state only. Rationale: AutoCreator section 4 (no invented
  progress/ETA). Alternative: progress bars per job (JobManager progress is coarse and not a measurement).
