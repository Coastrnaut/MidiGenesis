# Research: MG-3553

- Source: ruling §246 in `docs/lab/research-review-audit/rulings-2026-12-10.md` on `research/paper`: 86 of 114 failed direct cells of T1, RR-1 and P3 (240 cells) name an undeclared harmony. Seen after the results, not planned. Corrected by research on 2026-12-13: all of them came from the benchmark client, none in 230 songs of the app's song path. The feature stays as a precaution.
- Checker: "unknown harmony 'x'" gives a "did you mean" hint only for a similar name, else "declare it with HARMONY x { ... }". It never lists the names.
- Decision: the list goes into the hint of the plan checker, not into the diagnostic of the plan language, because the diagnostics are pinned and shared with other tools.
- Decision: the rule goes into the person's turn. Two tests pin the system prompt to the composed catalogue text.
- Seen, not changed: the repair request holds the brief and the findings with line numbers, but not the rejected plan itself. The model must write the plan again without seeing it. Sending it costs tokens; this is a question for the lead and research.
