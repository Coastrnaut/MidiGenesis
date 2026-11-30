# Research: MG-280 Local refinement

## Existing code inspected

- MG-091 `evolve()` works on whole pieces; no region restriction, no acceptance rules beyond elitism. Unchanged.
- MG-277 `applyMutation` with a `MutationTarget` region already guarantees lock and region preservation and
  returns typed errors; it is the move set here.
- MG-274 (Pareto ranking, another agent) is not yet present on this branch, so a minimal `dominates` predicate is
  defined locally (same textbook definition); it can be unified when MG-274 merges.

## Decisions

- **Stochastic first-improvement hill climbing** with a strict improvement threshold of 1e-12, which avoids
  drifting on plateaus.
- **Simulated annealing** with Metropolis acceptance and geometric cooling. The random draw is made only for
  non-improving moves with T > 0, so T0 = 0 reproduces hill climbing exactly (oracle).
- **Bounded beam**: elitist merge of kept and new distinct states, top `beamWidth` by score; duplicates removed by
  canonical JSON.
- **Pareto acceptance** in the style of Pareto local search: accept non-dominated proposals and keep a bounded
  non-dominated archive.
- **Audit** of out-of-region notes per proposal (defensive; MG-277 already guarantees it).
- Rejected: tabu search (needs move-attribute memory per operator), restarts (can be layered by callers).

## Sources (primary literature; independent implementations)

Bibliographic data comes from the author's prior knowledge. These sources were **not re-verified online in this
offline run** and are not yet in `docs/research/sources.json`; they are listed in
`docs/research/round2-musical-intelligence.md` as pending register verification.

- **Kirkpatrick, S., Gelatt, C. D. & Vecchi, M. P. (1983).** Optimization by simulated annealing. *Science*
  220(4598), 671-680. DOI 10.1126/science.220.4598.671. Claim used: accept worsening moves with probability
  exp(-delta/T) under a decreasing temperature schedule, which allows escape from local optima. Limitation:
  convergence guarantees need impractically slow cooling; schedules are heuristic.
- **Metropolis, N., Rosenbluth, A. W., Rosenbluth, M. N., Teller, A. H. & Teller, E. (1953).** Equation of state
  calculations by fast computing machines. *Journal of Chemical Physics* 21(6), 1087-1092.
  DOI 10.1063/1.1699114. Claim used: the acceptance criterion min(1, exp(delta / T)).
- **Russell, S. & Norvig, P.** *Artificial Intelligence: A Modern Approach*, 4th ed., Pearson (2020/2021),
  chapter on local search. Claim used: definitions of stochastic hill climbing and local beam search.
  Limitation: textbook summary, not original research.
- **Deb, K., Pratap, A., Agarwal, S. & Meyarivan, T. (2002).** A fast and elitist multiobjective genetic
  algorithm: NSGA-II. *IEEE Transactions on Evolutionary Computation* 6(2), 182-197. DOI 10.1109/4235.996017.
  Claim used only for the definition of Pareto dominance (>= on all objectives, > on at least one). No NSGA-II
  machinery is implemented.
- Register entries S011 (MorpheuS, constrained patterns with tension, local search over music), S047 (constraint
  programming for music) and S048 (rule-based harmonization) from the feature map provide context only.

## Known-objective oracle

Lead notes in bars 0-3 of an 8-bar C-major fixture. The objective is -sum |pitch - 67| over those notes, with the
move "motif.step_one_note" (one diatonic step). Every unlocked note can reach 67 by steps, and locked notes
contribute a fixed term, so the optimum is exactly -sum over locked notes of |pitch - 67|.
