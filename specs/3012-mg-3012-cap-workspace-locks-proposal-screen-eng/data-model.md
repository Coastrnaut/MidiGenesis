# Data Model: MG-3012

- **ApplyAnswer**: `applicable` (bool), `code` (string, empty when applicable; one of Apply's refusal codes),
  `reason` (string, empty when applicable; non-empty plain words otherwise).
- Rules: first failing check in Apply's order; asking stores nothing (no version, reservation, approval or event).
