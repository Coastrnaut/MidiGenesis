# Research: MG-2348

- Decision: hint only, no automatic fix. Rationale: a fix changes the offered-fix lists tested by MG-2708
  (`mgl.fix_safety`, `mgl.fix_corpus_unharmed`). Alternative: add `mgl.lex.non_ascii` to `fixedCodes()` (later id).
- Decision: sharp, flat, natural only. Rationale: chord symbols accept one accidental; a `##` hint could mislead.
- Decision: name the chain start from `path_`. Rationale: the stack already exists for cycle reports (MG-881).
- Decision: keep the code `mgl.motif.too_deep` and the limit 64. Rationale: diagnostics keep a stable code; old plans
  keep their outcome.

## Built on 2026-12-31 (from the ledger branch's commit 28261cbc2f, not yet compiled into a program)

- The message keeps its first words "motif references nest deeper than 64 levels"; the names follow after a colon.
- The long chains of T001 are made by the test itself (robust_hints.cmake), so there are no chain fixtures. A chain of 65
  levels was added: there the item over the limit is also the start, so it is named once.
- MG-2695 already puts the character and its code point in the message; only the hint is new. The lexer compares the code
  point instead of the three bytes of T003.
- F5 as written cannot be told apart by the text alone: the test reads the message by its code, so a changed code leaves
  it empty and the case fails.
