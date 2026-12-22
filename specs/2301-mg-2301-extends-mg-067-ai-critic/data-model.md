# Data Model: MG-2301

- **CritiqueException**: `bar` (1-based, >= 1), `bars` (>= 1, bar + bars - 1 <= song bars), `reason` (1..200 bytes).
- **CritiqueLoopConfig.exceptions**: 0..16 CritiqueException.
- **CritiqueRoundRecord.exceptions**: the loop's exceptions (empty when none); JSON `exceptions` only when non-empty.
- **Rollback reason**: `keeps intentional exception bars <a>-<b> (<reason>)`, prefixed to the round's own reason.
