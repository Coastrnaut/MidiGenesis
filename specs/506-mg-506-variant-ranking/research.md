# Research: MG-506 Variant ranking

Sources: S894 (new, Carbonell & Goldstein, SIGIR 1998: maximal marginal relevance), S111 (registered, Deb et al. 2002:
the existing multi-objective ranking scale), S039 (registered, Bradley & Terry), S310 (registered, Amershi et al.: make
clear why the system did what it did).

## Decision: weighted mean of known criteria on the existing 0..1 objective scale
- Rationale: the MG-274 objective scale already maps "more / less / target band" to 0..1 without claiming quality;
  averaging only known values with the known share shown keeps unknowns visible instead of treating them as 0.
- Alternatives: Pareto fronts only (rejected for this view: no single order to read; still available in MG-274);
  imputing unknowns (rejected: fabricates measurements).

## Decision: diversity by maximal marginal relevance
- Rationale: S894 combines relevance with novelty by choosing, step by step, the item maximizing a weighted difference
  between its relevance and its maximum similarity to items already selected, with a user-tunable weight; variety 0
  reduces to the plain relevance order. Similarity is the existing transposition- and tempo-invariant fingerprint.
- Alternatives: clustering then round-robin (rejected: harder to explain per position).

## Decision: explanation and inputs fingerprint; no promotion
- Rationale: S310 asks to make clear why the system did what it did; each row lists the numbers that placed it. The
  ranking writes nothing and has no approval path (Round 3: explicit promotion only).
