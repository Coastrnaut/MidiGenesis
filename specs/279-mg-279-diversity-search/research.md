# Research: MG-279 Diversity search

## Existing code inspected

- MG-088 `select()` adds a diversity bonus (symbolic Jaccard distance) to elitist truncation; no archive, grid
  or niching. Unchanged.
- MG-270 `analyzeBatchDiversity` (public): fingerprint duplicate rate and nearest distances; reused in the report.
- Round-1 baseline metrics (`metricCatalog`, `computeMetrics`, `findMetric`): cheap, normalized 0..1; used as
  descriptors. Registry families beyond the baseline are not used as descriptors because `computeAllMetrics`
  also renders audio (MG-269), which is too costly per evaluation.

## Decisions

- **Three independent candidates behind one driver**, generic over the genome. This lets exact toy oracles test
  the algorithms apart from music.
- **Novelty**: mean distance to the k nearest neighbours in archive and population; threshold admission; bounded
  archive. Selection by novelty only, with no fitness term, as in the original formulation.
- **Quality-diversity grid**: fixed uniform grid with clamping; elites replaced only on strictly greater fitness,
  so ties keep the incumbent deterministically; parent chosen uniformly among elites.
- **Deterministic crowding**: similarity-based pairing; the child wins only when strictly fitter.
- **Budget** counts refused variations, which guarantees termination.
- Rejected: multi-objective selection (MG-274 owns Pareto ranking), adaptive or CVT grids (more parameters and
  less exact oracles).

## Sources (primary literature; independent implementations, no code or text copied)

Bibliographic data comes from the author's prior knowledge. These sources were **not re-verified online in this
offline run** and are not yet in `docs/research/sources.json`; they are listed in
`docs/research/round2-musical-intelligence.md` as pending register verification.

- **Lehman, J. & Stanley, K. O. (2011).** Abandoning objectives: Evolution through the search for novelty alone.
  *Evolutionary Computation* 19(2), 189-223. DOI 10.1162/EVCO_a_00025. Claim used: novelty is measured as the
  average distance to the k nearest neighbours in behaviour space among the archive and population, with
  archive admission by threshold. Limitation: results there are on maze and biped domains, not music; novelty in
  a descriptor space is only as meaningful as the descriptors.
- **Mouret, J.-B. & Clune, J. (2015).** Illuminating search spaces by mapping elites. arXiv:1504.04909.
  Claim used: a grid over behaviour descriptors keeps the best solution per cell, and new candidates come from
  variations of randomly selected elites. Limitation: the grid resolution is a design choice; coverage depends
  on the descriptor ranges.
- **Mahfoud, S. W. (1995).** Niching methods for genetic algorithms. PhD thesis, University of Illinois at
  Urbana-Champaign (IlliGAL Report 95001). Claim used: in deterministic crowding, children compete with the more
  similar parent, which preserves several niches. Limitation: the original pairs crossover offspring; here each
  parent is varied once by mutation.
- Register entries S050 (Miranda & Biles 2007, evolutionary computer music) and S063 (Sturm et al. 2019,
  research that matters for music creation) from the feature map provide context only.

## Toy oracle design

10 x 10 integer genomes, steps of +-1 (leaving the grid is a typed refusal), descriptor (x/9, y/9) on a
10 x 10 grid. Each genome owns exactly one cell, so a complete quality-diversity search has the exact score
sum over all genomes of f(x, y).
