# Data Model: MG-193

- **Objective** (as MG-192): {`metric`, `sense` more|less|target, `low`, `high` 0..1, `weight` 0..100}; 1..8.
- **evolve.operators** → `mutations` [{`id`, `family`, `version`, `description`, `changes`, `preserves`, `pitched`}],
  `crossover_kinds` [names], `refinement_methods` [names], `catalog_version`.
- **evolve.rank**: `session_id`, `project_id`, `include_project` (default true), `candidates` 0..16 ids, `objectives`,
  `unknown_policy` incomparable|pessimistic → `ranked` [{`id`, `rank`, `front`, `crowding`?, `preference`?, `values` per objective,
  `unknown_objectives`}], `fronts`, `archive`, `note`.
- **evolve.mutate**: target + `op` (catalog enum), `track` −1..255, `start_bar` 1..100000, `bars` 0..1000, `seed` → `report`
  {`op`, `track`, `region_start`, `region_end`, `parameter`, `changed`, `added`, `removed` (≤ 256 ids each), counts, `description`},
  `revision` (unchanged).
- **evolve.recombine**: `session_id`, `project_id`, `candidate_a`?, `candidate_b`?, `kind` enum, `track` −1..255, `seed` →
  `spans` [{`unit`, `start_bar`, `bars`, `parent`, `track`, `source_start_bar`}], `origins` {`a`, `b`, `repaired`}, `chords` {`a`,
  `b`}, `repairs` (≤ 50), `transpose`, `notes`.
- **evolve.refine**: target + `method` hill_climb|beam|annealing|pareto, `objectives`, `ops`? (≤ 16 catalog ids), `track`,
  `start_bar`, `bars`, `iterations` 1..100 (20), `seed` → `initial_score`, `best_score`, `proposals`, `accepted`, rejections,
  `stop_reason`, `changed_notes`, `trajectory` (≤ 100).
- **evolve.search**: target + `base_revision`, `genes` 1..4 [{`track`, `section` | `from_bar`+`to_bar`, `strategies` 1..8}],
  `objectives`, `population` 2..16 (8), `generations` 1..8 (3), `max_evaluations` 1..64 (24), `keep` 1..4 (1), `seed` →
  `individuals` (lineage), `population_final` [ids with front], `stored` [{`individual`, `candidate_id`, `revision`,
  `transaction`}], `report` {`evaluations`, `rejected`, `generations`, `stop_reason`, `budget`}, `diversity`
  {`mean_nearest`, `distinct_genomes`}, `replay` {`seed`, `deterministic`}.
