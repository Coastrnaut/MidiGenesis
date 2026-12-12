# REV-02 fixes for C03

| link | reason | work_key | fields changed | note |
|---|---|---|---|---|
| 49 | C03-R1 | doi:10.1613/jair.3908 | entailment, limitations | per audit |
| 50 | C03-R1 | doi:10.1145/3108242 | finding, entailment, limitations | finding attributes "any type of constraint" to one VNS system and adds soft cadence handling |
| 51 | C03-R1 | doi:10.1109/taffc.2017.2737984 | directness, limitations | directness set to direct (audit) |
| 52 | C03-R1 | thesis:anders2007-strasheela | directness, limitations | directness set to direct (audit) |
| 53 | C03-R1 | doi:10.5281/zenodo.849479 | entailment, limitations | per audit |
| 54 | C03-R1 | doi:10.1023/A:1009897225381 | directness, limitations | directness set to direct (audit) |
| 57 | C03-R2 | doi:10.1109/taffc.2017.2737984 | entailment, limitations | per audit |
| 58 | C03-R2 | doi:10.5281/zenodo.849860 | entailment, directness, limitations | directness set to direct (audit) |
| 59 | C03-R2 | doi:10.3389/fpsyg.2023.1158172 | entailment, directness, limitations | directness set to direct (audit) |
| 60 | C03-R2 | doi:10.5281/zenodo.851176 | entailment, limitations | per audit |
| 62 | C03-R3 | doi:10.48550/arxiv.2609.23665 | limitations | per audit |
| 63 | C03-R3 | doi:10.1145/3830435.3830954 | entailment, limitations | per audit |
| 64 | C03-R3 | doi:10.48550/arxiv.2404.18081 | entailment, limitations | per audit |
| 65 | C03-R3 | arxiv:2608.12426 | entailment, limitations | per audit |
| 66 | C03-R4 | doi:10.1609/aaai.v32i1.11694 | locator, entailment, limitations | locator: heading p.3, result and Fig. 5 p.5 (checked) |
| 67 | C03-R4 | arxiv:2103.03098 | locator, entailment, counterevidence | locator: Sec 1 list p.2 and Sec 5 p.9 (checked); fixed-seed noise added as counterevidence |
| 68 | C03-R4 | arxiv:2002.06305 | entailment, limitations | per audit |
| 69 | C03-R4 | arxiv:2606.20536 | entailment | per audit |
| 70 | C03-R4 | doi:10.1109/icassp48485.2024.10446663 | entailment, limitations | per audit |
| 71 | C03-R4 | arxiv:2412.07948 | entailment | per audit |

## Not applied
- link 50 (locator only): locator_ok is "partly", but the audit note says the pages match the arXiv copy and names no wrong page, section or table; the attribution problem it raises is fixed in the finding instead. Locator left unchanged.

## Reason wording for the lead
- C03-R1: hard constraints are asserted by design, not measured (links 51, 52, 55); links 52 and 54 show over-constrained or time-out failure paths; no source tests an engine with an external oracle.
- C03-R2 (narrow): every link supports only a directional shift on small samples (5 level means, pooled trials, one tension example, three hand-translated case runs); none supports adherence to a freely chosen setting or shows a response surface.
- C03-R3 (partly): the four counted links support LLM constraint failure and checkability on monophonic ABC only (key only via a hybrid rule); the reason's other figures (Roman-numeral accuracy 26-54%, reranking 0.637, text RLVR 34.64 vs 44.93, variety gap) are not carried by these links and were not audited.
- C03-R4 (partly): no counted link supports its first half (a procedural engine reproduces output from a recorded plan and seed, or hosted LLMs vary at temperature 0 / across GPU setups); all six links are trained-model seed variance or sample-count bias, link 67 reports variance with all seeds fixed, and link 69 shows the sampling-seed share is small for a fixed model.
