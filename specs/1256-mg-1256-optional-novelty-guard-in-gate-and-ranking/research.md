# Research: MG-1256

## R1 Novelty measure
- Decision: `development.novelty_ratio` (registered, Descriptor kind): windows of four intervals heard for the first time.
- Rationale: named in the source finding (G-09) and already registered with a card; reading it keeps metrics untouched
  (metrics are in flight in another slot).
- Alternatives: fingerprint distance to the held archive (already used by MMR for diversity; novelty here is
  within-song surprise, a different axis).

## R2 Tie-break versus weight
- Decision: tie-break only (Clarifications Q1).
- Rationale: brief adherence comes first in the loop (MG-758/761); a weight could trade a hard check for novelty.

## R3 "decided selection"
- Decision: `noveltyDecided` on an entry = guard on and, among the candidates with an equal loop objective that were
  ordered behind it, at least one has a different novelty (so without novelty the order could differ);
  `selection_decided_by_novelty` = some select step of the run has reason `better_novelty`.
- Rationale: observable from the archive report and the steps, no new state.
