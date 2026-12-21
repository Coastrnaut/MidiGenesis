# Data model: MG-2207

- **Prompt word**: text span of the prompt (FR-002): letters, digits and bytes >= 0x80, joined by `-`, `'`, `.`, `/`
  between two of them, and a trailing `#` after a letter.
- **Unsupported word list**: ordered, distinct (ASCII case-insensitive) words as first written (FR-001, FR-003).
- **Unsupported-word notice**: `""` for an empty list; `notice: unsupported words ignored: "w1", "w2"` otherwise;
  `notice: prompt too long to check for unsupported words` for more than 2,000 words (FR-005, FR-011).
- **FallbackReport.unsupportedNote**: the notice of the offline plan; empty when a model made the plan.
