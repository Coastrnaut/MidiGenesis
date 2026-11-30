# Data model: MG-213 Transition specialist

- **TrDevice**: Pickup | Fill | Harmonic | Silence | Thinning | Sweep | Ramp (`trDeviceName`: pickup, fill, harmonic, silence, thinning, sweep, ramp); `trDeviceStrategy(device)` gives the catalog strategy.
- **TrBoundary**: from, to (section labels), bar (first bar of `to`, 1-based), tick, energyChange, pickupTracks, fillTracks, silence (bool), connection (`dominant` | `common_tone` | `none` | `unknown`), chordBefore, chordAfter, crossing (notes sounding across the boundary).
- **TrFinding**: code (`tr.abrupt`, `tr.harmonic_gap`, `tr.hanging_note`, `tr.out_of_range`), severity (warning; info for the harmonic gap), bar, boundary ("from->to"), tracks, tick, pitch, explanation.
- **TrOptions**: maxFindings 500.
- **TrReview**: boundaries, findings, summary, commentary, provenance, error (`orch.tr.no_boundaries`), truncated.
- **TrRequest**: into (section after the boundary), track, device ("" = every transition strategy for the role), candidates 1..8, strategies (optional).
- **TrCandidate**: id, strategy, device, seed, window (start, end ticks), notes (window notes after), outOfRange (count, 0 for every returned candidate), confirmed (bool), metrics, distanceToCurrent, score, rationale, transaction.
- **TrResult**: candidates, dropped, error, provenance.

Errors: `orch.tr.no_boundaries`, `orch.tr.bad_request`, `orch.tr.locked`, `orch.tr.infeasible`.
