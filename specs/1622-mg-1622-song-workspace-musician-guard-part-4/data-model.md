# Data model: MG-1622

- **Command-line caller** (Actor::cli): driver person | script | agent_session (MG-1226, from environment markers and the terminal state; never
  stored). New rule: agent_session may not change the lock summary.
- No stored field changes.
