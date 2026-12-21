# Data model (MG-1275)

- ArmLimits: five integers (ranges in the spec clarifications).
- Arm: `id`, `agents` (int), `parts` [{`role`, `tools` [string]}], `limits` (ArmLimits as JSON keys max_steps, provider_calls_per_session,
  provider_calls_per_role, output_tokens_per_session, tool_turns_per_role).
- Plan: `offline` true, `provider` null, `provider_calls` 0, `arms` [multi_agent, single_agent].
