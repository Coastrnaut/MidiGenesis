# Research: MG-406 Shell integration

- Decision: compare the two live windows (menu-bar walk, key sequences, docks) instead of a hand-written list.
  Rationale: a list can drift; the windows are the truth. Alternatives: a static table in the capability map (kept as
  documentation, not as the gate).
- Decision: flip the default only at startup (`chooseShell`), keep `Options::shell` empty = classic.
  Rationale: existing classic tests keep testing classic; the flag stays the single switch. Alternative: change the
  Options default (would silently move hundreds of tests to Studio 2.0).
- Decision: separate dock arrangement keys per shell (S769: a saved main-window state names docks and toolbars by
  object name and carries a version; restoring one shell's state into the other's panel set shows or hides the wrong
  docks). Alternative: one shared key (scrambles both).
- Decision: shared preferences read from the same per-user settings keys (S768: one settings store per user, keys
  grouped by prefix, missing keys fall back to defaults). Alternative: copy settings at first start (two copies drift).
- Decision: an unknown shell name starts the default shell with a message. Alternative: refuse to start (a typo in a
  shortcut would lock the person out).
