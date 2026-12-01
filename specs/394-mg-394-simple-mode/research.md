# Research: MG-394 Simple mode

Sources S674, S675 (docs/research/sources.json); note docs/round3/research/simple-mode.md.

- Decision: an inline, non-modal page that names the next action by its label (Create song, Listen, Open in Edit) and
  keeps the modal composition dialog as More options. Rationale: S674 (NN/g, Wizards) - wizards help novices but add
  clicks for repeat use and block other work when modal; label the next step by name. Alternatives: modal wizard
  only (classic J1 path: 4 primary actions plus a save dialog in the MG-314 baseline).
- Decision: the empty song shows its state, one sentence of guidance and the description field with Create song.
  Rationale: S675 (NN/g, empty states) - communicate status, teach in context, offer a direct pathway.
- Decision: progress = the job's actual state words from the job manager; no percentage, no time estimate
  (AutoCreator section 4; trust language MG-313).
- Decision: offline brief compilation with the existing prompt compiler and planner (no new music compiler), explicit
  settings override the prompt (user control; S310 guideline on scope and correction).
- Decision: separate harness mode for the Studio 2.0 journey so the committed classic baseline stays comparable.
