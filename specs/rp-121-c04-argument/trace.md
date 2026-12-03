# Trace table: node C04 (RP-121)

Sentence-by-sentence audit of `docs/lab/paper/argument-nodes/C04.md` (SC-002). Sources: `claim-evidence-matrix.csv`
rows with `counted = True` (row numbers are file lines), `counterarguments.md` § C04, `experiments.md`,
`argument-map.md` and the final `lit/C04.json` (revised claim and reason texts). Revision-3 merges are cited only where
`lit/review-round3-C04.json` (round-3 independent review) counts them; round-3 fixes applied by RP-050..RP-053 and
convergence tasks T016-T021. Untraced statements: 0.

| Field | Statement | Source |
|---|---|---|
| Claim | Role prompts can partition a composition task | `lit/C04.json` revised_claim, sentence 1; C04-R1 revised_text; matrix rows 43-46 |
| Claim | Specialized-agent benefit for multitrack coordination is untested in music | `lit/C04.json` revised_claim (CoComposer is the only music single-vs-multi comparison); C04-R1..R4 notes ("no music study") |
| Claim | Outside music, two budget-matched studies (Tran and Kiela; Kim et al.) found no average benefit | C04-R1 contrary (Tran and Kiela; Kim et al. arxiv:2512.08296, Sec 4.2 mean -0.3%); review-round3 node_review claim; revised_claim (two budget-matched studies) |
| Warrant | R1 role prompts partition a task (ComposerX, ChatDev, Self-collaboration, SPP) | matrix rows 43, 44, 45, 46 (counted) |
| Warrant | R2 upstream plan improves downstream realization at extra inference cost (MetaGPT, MapCoder) | matrix row 47 (counted); C04-R2 MapCoder (Table 8 cost); review-round3 links (MapCoder countable) and r2_revised_text_review |
| Warrant | In HMAS one central planner did better still | C04-R2 HMAS (Table I: CMAS above HMAS-1 in all four tasks); review-round3 links C04-R2 HMAS |
| Warrant | R3 critics with information the generator lacks expose errors (Olausson, Du, Stechly, CriticGPT) | matrix rows 50, 51, 52 (counted); C04-R3 CriticGPT (review-round3: countable for the first clause) |
| Warrant | R4 schedules expose declared concurrent conflicts (NP-Bench); Brun: unscheduled conflicts persist | matrix rows 53, 55 (counted); C04-R4 counting.counted_now |
| Qualifiers | Mostly text and code; music studies ComposerX, Whole-Song (by analogy), AI Song Contest, Cococo are human-steered or not budget-matched | matrix rows 43-56; C04-R1 AI Song Contest and Cococo entailments (round-3: hand stitching; tool bundle); review-round2 C04-R2 note on Whole-Song |
| Qualifiers | Round-3 countable links R1-R4: 7, 7, 5, 2 | review-round3 node_review qualifiers (R1 +3, R2 +4, R3 +2, R4 +0 on 4, 3, 3, 2 counted); C04-R4 counting |
| Qualifiers | R4 rests on one single-author preprint | review-round2 reasons C04-R4 comment; C04-R4 argument_note; matrix row 53 |
| Counterargument | Multi-agent gains are largely extra inference; Tran and Kiela matched-budget parity | `counterarguments.md` § C04 strongest counterargument |
| Counterargument | Kim et al.: mean -0.3% over 260 configurations, 39-70% losses on sequential planning | C04-R1 contrary arxiv:2512.08296 (Sec 4.2; PlanCraft hybrid -39.1%, independent -70.0%); review-round3 contrary_reviews |
| Counterargument | Single GPT-4o agent outscored ComposerX on an aesthetics predictor (CoComposer) | `counterarguments.md` § C04 (AudioBox-Aesthetics axes); C04-R1 contrary |
| Response | Conceded; role pipeline not claimed to beat one agent | `lit/C04.json` revised_claim ("a hypothesis to test ..., not an expected benefit") |
| Experiments | No X1-X7 run uses a language model; RQ04 blocked | `experiments.md` header and §1 Blocked arms |
| Experiments | X4 refused all 80 stale and 80 locked edits from one sequential principal | `experiments.md` X4 table and notes ("No AI actor or actor distinction; one command-line principal") |
| Experiments | Stale edits were whole older scores any revision check refuses | `experiments.md` X4 notes ("Stale edits are whole older scores plus one change"); review-round3 node_review X4 caveat |
| Edges | depends on C05 | `argument-map.md` "P3 needs P4/P5" and C05 claim; C04-R3 revised_text (critics in MidiGenesis are deterministic analyzers) |
| Edges | depends on C07 | `argument-map.md` C07 claim (revision-aware edit contracts); C04-R4 (parallel work needs declared scopes) |
| Edges | qualified by C12 | `argument-map.md` C12 claim (budget reservation and bounded calls) |
| Edges | qualified by C13 | `argument-map.md` C13 claim (symbolic metrics are diagnostics) |

## Edge decisions
- Kept: C05, C07 (depends on); C12, C13 (qualified by). None of them depends on C04, so there is no circular support.
- Not proposed: C06 (sibling in pillar P3, no dependency either way); C09 (versioned persistence bears on C04 only
  through C07); C10, C11 (privacy and provider boundaries bound cost but are not premises of C04). The pillar-level
  dependencies in `argument-map.md` (P3 needs P4 and P5) remain with the lead's merge.

## Word count
Fields only (heading and Check line excluded): 258 words; whole file 275 words (limit 275, round-3 convergence task T021).
Earlier: 250 words after T015.
