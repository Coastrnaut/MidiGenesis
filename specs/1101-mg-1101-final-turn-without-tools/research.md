# Research: MG-1101

## R1 Tools withheld vs tool_choice none
- Decision: empty tool list (plan wording "the request has no tool list"); no added prompt text.
- Risk: a provider may refuse a history containing tool blocks when no tools are listed. Then the provider failure is
  the invalid outcome (no retry with tools). The Claude adapter's behaviour is checked on a recorded transport only;
  whether to send `tool_choice: none` with tools instead is a lead item if the official API documentation requires it.
- Alternatives: `tool_choice: none` (keeps the tool list; contradicts "no tool list"); flattening tool blocks into text
  (changes the conversation; rejected).

## R2 Reserve
- Decision: reuse the journal's `beforeSend` (iteration limit + 1); the budget-backed journals (MG-485/MG-1079) reserve
  the worst case there. No new hook.

## R3 Default
- Decision: off in the library; on in the probe and studio role tasks (recorded fixtures unchanged).
