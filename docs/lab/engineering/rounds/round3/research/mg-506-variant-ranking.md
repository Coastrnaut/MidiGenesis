# MG-506 Variant ranking: research notes

Round 3 research note. One new source (S894) and registered sources (S111, S039, S310) inform MG-506; all are recorded
in docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S894 | Carbonell & Goldstein, The Use of MMR (SIGIR 1998) | 2 Maximal Marginal Relevance | Build the list step by step, maximizing a weighted difference between relevance and the highest similarity to items already chosen; the weight is user-tunable. | Variety moves near-duplicates down by variety x similarity, and each row names the penalty and the earlier position. | Clustering round-robin (rejected). | `core.variant_ranking` diversity checks |
| S111 | Deb et al. 2002 (registered via MG-274) | Objective scale | The existing objective scale maps more / less / target band to 0..1. | Metric criteria use that scale; it describes closeness to the stated preference, not quality. | New scale (rejected). | values equal `objectiveValue` |
| S039 | Bradley & Terry 1952 | Model | Paired comparisons estimate strengths. | The person's choices become 1/(1+e^-s); uncompared candidates are unknown. | Win counts only (rejected: no estimate). | values equal an independent fit |
| S310 | Amershi et al., Guidelines for Human-AI Interaction | G11 make clear why the system did what it did | Explain the system's behaviour. | Every position carries the numbers that placed it and an inputs fingerprint. | Unexplained score (rejected). | explanations, reproducible fingerprint |

Decisions without an external source:

- Relevance is the weighted mean of known criterion values; unknown values are listed with the known share of weight,
  never counted as zero; "unknown last" is the person's option; no known criterion means last place with the reason.
- Ties: higher known share, then the given order (task storage order for a whole task).
- Ranking writes nothing and has no approval or promotion path.

Limitations:

- Fingerprint similarity is a melodic-rhythmic measurement, not perceived similarity.
- A provisional (insufficient) choices estimate is used only when the person gives it weight, and is labelled.
