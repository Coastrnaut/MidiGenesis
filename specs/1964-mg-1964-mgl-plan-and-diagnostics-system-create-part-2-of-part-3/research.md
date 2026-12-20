# Research: MG-1964

- **Decision**: A new catalogue version `plan.repair` v3 for the wording. **Rationale**: MG-625 pins every prompt text; a
  changed text is a new version. **Alternatives**: editing v2 in place (breaks the pin rule).
- **Decision**: "Minimal conflict set" = deduplicated (code, location) pairs of the failed checks (hard) and the
  unenforced advisories (soft). **Rationale**: the checks are independent findings; there is no solver whose
  unsatisfiable core could be minimised. **Alternatives**: a delta-debugging core over plan statements (costly, not asked).
- **Decision**: Quote `sentMgl` (the text as the model wrote it, MG-1982) bounded at 16 KiB. **Rationale**: it is what
  the reasons' line:column point into and what the repair report compares against; 16 KiB keeps the turn well under
  the 64 KiB reply limit. **Alternatives**: the raw reply (never stored or resent, MG-593 rule).
- **Decision**: v2 and v3 prompt versions both use the new wording; the planner default (v2) therefore changes repair
  turn bytes. **Rationale**: AC-3 asks for the product's repair turn, not an opt-in arm.
