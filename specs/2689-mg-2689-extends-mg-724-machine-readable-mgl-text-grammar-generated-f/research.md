# Research: MG-2689

1. **Which reference to check**
   - Decision: the lint-clean reference (`midigenesis mgl examples`, midigenesis://guide/mgl/v1, prompt versions 4, 7).
   - Rationale: it is the text people and MCP clients get today; the older one is frozen for old prompt versions.
   - Alternatives: both references (rejected: the frozen one must not gain duties it cannot meet without byte changes).
2. **How "shown" is decided**
   - Decision: first word of an example line or of a `- ` rule line (backticks removed).
   - Rationale: simple, no pattern language, matches how statements are written; the order line ("One statement per
     line, in this order: ...") does not count, so a mere name in a list never satisfies the check.
   - Alternatives: any occurrence of the keyword (rejected: HARMONY and METER also occur as block items, and the order
     line would count).
3. **Where the list lives**
   - Decision: Qt-free core beside the reference (examples.h/.cpp), as data only.
   - Rationale: one home next to the text it qualifies; a later move of a statement into the reference shows as a
     stale entry.
   - Alternatives: a list inside the test (rejected: the reason belongs with the reference); a docs file (rejected: the
     check would parse prose).
4. **How the page is matched**
   - Decision: the EBNF line `<production> = "<KEYWORD>" ...` on docs/mgl/grammar.md.
   - Rationale: the page already has one such line per statement (:59-66 for the four); a heading search would be
     weaker.
