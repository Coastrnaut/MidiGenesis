# Data model: MG-2355

- **RetentionDisclosure** (existing, mg_core): adds `controlledBy` (text, never empty for the five kinds).
- **PrivacyStatement** `retention_control`: text = `controlledBy`; sent = false; placed directly after `retention`.
