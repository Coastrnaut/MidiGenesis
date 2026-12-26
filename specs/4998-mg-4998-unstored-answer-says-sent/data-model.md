# Data Model: MG-4998

- **asked** (window, existing): requests sent in this action, raised before each request.
- **arrived** (window, new): answers handed over to the action in this action; reset with asked.
- State shown at the end, nothing stored:
  - asked = 0 → "Not created: <reason>" (unchanged)
  - asked ≥ 1, arrived ≥ 1 → FR-001 sentence (singular for asked = 1)
  - asked ≥ 1, arrived = 0 → FR-001 first and last sentences with "No answer could be stored: <reason>." (FR-002)
