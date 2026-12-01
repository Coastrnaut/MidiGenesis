# Research: MG-375 Full song workflow

Source S745 (note `docs/round3/research/mg-375-full-song-workflow.md`); reused S580 (tool-use pricing), S743/S744.

## Decision 1: measure tool use with an evaluation harness, not by assumption

- Decision: the same study runs as plan-only and tool-use variants and the report compares final symbolic metrics,
  repair turns (errors), calls, tool calls, tokens and cost.
- Rationale: S745 recommends evaluating tools on realistic multi-step tasks with verifiable outcomes and tracking
  accuracy, tool calls, tokens and errors; the owner amendment makes benefit a hypothesis until MG-375 measures it.
- Alternatives: enable tools by default (rejected: unmeasured cost, owner amendment).

## Decision 2: identical mock scripts for both variants

- Decision: both mock variants answer from the same native material and the same error schedule; only tool turns
  differ, so the comparison isolates the cost of tool turns and shows that the harness works. It says nothing about
  real models.
- Alternatives: mocks that "improve" with tools (rejected: would fabricate a benefit).

## Decision 3: few, read-only tools

- Decision: the tool-use variant offers only the three read-only evaluation tools (well under the 20-tool cap).
- Rationale: S745 warns that many overlapping tools distract agents and cost tokens; S580: tool definitions are input
  tokens of every request.

## Decision 4: sections are hard boundaries

- Decision: tasks are whole-bar windows inside one section; sustains crossing a section end are clipped (counted).
- Rationale: FR-003; MG-362 refuses changes outside a task scope.
