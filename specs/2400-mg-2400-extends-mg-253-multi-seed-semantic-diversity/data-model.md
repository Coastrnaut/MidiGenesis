# Data Model: MG-2400

- **Voice** (internal): last pitch, last onset; notes in onset order.
- **Registry entry**: adds `disabledReason` (string; empty when enabled or disabled through `setEnabled`).
- **DiversityResult.disabled**: id plus reason ("no reason recorded" when empty).
