# Data model: MG-3793

- **LintOptions.engineCells** (bool, default false).
- **lint.engine.precondition finding**: severity error; track; section; location = the track statement; path
  `/tracks/<i>`; message `engine E refuses track 'T' in section S: [code] message`; hint = `gen::fallbackHint` text
  (measured minimum bars and span next to the section's bars and the register span).
- **PlanPromptOptions.version** 4 (default stays 2): kit rules, lint-clean model reference, ranges block.
- **plan.ranges v1**: template; rendered lines `- ROLE: LOW..HIGH (lo..hi)` per pitched role and
  `- engine: B bars, S semitones` per engine with limits.
