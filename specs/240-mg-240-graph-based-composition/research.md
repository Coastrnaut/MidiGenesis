# Research: MG-240 Graph-based composition

The graph algorithms are textbook mathematics implemented by original code. Primary sources were located and verified
on 2026-11-30 (Crossref bibliographic records; Euler via the Euler Archive record). Claims are limited to the title,
venue and standard attribution of each algorithm; no article text was read. Added to the register as S101-S105.

## Sources (register; feature map MG-240: S053, S101-S105)

| Id | Source | Used for |
|---|---|---|
| S101 | L. Euler, Solutio problematis ad geometriam situs pertinentis, Commentarii academiae scientiarum Petropolitanae 8:128-140 (1741; presented 1736), Euler Archive E53 | Königsberg bridges; degree condition; not-Eulerian fixture |
| S102 | C. Hierholzer, C. Wiener (1873), Math. Ann. 6(1):30-32, DOI 10.1007/BF01442866 | constructive Eulerian circuit (Hierholzer's procedure) |
| S103 | E. W. Dijkstra (1959), Numer. Math. 1(1):269-271, DOI 10.1007/BF01386390 | shortest paths with non-negative weights |
| S104 | R. C. Prim (1957), Bell Syst. Tech. J. 36(6):1389-1401, DOI 10.1002/j.1538-7305.1957.tb01515.x | spanning-tree growth by nearest vertex |
| S105 | J. B. Kruskal (1956), Proc. AMS 7(1):48-50, DOI 10.1090/S0002-9939-1956-0078686-7 | independent MST oracle in tests |
| S053 | Prusinkiewicz (1986), Score generation with L-systems (existing) | background: graph/grammar structures interpreted as scores |

The functional chord-transition table is an original summary of common-practice tendencies written for this feature;
no source in the register states this table and none is claimed. It is a fixture, not a theory claim.

## Decisions

1. **Library first, strategies on top**: the acceptance asks for a graph oracle and disconnected failure; exposing the
   operations lets tests check them on hand-made graphs, including invalid ones the strategies never build.
2. **Deterministic tie-breaks** (smaller predecessor in Dijkstra, smaller vertex in Prim, insertion order in Hierholzer)
   so outputs are reproducible; the seed changes edge order or choices, never algorithm behaviour.
3. **Scale-step graph** (edges of one and two scale positions): steps and thirds, the commonest melodic moves; hop
   distance has the closed form ceil(d / 2), a cheap oracle.
4. **Chord graph with tonic prolongation** (I -> I) so short requests stay feasible; reachability is steered by BFS
   distances to I, so the last bar is always I without backtracking.
5. **Prim order as form**: each new bar states the variant closest to anything already heard - a gradual-development
   ordering; total weight equals the MST weight (checked by Kruskal).
6. **Comparators**: `random_walk_melody`, `markov_order1` (walk-like lines), `motif_sequence_up`, `motif_repetition`
   (motif statements), `hp_circle_of_fifths`, `hp_descending_thirds` (progressions ending on the tonic).

## Musically meaningful vs arbitrary (honest assessment)

| Strategy | Meaningful aspect | Arbitrary choices |
|---|---|---|
| Scale-graph walk | conjunct line with thirds, never immediately undoing a move | uniform choice; start at the middle |
| Chord-transition graph | functional succession that returns home by the last bar | the table itself; close voicing rule |
| Shortest-path motif | the most direct stepwise route between motif statements | motif shapes; transposition choice |
| Eulerian phrase | every interval among five notes heard exactly once per phrase | K5 on consecutive positions; edge order |
| Spanning-tree form | variants ordered by gradual change from the original | variant set; L1 distance |

No aesthetic or perceptual claim is made; no listening evaluation was run.

## Provenance and licence

Original implementation, MIT; no code copied; no network access at runtime.
