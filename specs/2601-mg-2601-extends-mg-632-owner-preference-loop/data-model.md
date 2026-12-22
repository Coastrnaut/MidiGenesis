# Data Model: MG-2601

- **OrderPosition**: position (int >= 1, unique), run (non-empty string), cell (int >= 0).
- **TakeBinding**: take (a package variant id), position (an OrderPosition.position).
- **BoundEntry**: VariantWeight (MG-632) + position, run, cell + optional low, high (strength -/+ 1.96 SE; absent when
  not compared).
- **BoundRanking**: package id, provenance, owner_listening, synthetic, entries (MG-632 order), unbound positions.
- **FeatureRow**: id, values (map name -> finite number).
- **TasteModel**: feature names (sorted), means, spreads (> 0), weights, intercept, residual spread s, inverse matrix,
  takes used, provenance.
- **TastePrediction**: id, strength, low, high (low < strength < high), preferred_over_average = 1 / (1 + e^-strength).
- **TastePredictions**: provenance, owner_listening false, model summary, predictions sorted by strength desc then id.

Validation: features of every compared take and every candidate equal the model's names exactly; spreads > 0;
takes used >= features + 2; the MG-632 fit sufficiency is "sufficient".
