# Data model: MG-279

- **Descriptor**: vector<double>; distance = Euclidean (+infinity for different sizes).
- **NoveltyConfig**: k >= 1 (5), addThreshold (0.15), capacity (2000).
- **QdGrid**: lo, hi, bins per dimension; cells = product <= 1 000 000; elites map cell -> {cell, coords, fitness, descriptor, id}.
- **CrowdingDecision**: childFor[2], replace[2].
- **DiversityConfig**: method (novelty | quality_diversity | crowding), evaluations 1..1 000 000, populationSize 2..10 000 (novelty, crowding), novelty, gridLow / gridHigh / gridBins (required for quality_diversity), seed, timeBudgetSeconds >= 0.
- **SearchIndividual<G>**: genome, fitness, descriptor, id ("s0", "e<n>"), parent, novelty.
- **DiversityReport**: method, evaluations, rejected, generations, stopReason, finalSetSize, archiveSize, gridConfigured, gridCells, gridFilled, gridCoverage, qdScore, bestFitness, bestId, meanNearestDistance, distinctDescriptors, fingerprintKnown, fingerprintDuplicateRate, fingerprintMeanNearest; `toJson()`.
- **CompositionSearchOptions**: mutationOps (empty = all), target, descriptorMetrics (baseline ids).

Errors: `diversity.bad_config`, `diversity.bad_grid`, `diversity.bad_descriptor`, `diversity.bad_fitness`,
`diversity.unknown_metric`, `mutation.unknown_op`.
