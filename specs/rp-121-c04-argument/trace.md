# Trace table: node C04 (RP-121)

Sentence-by-sentence audit of `docs/lab/paper/argument-nodes/C04.md` (SC-002). Sources: `claim-evidence-matrix.csv`
rows with `counted = True` (row numbers are file lines), `counterarguments.md` § C04, `experiments.md`,
`argument-map.md` and the final `lit/C04.json` (revised claim and reason texts). Revision-3 merges are cited only where
`lit/review-round3-C04.json` counts them or after this feature's own verification of the red-team
(RP-141, `lit/redteam-C04.json`) works; red-team answers are in each reason's `redteam_response`. Untraced statements: 0.

| Field | Statement | Source |
|---|---|---|
| Claim | Role prompts and explicit plans can partition a composition task | `lit/C04.json` revised_claim sentence 1; C04-R1 and C04-R2 revised_text; matrix rows 43-47 |
| Claim | Specialized agents for multitrack coordination are an untested hypothesis with contrary priors | redteam-C04.json claim_verdict and proposed_claim_wording; revised_claim sentence 3; C04-R1 redteam_response CL-01 |
| Claim | At matched budgets or workloads one agent matched or beat separate agents on average in every comparison found | C04-R1 contrary: Tran and Kiela (2604.02460), Kim et al. (2512.08296, mean -0.3%), OneFlow (2601.12307), single-agent code review (2611.23283), CooperBench (2601.13295); wording_log CL-03 ("on average" adaptation) |
| Claim | A single GPT-4o agent outscored ComposerX (CoComposer) | C04-R1 contrary arxiv:2509.00132 (Table 2); `counterarguments.md` § C04 |
| Warrant | R1 role prompts partition a task, which one agent can follow; SPP GPT-4 only | matrix rows 43-46; C04-R1 revised_text; OneFlow; SPP directness_note (Sec 3.4) |
| Warrant | R2 plans help only when valid and adherence-checked (MetaGPT, MapCoder, CodePlan) | C04-R2 revised_text (lead rule 1); MapCoder and CodePlan links; AECP, Spark to Fire, Valmeekam contrary |
| Warrant | R3 sound external checks expose errors (Stechly, Olausson) | C04-R3 revised_text (other-agents arm dropped); matrix rows 50, 52 |
| Warrant | R4 declared scopes reduce spatial, not semantic, conflicts without raising success; NP-Bench 9 scripted scenarios, one author; CooperBench observational | C04-R4 revised_text and counting; NP-Bench scope_note; CooperBench link (Sec 5, Fig. 5); CodeCRDT contrary |
| Qualifiers | Text and code, mostly preprints; music studies human-steered, indirect or not budget-matched | C04-R1 AI Song Contest/Cococo entailments; Whole-Song directness_note (indirect, music_domain true); ComposerX/CoComposer |
| Qualifiers | Red team RP-141: concede; 49 answers in redteam_response | `lit/C04.json` reasons[].redteam_response (R1 15 incl. CL-01..03, R2 13, R3 12, R4 9) |
| Counterargument | CooperBench: two agents splitting two features about 30% below one agent doing both at matched workload | C04-R1 contrary arxiv:2601.13295 (Abstract; Sec 4, Fig. 4); redteam strongest_counterargument |
| Counterargument | Tran and Kiela, Kim et al. (mean -0.3%), OneFlow and single-agent code review agree | C04-R1 contrary entries; `lit/C04.json` counterargument |
| Response | Conceded; the test is a budget-matched single agent following the same role partition | revised_claim sentence 3; C04-R1 redteam_response RT1-02 |
| Experiments | No X1-X7 run uses a language model; RQ04 blocked | `experiments.md` header and §1 Blocked arms |
| Experiments | X4 refused all 80 stale and 80 locked edits | `experiments.md` X4 table |
| Experiments | Stale edits were whole older scores any revision check refuses | `experiments.md` X4 notes ("Stale edits are whole older scores plus one change") |
| Experiments | Concurrent agents and semantic clashes are untested | `experiments.md` X4 notes ("one command-line principal"); C04-R4 redteam_response RT4-02 |
| Edges | depends on C05 (tool-grounded critics) | `argument-map.md` C05 claim; C04-R3 revised_text (deterministic analyzers) |
| Edges | depends on C07 | `argument-map.md` C07 claim (revision-aware edit contracts); C04-R4 (declared scopes) |
| Edges | qualified by C12 | `argument-map.md` C12 claim (budget reservation and bounded calls) |
| Edges | qualified by C13 | `argument-map.md` C13 claim (symbolic metrics are diagnostics) |

## Edge decisions
- Kept: C05, C07 (depends on); C12, C13 (qualified by). None of them depends on C04, so there is no circular support.
- Not proposed: C06 (sibling in pillar P3, no dependency either way); C09 (versioned persistence bears on C04 only
  through C07); C10, C11 (privacy and provider boundaries bound cost but are not premises of C04). The pillar-level
  dependencies in `argument-map.md` (P3 needs P4 and P5) remain with the lead's merge.

## Word count
Fields only (heading and Check line excluded): 257 words; whole file 274 words (limit 275; red-team reconciliation T026).
Earlier: 258/275 after round-3 T021; 250 after T015.
