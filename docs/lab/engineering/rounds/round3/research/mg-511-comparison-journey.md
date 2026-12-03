# MG-511 Comparison journey: research notes

Round 3 research note (one file per feature). Source S906 is registered in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md; its arXiv abstract page was read live on 2026-12-01 as a read-only page fetch (the
journal page refused automated access). Claims are paraphrased. Nothing was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S906 | Shneiderman, Human-Centered Artificial Intelligence: Reliable, Safe & Trustworthy (arXiv:2002.04087, 2020) | Abstract | High human control can be combined with high automation; such designs are argued to be reliable, safe and trustworthy and to support self-efficacy and creativity. | Many assistant candidates, every decision by the person, everything durable across restart: the journey asserts that only the person's acceptance changes main and that nothing is lost or sent on reopen. | Automatic promotion of the best-ranked candidate. | `test_comparison_journey_sqlite`; `core.comparison_journey_standalone` |

## Limitations

- Conceptual framework (abstract only); no human evaluation was performed. The journey is automation, not user research.
