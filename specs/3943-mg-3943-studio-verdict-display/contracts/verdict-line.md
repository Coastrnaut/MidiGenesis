# Contract: reasoning-setting verdict line

Helper (src/gui/reasoning_verdict_text.h, Qt Widgets-free text helper in mg_gui):
- `QString reasoningVerdictLine(const mg::ai::AuditRecord& r);` wording per data-model.md, word = `r.effortAccepted`
  ("" -> "not audited").
- `QString noCallYetLine();` -> `Reasoning setting: not audited. No call has been made from this window yet.`

Provider studio (src/gui/provider_studio.h): label `providerReasoningVerdict` (accessible description "Reasoning setting
verdict", its text is the spoken name; word wrap) directly under `studioLastCheck`; `QString reasoningVerdictText() const`. It starts with
`noCallYetLine()` and is set from `chain.audit().records.back()` after every call that reached the audit layer (success
or failure); a call refused before the audit layer leaves the previous line.

Never in the line: reasoning text, prompt or answer text, a key, a credential.
