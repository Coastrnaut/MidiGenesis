# Data model: MG-3561

No stored data changes.

- **Place of a section**: name and first bar, shown as "Chorus, bar 17" (bars count from 1). The stored first bar counts from 0.
- **Section lock change** (worked out, never stored): a section of the old version that the new version holds with the same name, first bar, length and settings, only the lock differs. Key `sectionat:<first bar counted from 1>:<name>`.
- **Heard differently**: see `specs/3558-mg-3558-locks-checked-before-saving/contracts/lock-refusal.md`.
