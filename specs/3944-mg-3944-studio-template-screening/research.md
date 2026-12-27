# Research: MG-3944

## R1 Source of the result
- Decision: `explainTemplateScreening(t)` for rows and the area; `screeningNoticeText` for the lines; `explainScreening(value,
  parameterId)` for typed values.
- Rationale: ledger AC-2 (matches the core); the notice text already shortens long runs of hidden characters.
- Alternatives: `templateSafetyIssues` (gives a message, no explanation or position).

## R2 Planting a template with hits
- Decision: a test seam `setTemplateSourceForTest(std::vector<PromptTemplate>)` replaces the list's source; the planted
  templates are built in memory (parseTemplate refuses them, by design).
- Rationale: every built-in passes the screening, so AC-1/AC-2 need planted hits; the built-in catalogue stays unchanged.
- Alternatives: a hidden import path (out of scope).

## R3 Which typed values to explain
- Decision: on a screening refusal (codes composer.template.hidden, .override, .artist), every typed value with a non-empty
  explanation list, in parameter order; any other refusal adds nothing.
- Rationale: clarification 2; ledger AC-3 (no guess).
