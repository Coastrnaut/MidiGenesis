# Research: MG-5068

- The words: `src/mgl/parser.cpp`, `harmonyItem`: CLOSE, OPEN, DROP2, DROP3, SPREAD. The page's `hitem` line has the same five.
- The shapes: `voicingShape` and `applyVoicing` in `src/mgl/directives.cpp`. The page's words match each, MG-2035's `DROP3` on three
  voices included. Missing on the page: the guard `voices.size() >= 3` over different pitch classes, and the check against notes that still sound.
- What the ledger's line meant ("wrong") isn't written down; MG-4837 changed the same lines on 2026-12-27 or later. Decision: close what is still missing.
- `mgl_heard_words_check` tests the shapes of a four-note chord, not the page. Decision: a new case beside it.
