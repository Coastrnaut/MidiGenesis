# Round 6 results registry

Rendered by `python -I scripts/experiments/evidence.py results write` from the result files only (42 entries of docs/lab/round6/experiments-r6.md; raw p only, Holm runs in R6-090). Do not edit.

| id | title | weight | family | claims | status | outcome | estimate | interval | p_raw | mde | reason |
|---|---|---|---|---|---|---|---|---|---|---|---|
| E01 | X1b local determinism census and /fp ablation | check | - | C20-R1, C03-R4, C20-R3 | not_run | - | - | - | - | - | - |
| E02 | Plan ablation suite: brief-level adherence and off-target effects (agent-written and recorded LLM plans) | contrast | C02-R1 | C02-R1, C17-R1, C15-R4, C15-R3, C20-R4 | not_run | - | - | - | - | - | - |
| E03 | X3b compiled-song parameter adherence | contrast | C16-R1 | C03-R2, C16-R1, C16-R3, C17-R4 | not_run | - | - | - | - | - | - |
| E04 | Within-song detector calibration against planted labels | contrast | C15-R2 | C15-R2, C18-R2, C19-R2, C14-R3 | not_run | - | - | - | - | - | - |
| E05 | Validator error rates | contrast | C05-R2 | C05-R2, C05-R3, C01-R2 | not_run | - | - | - | - | - | - |
| E06 | X4b edit contracts under several principals | contrast | C07-R3 | C07-R3, C07-R1, C04-R4 | not_run | - | - | - | - | - | - |
| E07 | X5b MIDI export roundtrip | check | - | C08-R2, C08-R4, C08-R1 | not_run | - | - | - | - | - | - |
| E08 | X8 kill-and-recover over real histories | contrast | C09-R1 | C09-R1, C09-R2, C07-R2 | not_run | - | - | - | - | - | - |
| E09 | Seed variance of metrics and composite | check | - | C13-R4, C13-R1 | not_run | - | - | - | - | - | - |
| E10 | Composite exploitation probe | contrast | C13-R3 | C13-R3 | not_run | - | - | - | - | - | - |
| E11 | X7b selection comparison and missingness audit | census | - | C14-R1, C14-R2, C14-R4 | not_run | - | - | - | - | - | - |
| E13 | Telemetry and stored-attempt mining | census | - | C12-R1, C12-R3, C11-R4, C11-R3 | not_run | - | - | - | - | - | - |
| E14 | RQ12 mocked provider fault grid | check | - | C12-R3, C11-R4 | not_run | - | - | - | - | - | - |
| E15 | Canary egress test | check | - | C10-R1, C10-R3, C10-R4 | not_run | - | - | - | - | - | - |
| E17 | Seam baseline | contrast | C17-R3 | C02-R3, C17-R3 | not_run | - | - | - | - | - | - |
| E26 | End-to-end autonomous rerun reproducibility | check | - | C20-R1, C20-R4, C20-R3 | not_run | - | - | - | - | - | - |
| E29 | Autonomous loop vs one-shot best-of-N at matched compute (with repair-vs-resample and stop-rule secondaries) | contrast | C06-R1 | C06-R1, C06-R3, C06-R4, C02-R4, C12-R4 | not_run | - | - | - | - | - | - |
| E31 | Album coherence: album loop vs shared bible vs independent songs | contrast | C18-R2 | C18-R1, C18-R2, C18-R3, C18-R4 | not_run | - | - | - | - | - | - |
| E32 | Near-duplicate guard calibration and album duplicate rate | contrast | C18-R4 | C18-R4, C19-R2, C18-R2 | not_run | - | - | - | - | - | - |
| E34 | Injection containment against a worst-case scripted model | by_construction | - | C10-R3, C05-R1, C06-R4, C07-R3 | not_run | - | - | - | - | - | - |
| E35 | Schema fuzz rejection census on both tool paths | by_construction | - | C05-R3, C11-R2 | not_run | - | - | - | - | - | - |
| E36 | Tool-safety enforcement census (propose-only, subsets, limits) | by_construction | - | C05-R1, C06-R4, C07-R3, C12-R1, C12-R2 | not_run | - | - | - | - | - | - |
| E39 | Specification curve over the final confirmatory primaries | census | - | C20-R3, C14-R4, C13-R4, C13-R2 | not_run | - | - | - | - | - | - |
| E41 | Metamorphic census of metrics, engines and analyzers | check | - | C13-R1, C20-R2, C20-R3, C03-R1, C15-R4 | not_run | - | - | - | - | - | - |
| E42 | Brief-paraphrase robustness of the offline parser | check | - | C01-R1, C01-R3, C03-R3 | not_run | - | - | - | - | - | - |
| E43 | Known-groups and graded sensitivity of metrics to their constructs | contrast | C13-R1 | C13-R1, C15-R2, C15-R3, C17-R2 | not_run | - | - | - | - | - | - |
| E44 | Effective number of metrics on untouched realisations | census | - | C13-R1, C13-R4, C14-R1, C14-R2 | not_run | - | - | - | - | - | - |
| E46 | Performance scaling census of engines, analysis and the song pipeline | census | - | C20-R4 | not_run | - | - | - | - | - | - |
| E47 | Critique counterfactual fault recall | contrast | C04-R3 | C04-R3, C06-R4, C06-R1 | not_run | - | - | - | - | - | - |
| E48 | Critique checker validity, stored-critique support and explanation consistency | check | - | C04-R3, C05-R1, C06-R4 | not_run | - | - | - | - | - | - |
| E49 | MGL grammar-fuzz census | check | - | C01-R2, C05-R3, C20-R3, C03-R4 | not_run | - | - | - | - | - | - |
| E50 | Diagnostic information and fix effectiveness (mechanical repairer) | contrast | C05-R3 | C05-R3, C06-R1, C02-R4, C01-R2 | not_run | - | - | - | - | - | - |
| E51 | Theory-checker precision, recall and disagreement | check | - | C15-R4, C15-R1, C13-R1, C03-R1, C02-R3, C17-R3 | not_run | - | - | - | - | - | - |
| E52 | Key-estimation accuracy, agreement and chord-map circularity | contrast | C01-R4 | C01-R4, C01-R3, C13-R1, C20-R2 | not_run | - | - | - | - | - | - |
| E56 | Descriptive re-analysis of the MG-286 recorded arms (P001..P030) | reanalysis | - | C05-R1, C01-R2, C02-R4, C11-R1 | not_run | - | - | - | - | - | - |
| E57 | LLM plan plus engines vs the parser-only route on the tuning prompts (descriptive re-measurement) | reanalysis | - | C01-R1, C01-R2, C02-R4, C13-R1 | not_run | - | - | - | - | - | - |
| E58 | Recorded-plan re-analysis: recompile drift by cause, constructs, repair funnel and seed variance | reanalysis | - | C20-R2, C01-R2, C06-R1, C11-R1 | not_run | - | - | - | - | - | - |
| E59 | Trivial-generator controls for the headline metrics (per provider, one import path) | contrast | C13-R1 | C13-R1, C13-R2, C02-R4 | not_run | - | - | - | - | - | - |
| E60 | X4c stale-base refusal on planted edit cases (documented property) | by_construction | - | C07-R1 | not_run | - | - | - | - | - | - |
| E63 | Parser-only route on held-out phrasings: non-inferiority of held-out coverage to the tuning rate (E57b) | contrast | C01-R3 | C01-R3, C01-R4 | not_run | - | - | - | - | - | - |
| E64 | X6b metric null control and graded perturbations on varied material | check | - | C13-R1, C13-R4 | not_run | - | - | - | - | - | - |
| E65 | X2c adherence over the non-default genre presets | check | - | C02-R4, C01-R1 | not_run | - | - | - | - | - | - |
