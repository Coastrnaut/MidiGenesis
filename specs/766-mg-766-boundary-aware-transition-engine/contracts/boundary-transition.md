# Contract: boundary-aware transition mode (MG-766, R6-201)

## Selection
- Same flag as MG-760: `midigenesis mgl compile PLAN --out FILE.mid [--seed N] [--engine-mode default|boundary-aware]`
  and `midigenesis_ws studio reproduce --mgl FILE --seed S [--engine-mode default|boundary-aware] --json`
  (`engine_mode` in the JSON). No new value, code or exit code; unknown value: exit 2 (MG-760).
- Same plan, seed and mode give the same SMF bytes from both commands.

## Behaviour (boundary-aware)
- Applies to ENGINE cells whose ran engine has category `transition` and whose section is followed by another one.
- Pickup (pitched roles): last note of the last bar -> nearest approach tone of the arrival root in the register,
  held to the boundary; skipped when a declared cadence span ends at the boundary.
- Fill (drums, percussion): last-bar velocities non-decreasing in onset order, never lowered.
- No note added or removed, no random draw; every other cell and track as without this feature; the MG-760 close is
  not applied to transition cells.
- Default mode: byte-identical to the output before this feature.

## Rule set (FR-010)
`transition.pickup_approach`, `transition.pickup_end`, `transition.fill_ramp`. Disjoint from the E29 held-out guard
set; no `seam.` id.

## By-construction labels for the MG-766 arm (FR-011)
| seam id | label | why |
|---|---|---|
| `seam.closing_tonic` | by_construction | the rule sets the pitch of the last note before the boundary (an approach tone, never the arrival root) |
| `seam.closing_long_note` | by_construction | the rule sets that note's end to the boundary |
| `seam.density_step` | by_construction | no onset is added or removed, so it equals the default arm |
| `seam.pitch_jump`, `seam.harmonic_continuity`, `seam.cadence_at_boundary` | measured (held out) | not fixed by the rule |

Wherever these are shown for the MG-766 arm they carry the label and are never cited as evidence. The frozen seam
contract is not edited (FR-012).

Exploratory use (owner decision 2026-12-06, "Add exploratory test"): MG-766 is the engine the E17 exploratory
transition secondary measures, on the 24 variant plans in docs/lab/round6/e17-transition-variants/ (one transition
track each; MG-785 runs it). There too `seam.closing_tonic`, `seam.closing_long_note` and `seam.density_step` stay
by_construction for the MG-766 arm; only `seam.pitch_jump`, `seam.harmonic_continuity` and `seam.cadence_at_boundary`
are measured, claim-free, with the `transition.*` rule counts as a manipulation check.

## Held-out measures (FR-009)
The step and the engine path never call or include the seam metrics, the registry entry points, the cadence checkers
and classifier, the key estimator or a `seam.` filter (plan Design 4); `governance.r6_boundary_transition_heldout`.
