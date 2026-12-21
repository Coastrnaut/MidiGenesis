# Data Model: MG-3843

- **Request role label** (`StructuredRequest.role`, MG-833): 0..32 printable characters; for the five generation
  specialists it equals the role name: `form_specialist`, `melody_specialist`, `bass_specialist`, `rhythm_specialist`,
  `orchestrator`. Record only: never serialised to a provider, never hashed. A label set by the caller wins.
- **Specialist provenance** (`SpecialistOutput.provenance.role`): set to the specialist's role once the role is a
  specialist role; empty for a role that is not one (nothing is sent then).
- **Provider attempt record** (MG-833 provider ledger): its `role` is the request label.
No state transitions change.
