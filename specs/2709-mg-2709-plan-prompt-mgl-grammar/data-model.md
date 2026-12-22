# Data Model: MG-2709

- **PlanPromptOptions.grammar**: bool, default false.
- **plan.grammar v1**: catalogue block (header sentence and a trailing line feed); pinned by sha256 in the prompt kit check.
- **Grammar block in a request**: "\n\n" + plan.grammar v1 + the EBNF grammar text, at the end of the system text.
