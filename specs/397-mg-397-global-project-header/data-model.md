# Data model: MG-397

- **HeaderInput** (derived per refresh, never stored): song title; branch name; branch is main; storage mode
  (legacy / attached / read-only); revision token text ("w1-<seq>-<hash>" or "legacy-<n>"); save view (MG-337);
  legacy dirty and has-path flags; optional checkpoint view (MG-343); provider badges; running provider job count.
- **HeaderView**: save state (7 values, see contract), saved revision (only when Saved), safe revision (last committed
  head when not Saved), retry offered (only Save failed), draft flag (branch is not main), six elements each with
  text, tooltip and spoken name.
- **HeaderProvider**: badge (Offline, Claude, Local model, Other provider, Unknown provider), display label, number of
  routes (default/role/task) using it.
- State rules: Saved <- tracker Saved and a revision (token sequence, else head sequence); otherwise never Saved.
  Save failed is sticky in the tracker; the header follows it.
