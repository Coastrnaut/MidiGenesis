# Research: MG-222 Constrained melody search

Sources are textbook concepts; no code or melodies were consulted or copied.

1. **Melody as a constraint-satisfaction problem**
   - Decision: model a melody as ordered variables (slots) with unary domains (scale, range, chord tone) and binary constraints between neighbours (leap limit, step-in/step-out).
   - Rationale: standard CSP formulation (Russell & Norvig, *AIMA*, ch. 6); constrained music generation surveys (e.g. Anders & Miranda 2011, "Constraint programming systems for modeling music theories and composition", ACM Computing Surveys) treat melody rules this way.
   - Alternatives: global constraint solver library (rejected: new dependency, licence review).

2. **Bounded dynamic programming (min-cost)**
   - Decision: Viterbi-style DP over (slot, pitch) minimising |interval| plus small seeded per-node noise for variety; exact optimum under the rule set.
   - Rationale: binary chain constraints make the problem a path in a layered graph (Bellman 1957).

3. **Forward checking**
   - Decision: depth-first backtracking with seeded value ordering; after each assignment prune the next slot's domain using pairwise and history rules (gap-fill after a leap of 5 or more semitones, i.e. a fourth or more, at most two repeats) and check the end target remains reachable; node budget 200000.
   - Rationale: Haralick & Elliott 1980 (forward checking); gap-fill / leap recovery is classical melodic practice (Fux 1725; Meyer 1956 gap-fill).

4. **Bidirectional phrase completion**
   - Decision: forward reachable sets from a fixed opening figure, backward sets from a fixed close (2-1 or 7-1); pick a meeting pitch in the intersection at the middle slot; complete each half by constrained random walk.
   - Rationale: meet-in-the-middle search (bidirectional search, Pohl 1971).

5. **Cadence targeting**
   - Decision: beam search whose score adds a penalty when the remaining slots cannot reach the phrase target; final note restricted to the target pitch class (dominant for half cadence, tonic for authentic), penultimate by step for authentic cadences, cadence note lengthened.
   - Rationale: Caplin 1998 (*Classical Form*) cadence typology.

6. **Exact endpoint, uniform sampling**
   - Decision: count completions backwards (long double) and sample forward proportional to counts — exact uniform sampling over all valid lines.
   - Rationale: counting-based uniform sampling of constrained sequences (Pachet & Roy 2011 "Markov constraints" use a related backward-propagation idea; our sampler is uniform, not Markov-weighted).

7. **Interval budget**
   - Decision: DP over (slot, pitch, motion used) counting paths whose total motion lies in [lo, hi]; uniform sampling among them.
   - Rationale: resource-constrained shortest path / knapsack layering.

8. **Rhythm-conditioned rules**
   - Decision: per-bar rhythm cells from a fixed palette; long notes on strong positions -> chord tones; notes shorter than a beat -> step in and step out; DP min-cost with noise.
   - Rationale: non-chord-tone theory (passing and neighbour tones are approached and left by step; Aldwell & Schachter, *Harmony and Voice Leading*).

**Strong beats**: bar downbeat; plus beat 3 in 4/4 and beat 4 in 6/8 (compound duple). Assumption recorded in spec.
