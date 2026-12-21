# Data model: MG-3797

- **Contact counts**: attempts, name lookups, network objects, provider chains, key reads. Whole numbers that only grow.
- **Action result**: name of the action and the counts that grew while it ran. Clean = none grew.
- **Tour state** (existing, MG-603): not seen, declined, skipped, completed. New transition: not seen, tour open, studio
  closed -> skipped.
