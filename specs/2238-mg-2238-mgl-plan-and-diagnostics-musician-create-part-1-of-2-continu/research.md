# Research: MG-2238

- Decision: leave `formatDiagnostic` unchanged and add the quote only in mgl_cli output. Rationale: formatDiagnostic feeds
  AI repair prompts (src/orchestration/fix_preview.cpp), the workspace envelope and studio GUI; changing it would change
  model inputs of recorded experiments. Alternative: add the quote to formatDiagnostic (rejected; needs research ruling).
- Decision: quote by token from `location.offset`. Rationale: lexer, parser and semantic diagnostics all set line, column
  and offset; a token is what a musician recognises. Alternative: the whole line (rejected: noisy, long).
- Decision: role table as data passed to a checker, shipped empty. Rationale: AC-3 needs the mechanism; which pairs are
  forbidden is a musical ruling, and any row could stop a stored project compiling. Alternative: promote the existing
  `mgl.arr.instrument_role` warning to an error (rejected: refuses every current cross-role plan, breaks stored projects).
- Decision: content classifier in mg_core, used first by the readers that today decide by `.txt`. Rationale: Qt-free,
  testable without the GUI. Alternative: only change the GUI (rejected: GUI is a split; the core rule is shared).
- Decision: a plan given to a song-text reader is refused with `input.mgl_plan`, not compiled silently. Rationale: no
  silent switch of route; the person is told what to run.
- Verified: no test script matches the `<line>:<col>: error` text form (grep over tests/*.cmake), so inserting the quote
  in mgl_cli text output breaks no existing test; JSON adds a key only.
