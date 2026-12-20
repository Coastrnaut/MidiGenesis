# Data model: MG-1439

- Input: `curve` 1..512 values in [0, 1]; `candidates` 1..32 (id = file name, Composition).
- TensionRankRow: `id`, `rank` (1-based; JSON null when unranked), `distance` (optional), `barsUsed`, `barsUnmeasured`,
  `tension` (per curve bar, optional), `densityCorrelation` (optional), `reason` (unranked only:
  "no bar of the curve has pitched notes").
- TensionRanking: `rows` (ranked by distance ascending, ties in input order, then unranked), `pooledCorrelation`
  (optional, over all ranked candidates' used bars).
