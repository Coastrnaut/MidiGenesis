# Data Model: MG-1965

- **PlanPromptOptions.markDefaults** (bool, default false). Ignored for prompt version 1.
- **plan.llm.request payload**: new optional `defaultsMarked` (true). Absent = not marked (every older event).
- **studio flow record** (`studio.song` draft): new optional `plan_defaults` ("marked"). Written once when a new flow is
  created; absent in records made before this feature; never removed or changed by a resume.
- Rule: markDefaults for a flow = (record has `plan_defaults` == "marked").
