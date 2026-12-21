# Data model: MG-3775

- PlanSectionState (computed, not stored): label (section name), fromBar, toBar (1-based inclusive, from the plan
  preview), state: `plan not approved` | `waiting for your approval` | `needs attention` | `approved` |
  `not finished` | `no section work`. Rule order as in the spec's clarifications.
