# Trace table: node C04 (RP-121)

Sentence-by-sentence audit of `docs/lab/paper/argument-nodes/C04.md` (SC-002). Sources: `claim-evidence-matrix.csv`
rows with `counted = True` (row numbers are file lines), `counterarguments.md` § C04, `experiments.md`,
`argument-map.md` and the final `lit/C04.json` (revised claim and reason texts). Links merged in revision 3
(RP-050..RP-053) await the lead's re-review and are not cited as support. Untraced statements: 0.

| Field | Statement | Source |
|---|---|---|
| Claim | Role prompts can partition a composition task | `lit/C04.json` revised_claim, sentence 1; C04-R1 revised_text; matrix rows 43-46 |
| Claim | Specialized-agent benefit at matched budgets is an untested hypothesis needing budget-matched single-agent baselines | `lit/C04.json` revised_claim, sentence 2 |
| Warrant | R1 role prompts partition a task (ComposerX, ChatDev, Self-collaboration, SPP) | matrix rows 43, 44, 45, 46 (counted) |
| Warrant | R2 upstream plan improves downstream realization (MetaGPT, Self-collaboration; Whole-Song by analogy) | matrix rows 47, 48, 49 (counted); review-round2 C04-R2 note ("by analogy") |
| Warrant | R3 critics with information the generator lacks expose errors (Olausson, Du, Stechly) | matrix rows 50, 51, 52 (counted); C04-R3 revised_text |
| Warrant | R4 schedules expose declared concurrent conflicts (NP-Bench); Brun: unscheduled conflicts persist | matrix rows 53, 55 (counted); review-round2 C04-R4 links (Brun supports the contrast half only) |
| Warrant | No counted link compares specialized agents with one agent at matched budget | matrix rows 43-55 (none is a budget-matched single-vs-multi comparison); review-round2 reasons C04-R1 comment "None budget-matched in tokens" |
| Qualifiers | Mostly text and code; ComposerX and Whole-Song are the only counted music studies, neither budget-matched | matrix rows 43-56 (domains from each work); review-round2 C04-R2 note on Whole-Song |
| Qualifiers | R4 rests on one single-author preprint | review-round2 reasons C04-R4 comment; matrix row 53 |
| Qualifiers | Revision-3 merges await re-review and are not cited | `lit/C04.json` C04-R4 `counting`; merged entries `status` = "merged, awaiting re-review" |
| Counterargument | Multi-agent gains are largely extra inference; Tran and Kiela matched-budget parity | `counterarguments.md` § C04 strongest counterargument |
| Counterargument | Single GPT-4o agent above ComposerX on an aesthetics predictor (CoComposer, Table 2) | `counterarguments.md` § C04 (AudioBox-Aesthetics axes); C04-R1 contrary |
| Response | Conceded; role pipeline not claimed better than one agent (claim sentence already states the hypothesis) | `lit/C04.json` revised_claim ("a hypothesis to test ..., not an expected benefit") |
| Experiments | No X1-X7 run includes a language model; RQ04 blocked | `experiments.md` header and §1 Blocked arms |
| Experiments | X4 refused all 80 stale and 80 locked edits from one sequential principal | `experiments.md` X4 table and notes ("No AI actor or actor distinction; one command-line principal") |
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
Fields only (heading and Check line excluded): 250 words (trimmed by convergence task T015).
