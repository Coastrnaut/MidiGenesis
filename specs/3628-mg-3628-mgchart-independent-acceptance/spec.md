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
- FR-3. Identity (amended for owner decisions 128 and 136, 2026-12-16): no attack is added or removed and every lane keeps its attack count; the MIDI keeps its chunk count and order, tempo map, meter, credit and named lead. Hook and lead re-pitch, register moves, timing and length changes are allowed (decision 128; timing-only gains count). The hook check (MG-3607) is reported but never blocks (decision 136). Note start moves and pitch changes are reported per lane.
- FR-4. Count at most one ID per title. A replay or duplicate adds nothing; restoring a missed historical result is recorded as a correction.
- FR-5. Stage-4 sound decision: every changed velocity cell needs a passing MG-3608 receipt (peak above -60 dBFS, maximum momentary loudness at least -55 LUFS and at least 3 frames above -60 LUFS) through the MG-3627 guard.
- FR-6. The symbolic verdict never waits for a new F27 render. Missing host evidence records the sound question as pending, never as pass and never as a measured failure.
- FR-7. Keep the private, current strict, reversed, audio-qualified and installed states as separate records per title.
- FR-8. Offline only. The scoring rule and the 0.90 gate are unchanged.
- FR-9. Term sets (decision 134): the scorer's CHART and MIDI known sets of the final file equal those of each comparison parent, and the full `analyze --all` known set equals O's. A full-set difference against an intermediate step only is reported, not blocking.
- FR-10. Bytes (decisions 130, 132 and 133): line endings and BOM equal the parent's; against the immediate parent every changed line lies inside the step's recorded spans or is a TAKE line restating existing notes; a change only to comment lines never blocks and is reported.
- FR-11. Listening scope (eligible and suppressed counts) is reported only (decision 131).
- FR-12. Velocity receipts: a note below the immediate parent's or O's lane minimum needs a passing MG-3608 receipt; otherwise zero receipts are needed.
- FR-13. Verdicts: error = an input missing, unreadable or not matching its recorded hash, or a reader failure; inconclusive = verified inputs but a lost, gained or unknown term, a mismatched lead, a failed hard gate or an incomparable pair; retained reference = comparable but a threshold or gain fails; strict pass = every check passes.

## Success criteria

- SC-1. The archived 146 evidence reproves to its recorded verdict and every nonmusical negative control is refused with its named cause.
- SC-2. Fixtures for a tie, a lost metric, a source mismatch, a moved hook onset, a 16 ms nudge and a cell without a receipt each give the expected non-pass verdict.
- SC-3. A run with no host evidence reports the symbolic verdict and a pending sound decision; no record changes the installed state.
- SC-4. The product reproduces the lead's manual reproofs (C:/GIT/MidiGenesis-tmp/f19): 146-s002, 073-s002, 060-s003 and 154-s006 are strict pass; only their hashes and verdicts are committed. A multi-step chain (154) is reproved final-against-parent and final-against-O; step deltas are never summed.

## Assumptions

Dependencies: MG-3621 (F14 harness), MG-3624 (F17 bounds), MG-3625 (F18 protocol), MG-3607 (identity), MG-3627 (guard). F27 (MG-1156, MG-1091) supplies host receipts later; MG-3608 supplies cell receipts.
