# Data model: Reproduction tracks (RP-222)

- **Leg**: id (W, A-L1, A-L2, A-L3, M-L1, M-L2, M-L3), step (W / Linux / macOS), input set (REV-13), commit 3190b5597.
- **Receipt**: leg, SHA (commit + binary manifest sha256), OS, toolchain, patch status (none / patched), inputs, log
  path and sha256, origin label, outcome label, per-entry verdict counts (reproduced / within tolerance / failed /
  not reproduced), conflict flag, reviewer line.
- **Origin label**: `same-host` | `WSL host and toolchain change` | `independent (verified)` | `same-team
  cross-platform (independence not verified)` | `patched` | `not_run`.
- **Outcome label**: exactly one of `exact` | `tolerance` | `unavailable`.
- State per leg: empty → run (after X06 and the previous step's review) → receipt filled → research review.
