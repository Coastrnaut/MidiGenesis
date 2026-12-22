# Data model

- **RegenSpec.contextSection**: optional int, 1..sections.size(); needs contextAware.
- **ContextWindows** (region context input): optional before window [begin, end), optional after window [begin, end).
- **RegenReport.contextSection** (0 = none) and **contextWindowBegin/End** (ticks of the chosen window).
