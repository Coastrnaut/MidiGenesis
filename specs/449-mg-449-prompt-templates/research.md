# Research: MG-449 Prompt templates

- **Decision**: Refuse invisible, format and bidirectional control characters in templates and typed values.
  **Rationale**: S802 (text can be stored in a different order or with invisible parts than it is displayed, so what a
  reviewer sees differs from what a program processes) and S803 (default-ignorable and bidirectional formatting
  characters confuse display; tools should reveal them). For short prompt text there is no legitimate need for them.
  **Alternatives**: show them visibly (UTS #55's editor approach; heavier and still confusing in a brief).
- **Decision**: Rendering is pure substitution with visible values; the preview is exactly the brief text.
  **Rationale**: S439/S441 (prompt injection hides instructions in content; mitigation includes keeping instructions
  separate from untrusted data and reviewing inputs); S800 (separate instructions and inputs). **Alternatives**: hidden
  system text appended per template (rejected by the acceptance gate).
- **Decision**: Refuse artist/work references with the existing MG-249 detector. **Rationale**: constitution (no artist
  imitation) and consistency with the lead composer and genre specialist.
- **Decision**: Built-in templates as JSON text parsed by the production parser. **Rationale**: one tested schema for
  shipped and future templates. **Alternatives**: C++ structs (would bypass the schema checks).
