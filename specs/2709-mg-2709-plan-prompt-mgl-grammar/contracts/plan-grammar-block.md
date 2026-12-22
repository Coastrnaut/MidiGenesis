# Contract: plan.grammar (MG-2709)

- Option: `PlanPromptOptions::grammar` (default false).
- On, version 2..7: `system = system_without + "\n\n" + render("plan.grammar", 1) + mglGrammarEbnf()`; user turns and max tokens unchanged.
- Off, or version 1: request bytes and `llmPlanRequestDigest` unchanged.
- Order with lessons: lessons block, then grammar block.
