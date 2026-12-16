# MG-3628 · MGChart independent acceptance and the stage-4 sound decision (F19)

Programme row F19. Owner decision 115, 2026-12-16; review choices 8C and 10A; decisions 110, 112 and 114.

## Scenarios

1. (P1) An experiment proposes a pair for an under-target title. Before any selection or pointer change, a separate process reads the pair from disk and reproves it against the contract recorded for that experiment. It returns strict pass, retained reference, inconclusive or error, each with exact causes.
2. (P1) A private parent short of 0.90 was used (10A). The final source and credited MIDI are reproved against both the step and the trusted original before any credit.
3. (P2) The proposal changes velocities. The stage-4 sound decision checks every changed velocity cell for a passing audibility receipt. With no host evidence the sound question stays pending; the symbolic verdict is still given.

Edge cases: an exact tie at 0.90 or a gain of exactly 1e-9 is not a pass; a lost or incomparable metric is inconclusive; a source or MIDI hash that differs from the recorded contract is an error; a second proposal for an already credited ID adds nothing.

## Requirements

- FR-1. Reprove in a separate process from files on disk, using only the recorded contract, never the proposing run's in-memory results.
- FR-2. Strict pass needs CHART > 0.90 and both gains > 1e-9 against the step and against the trusted original, complete comparability and cumulative identity.
- FR-3. Identity uses the MG-3607 checks: every hook occurrence and answer keeps its exact intervals and timing, non-hook note starts move by at most 15 ms, and no attack is added, removed or reordered.
- FR-4. Count at most one ID per title. A replay or duplicate adds nothing; restoring a missed historical result is recorded as a correction.
- FR-5. Stage-4 sound decision: every changed velocity cell needs a passing MG-3608 receipt (peak above -60 dBFS, maximum momentary loudness at least -55 LUFS and at least 3 frames above -60 LUFS) through the MG-3627 guard.
- FR-6. The symbolic verdict never waits for a new F27 render. Missing host evidence records the sound question as pending, never as pass and never as a measured failure.
- FR-7. Keep the private, current strict, reversed, audio-qualified and installed states as separate records per title.
- FR-8. Offline only. The scoring rule and the 0.90 gate are unchanged.

## Success criteria

- SC-1. The archived 146 evidence reproves to its recorded verdict and every nonmusical negative control is refused with its named cause.
- SC-2. Fixtures for a tie, a lost metric, a source mismatch, a moved hook onset, a 16 ms nudge and a cell without a receipt each give the expected non-pass verdict.
- SC-3. A run with no host evidence reports the symbolic verdict and a pending sound decision; no record changes the installed state.

## Assumptions

Dependencies: MG-3621 (F14 harness), MG-3624 (F17 bounds), MG-3625 (F18 protocol), MG-3607 (identity), MG-3627 (guard). F27 (MG-1156, MG-1091) supplies host receipts later; MG-3608 supplies cell receipts.
