# Trace table: node C04 (RP-121)

Sentence-by-sentence audit of `docs/lab/paper/argument-nodes/C04.md` (SC-002). Sources: `claim-evidence-matrix.csv`
rows with `counted = True` (row numbers are file lines), `counterarguments.md` § C04, `experiments.md`,
`argument-map.md` and the final `lit/C04.json` (revised claim and reason texts). Revision-3 merges are cited only where
`lit/review-round3-C04.json` counts them or after this feature's own verification of the red-team
(RP-141, `lit/redteam-C04.json`) works; red-team answers are in each reason's `redteam_response`. Untraced statements: 0.

| Field | Statement | Source |
|---|---|---|
| Claim | Role prompts, plans, sound external checks and declared scopes can structure a composition task within one agent or several | `lit/C04.json` revised_claim sentence 1 (round 4, lead decision 1: mechanisms as head); C04-R1..R4 revised_text; review-round4-C04 proposed_claim_line |
| Claim | Separate specialized agents gained only conditionally (round 5) | revised_claim sentence 2 (review-round5-C04 issue 3, claim_wording); redteam-C04.json claim_verdict; C04-R1 redteam_response CL-01, CL-03; top-level round5_review_response |
| Claim | At matched budgets or workloads most comparisons found parity or loss (CooperBench, Tran and Kiela, OneFlow); Kim et al. only on decomposable tasks (Finance +80.8%, planning -39% to -70%) | C04-R1 contrary: CooperBench (2601.13295), Tran and Kiela (2604.02460), Kim et al. (2512.08296, mean -0.3%, 95% CI -58.7% to +77.2%, task-dependent), OneFlow (2601.12307); wording_log round-4 RP-050 entry |
| Claim | AECP only with harness-checked contracts (+10.6%, 46% more tokens) | C04-R2 links arxiv:2610.06481 (moved from contrary, lead decision 2; Sec 5.1; counted from round 5 after source_url, issue 1); revised_claim sentence 2 |
| Claim | Music comparisons are mixed and unmatched (ComposerX, CoComposer) | C04-R1 link ComposerX (Fig. 4: 0.57-0.77 listener preference over single-agent prompting; directness direct, lead_fix) and contrary arxiv:2509.00132 (Table 2: single GPT-4o 0.12-0.20 above ComposerX, no variance); revised_claim sentence 3 |
| Warrant | R1 role prompts partition a task, which one agent can follow; SPP GPT-4 only | matrix rows 43-46; C04-R1 revised_text; OneFlow; SPP directness_note (Sec 3.4) |
| Warrant | R2 plans help, more when correct, and shared across agents best when checked (Self-Planning, MapCoder, AECP) | C04-R2 revised_text (round 4, lead decision 4); Self-Planning link (Table 1: 48.1% to 60.3%, ground truth 74.4%); MapCoder link (countable per review-round4); AECP link |
| Warrant | R3 sound external checks expose errors (Stechly, Olausson) | C04-R3 revised_text (other-agents arm dropped); matrix rows 50, 52 |
| Warrant | R4 declared scopes reduce spatial, not semantic, conflicts without raising success; NP-Bench 9 scripted scenarios, one author; CooperBench | C04-R4 revised_text and counting; NP-Bench scope_note; CooperBench link (Sec 5, Fig. 5a-b: controlled with/without communication, plus observational first-turn plans); CodeCRDT contrary |
| Warrant | Jointly, R1-R4 partition, plan, check and spatially separate the work, which structures it for one agent or several (joining clause, 2026-12-03, RP-002 FR-002/T046) | `lit/C04.json` revised_claim sentence 1 ("can structure a composition task within one agent or several: role prompts partition ..., plans improve sequential realization ..., sound external checks expose errors ..., declared scopes reduce spatial ... conflicts"); C04-R1..R4 revised_text; no new source |
| Qualifiers | Text and code, mostly preprints; music studies (Whole-Song, AI Song Contest, Cococo) human-steered, indirect or unmatched | C04-R1 AI Song Contest/Cococo entailments; Whole-Song directness_note (indirect, music_domain true) |
| Counterargument | CooperBench: two agents splitting two features about 30% below one agent doing both at matched workload | C04-R1 contrary arxiv:2601.13295 (Abstract; Sec 4, Fig. 4); redteam strongest_counterargument |
| Response | Conceded; the test is a budget-matched single agent following the same role partition | revised_claim sentence 3; C04-R1 redteam_response RT1-02 |
| Experiments | No X1-X7 run uses a language model; RQ04 blocked | `experiments.md` header and §1 Blocked arms |
| Experiments | X4 refused all 80 stale and 80 locked edits | `experiments.md` X4 table |
| Experiments | Stale edits were whole older scores any revision check refuses | `experiments.md` X4 notes ("Stale edits are whole older scores plus one change") |
| Experiments | Concurrent agents and semantic clashes are untested | `experiments.md` X4 notes ("one command-line principal"); C04-R4 redteam_response RT4-02 |
| Edges | depends on C05 (tool-grounded critics) | `argument-map.md` C05 claim; C04-R3 revised_text (deterministic analyzers) |
| Edges | depends on C07 (spatial conflicts only) | `argument-map.md` C07 claim (revision-aware edit contracts); C04-R4 revised_text (spatial scope); review-round4 node_review edges |
| Edges | qualified by C10 (consent) (commit 9c99dd5e, RP-002 edges reconciliation) | `argument-map.md` C10 claim (explicit offline and remote boundaries; consent bounds provider use); `argument-nodes/C10.md` Edges "qualifies C04-C06 (consent bounds provider use; reciprocated)" |
| Edges | qualified by C12 | `argument-map.md` C12 claim (budget reservation and bounded calls) |
| Edges | qualified by C13 | `argument-map.md` C13 claim (symbolic metrics are diagnostics) |

## Edge decisions
- Kept: C05, C07 (depends on); C10 (from commit 9c99dd5e, 2026-12-03, reciprocating C10's "qualifies C04-C06"), C12, C13 (qualified by). None of them depends on C04, so there is no circular support.
- Not proposed: C06 (sibling in pillar P3, no dependency either way); C09 (versioned persistence bears on C04 only
  through C07); C11 (provider boundaries bound cost but are not premises of C04); C10 was listed here until the 2026-12-03 edges reconciliation added "qualified by C10 (consent)". The pillar-level
  dependencies in `argument-map.md` (P3 needs P4 and P5) remain with the lead's merge.

## Word count
Round 5 (review-round5-C04 issues 4 and 8): whole file 273 words by whitespace-separated tokens including heading and Check line (same rule as rounds 3-4; limit 275). Claim and Strongest counterargument lines replaced by node_review proposals; code-review sentence removed from the counterargument (not budget-matched); R2 "best when checked". AECP (R2) and CooperBench (R4) are counted after their source_url additions (simulated R2 8/3, R4 3/2).
Fields only (heading and Check line excluded): 257 words; whole file 274 words (limit 275; round-4 review T030; Qualifiers red-team sentence dropped, per-finding answers stay in `lit/C04.json` redteam_response).
Earlier: 274 after red-team reconciliation T026; 258/275 after round-3 T021; 250 after T015.
Round 6 (review-round6-C04, T034): node_review issues empty and R6-1..R6-4 touch lit/C04.json only, so the node text was not changed by this feature. AECP (R2) and CooperBench (R4) stay counted with their v2 source_url pins (simulated R1 7/2, R2 8/3, R3 4/1, R4 3/2). Whole file 275 words by whitespace-separated tokens including heading and Check line (same rule as rounds 3-5; limit 275); the 273 to 275 change is a concurrent, uncommitted Edges edit (C10 consent) not made by this feature.
2026-12-03 (RP-002 T046): Warrant joining clause added (+20 tokens); six field lines 252 -> 272 by the RP-002 rule (bold labels included; heading, bullet markers and Check excluded; limit 275). No other field changed.
2026-12-03 (RP-121 T037, independent review): joining clause reworded to a plain sentence (same content); six field lines 272 -> 270 by the RP-002 rule. T038: Check line now names review-round6-C04 (pass; outside the count).
