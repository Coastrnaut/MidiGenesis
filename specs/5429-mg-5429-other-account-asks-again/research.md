# Research

- **Decision**: a salted checksum over name and key ("salt:sum"). **Rationale**: MG-4337 already uses it for the consent of the AI verbs; it
  recognises a replaced key and shows nothing. **Alternatives**: the name only (misses a replaced key); the masked key (part of a key).
- **Decision**: the last check of a request (`lastCheck`) compares again. **Rationale**: the provider chain asks it directly next to the
  connection, "after consent and every change of key or account" (provider.h). **Alternatives**: binding the key to a run (new key handling).
- **Decision**: a run that meets another account ends through `mustStop`. **Rationale**: that exit exists (MG-5313) and makes nothing offline in
  place of the role. **Alternatives**: `cancel()` from the window (arrives after the role has fallen back to offline).
- **Decision**: one question box for all four ways. **Rationale**: FR-007.
