# Research: The Compose box names the AI that is asked

- **Decision**: name the box in `configureWizard`. **Rationale**: it branches on the same setting as `composeFromWizard`, which picks the
  receiver, so name and receiver have one source. **Alternatives**: a name inside the window's own code: it doesn't know the provider.
- **Decision**: the name follows the choice also when Claude can't be used. **Rationale**: the tooltip then says what Claude is missing;
  "local LLM" beside that reason would be false again. **Alternatives**: a neutral name "Plan with AI": hides who is asked.
- **Decision**: no model name and no "paid". **Rationale**: the lead's order (2026-12-25); both would be new promises that must stay true
  while the window is open. **Alternatives**: research's fuller sentence, kept in the spec under "Not in this feature".
