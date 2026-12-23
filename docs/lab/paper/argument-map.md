# Argument map: how the 20 claims combine (RP-118..RP-137)

Status: skeleton, 2026-12-03. A claim node is the page that argues one claim (C01 to C20). It is filled by its argument task once its four tasks for reasons and evidence
(RP-038..RP-117) are done. Evidence counts come only from `claim-evidence-matrix.csv` (counted links) and the paper's
own experiments (X1-X7, X8 on recorded LLM plans, and the exploratory RC1 entries, E and two digits, of manuscript Section 6). Nothing here is a quality or listening claim. Short forms are explained in the [list at the end](#short-forms-and-terms).

## Combined thesis
Replaced 2026-12-03 (RP-165 pass 2) to match the manuscript's thesis sentence (Section 1) after X8. The older wording (RP-002 T060a)
claimed timing, density and velocity parameters and cost and network boundaries. The
nodes and experiments do not test these (velocity has no pinned parameter; boundaries are design only). The text was checked against the
20 nodes' Claim (final): it makes no comparative or quality claim beyond the nodes.

Revised 2026-12-04 (RP-165 pass 3) to match the split thesis of the manuscript. Claims about the program's fixed base (the substrate) now stand apart from what the
models wrote. The number of recorded cells that the accepted plans came from and the repair turns are named.

On one machine and the pinned build, MidiGenesis's deterministic substrate makes the realisation of recorded
LLM-written plans reproducible: all 183 plans that an earlier build had accepted from Claude and Qwen (of 229 recorded
cells, after up to two validator-guided repair turns; the product allows one) remained valid, realised
byte-identically on rerun and identically to the output recorded on the earlier build (10 changed core files apart),
and survived decompilation and recompilation except for 8 same-pitch overlapping notes. Separately, as a description
of the model output rather than of the substrate, the 176 plans scored copied the stated key and the hinted tempo into
their metadata, and the 10 whose prompt stated a metre copied it; the compiler does not check these against the brief
(X8, descriptive, one recorded sample per cell, 30 development prompts). Around this, seven offline tests (X1-X7) show that the engines
repeat for fixed inputs, that the command-line workspace refuses stale-token, locked-flag and invalid whole-score
edits at the granularity it checks, and that explicit plan fields and parameters such as `density` are checkable
targets (integer `density` levels gave distinct outputs; fractional levels were truncated), with the design limits stated in the manuscript (Section 5.9). Untested: velocity control through MGL, cost
and network boundaries (design only), persistent locks across actors, whether LLM-written plans beat direct note
writing, whether roles or tools help, and how models compare. LLM outputs are recorded, not reproducible. Symbolic
metrics serve as diagnostics of selected constructs (C13, open), so the thesis claims no better music, quality or
listening benefit.

The thesis joins five pillars, and all five must hold. Each pillar rests on its claims, and the pillars depend on each other
as shown.

| Pillar | Claims | Role in the thesis |
|---|---|---|
| P1 Plan, then realise | C01, C02, C03, C17 | A validated plan with procedural engines states checkable targets without training a model. Whether it yields long-form structure is untested (X8 counts the constructs models wrote, not their effect) |
| P2 Musical control surfaces | C15, C16, C18 | Harmony, motifs, rhythm and expression are explicit, so they are settable and measurable. The album layer (C18) is merged but not evaluated, so album constraints are stated and checkable only |
| P3 Grounded collaboration | C04, C05, C06 | Roles, executable tools and bounded revision are designed to act on observable facts rather than unsupported judgements. No experiment tests roles, tools or revision (design only) |
| P4 Safe, recorded state | C07, C08, C09, C20 | Transactions, open formats and versioning keep accepted work intact at the checked granularity. Pinned artifacts, stable interfaces and recorded trails can make the deterministic offline path (seeded generation, MGL compilation, export, metrics) re-executable and inspectable (tested on one machine and one build). LLM results are recorded, not reproducible. Repetition is not replication, robustness or correctness |
| P5 Bounded operation and honest evaluation | C10, C11, C12, C13, C14, C19 | Privacy, provider, budget and rights boundaries, and metrics treated as diagnostics with trade-offs kept |

## Dependency structure (from the node Edges lines)
Each node's Edges line is the source of truth. An edge is a link between two claims. An inferential edge (one that carries part of the argument) holds in this map only when both nodes state it
with inverse labels (such as "supports" and "supported by"). The others would be listed under "Not reciprocated" below and do not carry the argument.
Reconciled 2026-12-03 (RP-002 phases 9-10; labels made exact inverses in phase 11). Every inferential edge is stated
on both sides with inverse labels, and every non-inferential link uses "relates to" on both sides.
- **P1 → P2:** the plan is where the control surfaces (the musical settings a plan can state) live. C15, C16, C17 and C18 each depend on C01; C01 lists each
  as "depended on by". C01 relates to C06 (non-inferential): plan fields are checkable targets a deterministic check
  can use; C06 states it too.
- **P1 + P4 → re-execution:** the deterministic offline path is seeded generation, MGL compilation, export and metrics (X1).
  With pinned artifacts (C20, on which C03 depends) it gave byte-identical output for a fixed plan and seed on one machine
  and one build. X8 adds the 183 LLM-written plans an earlier build had accepted: their output is identical to that build's hashes. C20 claims re-execution and inspection of that path only; LLM results are recorded, not
  reproducible. A repeat on Linux on the same computer gave the same 1,670 songs; no cross-machine test exists. Repetition is not replication, robustness or correctness.
- **P3 needs P4:** revision is bounded because state is versioned and edits follow fixed rules. C06 depends on C09; C04
  and C05 depend on C07; C07 supports C06; each is stated on both sides.
- **P3 needs P5:** diagnoses rest on metrics that are diagnostics, not quality (C13 qualifies C05 and C06; both nodes say so). C14
  qualifies C06's candidate selection (both nodes say so).
- **P5 qualifies everything:** C13 and C19 set what may not be concluded. C13 states its qualification of C02, C03,
  C04, C05, C06, C08, C15, C16 and C17, and each states "qualified by C13". C10-C12 limit the cost and disclosure of P3
  (C10 → C04, C05, C06 and C12 → C04, C05, C06, all reciprocated).

## Edges
Allowed relation labels are supports, depends on and qualifies (limits what the other claim may say), with their inverses supported by, depended on by and
qualified by. "relates to" is the only non-inferential label and carries no argument. One edge uses inverse labels in
its two nodes (A supports B, B supported by A; A depends on B, B depended on by A; A qualifies B, B qualified by A).
Edges are written provider → dependent: the claim that supports or limits the other one stands first.

Reciprocated inferential edges (both nodes state them, with inverse labels):

| Edge | Relation |
|---|---|
| C03 → C01 | C01 depends on C03 (realisers); C03 depended on by C01 |
| C01 → C08 | C08 depends on C01 (exports compiled output); C01 depended on by C08 |
| C01 → C15, C16, C17, C18 | each depends on C01 (motif plans, timing parameters, section plans, album plan); C01 depended on by each |
| C01 → C20 | C20 depends on C01 (its repeatability and X1: its deterministic realisation is part of the re-executable offline path); C01 depended on by C20 (X1) |
| C02 → C15 | C02 supports C15 (R2, motif recurrence); C15 supported by C02 |
| C02 → C17 | C02 supports C17 (R1, R3: section recurrence, boundaries); C17 supported by C02 |
| C03 → C15, C16, C17 | each depends on C03; C03 depended on by each |
| C03 → C18 | C03 supports C18; C18 supported by C03 |
| C20 → C03 | C03 depends on C20; C20 depended on by C03 |
| C05 → C04 | C04 depends on C05 (tool-grounded critics); C05 depended on by C04 |
| C05 → C06 | C06 depends on C05; C05 depended on by C06 (checks) |
| C07 → C04 | C04 depends on C07 (parallel edits; spatial conflicts only); C07 depended on by C04 |
| C07 → C05 | C05 depends on C07 (transactional edits); C07 depended on by C05 (proposals) |
| C07 → C06 | C07 supports C06 (locks, scopes); C06 supported by C07 (locks) |
| C09 → C06 | C06 depends on C09; C09 depended on by C06 (rollback) |
| C09 → C12 | C12 depends on C09 (records); C09 depended on by C12 (spend records) |
| C09 → C19 | C19 depends on C09 (in-workspace audit trail only); C09 depended on by C19 |
| C09 → C20 | C09 supports C20 (auditability only); C20 supported by C09 (auditability only) |
| C10 → C04, C05, C06 | C10 qualifies each (consent bounds provider use); each qualified by C10 |
| C10 → C09 | C10 qualifies C09 (the full request is not stored; the brief, the plan and role answers from tool use are); C09 qualified by C10 (opt-in transcripts) |
| C10 → C11 | C10 qualifies C11 (bounds remote calls); C11 qualified by C10 (consented runs, same minimised payload) |
| C10 → C12 | C10 qualifies C12 (consent); C12 qualified by C10 (consent) |
| C11 → C12 | C12 depends on C11 (caps); C11 depended on by C12 (shared caps) |
| C20 → C11 | C20 supports C11-R1 (fixed interface) and qualifies C11; C11 supported by C20 (R1) and qualified by C20 |
| C12 → C04, C05, C06 | C12 qualifies each (roles spend); each qualified by C12 |
| C13 → C02, C03, C04, C05, C06, C08, C15, C16, C17 | C13 qualifies each (metrics are diagnostics); each qualified by C13 |
| C13 → C14 | C14 depends on C13 (diagnostic objectives); C13 depended on by C14 |
| C14 → C06 | C14 qualifies C06's candidate selection; C06 qualified by C14 (candidate selection) |
| C15 → C17 | C15 supports C17; C17 supported by C15 (motif recurrence) |
| C17 → C18 | C17 supports C18; C18 supported by C17 |

Non-inferential links (both nodes state "relates to"; carry no argument):

| Link | Relation |
|---|---|
| C01 - C06 | relates to (plan fields are checkable targets a deterministic check can use) |
| C02 - C03 | relates to |
| C07 - C09 | relates to (shared premises: Gray, Haerder-Reuter, Pillai; counted once) |
| C07 - C20 | relates to (X4: C20 concedes that X4's harness postdates its run) |
| C08 - C20 | relates to (X1 repeatability; X5 re-captured warnings) |
| C13 - C19 | relates to (similarity screens are diagnostics) |
| C14 - C20 | relates to (X7 negative delimits only what it could detect) |
| C15 - C16 | relates to (complementary pitch and timing controls) |
| C16 - C17 | relates to (energy parameter, X3) |
| C16 - C18 | relates to (tempo) |
| C18 - C19 | relates to |
| C19 - C20 | relates to (provenance) |

Not reciprocated (stated by one node only; not used in the argument until the other node states it or drops it):

None (2026-12-03, RP-002 phase 11, checked mechanically by parsing every node's Edges field: each label has its
inverse in the other node).

Changes in phase 11 (2026-12-03): one-sided labels made inverse (C01, C03, C05, C07, C09, C11, C13 and C20 now read
"depended on by" where the other node states "depends on"); grouped ranges written out (C01, C10, C12, C13); the C01 -
C06 link restored as "relates to" (C06 states it); C15 - C16 added as "relates to" (pitch and timing controls), replacing
the old pillar label; pillar co-membership labels ("P4 with", "shares premises") replaced by "relates to" where the
nodes give a content reason (C07 - C09, C07 - C20, C08 - C20) and dropped where they gave none (C07 - C08, C08 - C09;
the pillar table holds co-membership); C09 - C20 is the inferential "supports" edge only.

Dropped earlier: C01 → C06 as an inferential edge (C06 never stated it; now only "relates to"), C01 - C02
(non-inferential, independent evidence; neither node lists the other), C16's pillar-only C15 note. Label repairs
(RP-002 T043): C05 reads "qualified by C13". Node label fixes applied 2026-12-03: C10 labels its C09 edge "qualifies
C09"; C18 drops "proposed" on C01; C20 reads "depends on C01" instead of "takes over".

Displaced reasons and negatives are not edges: C01's old R3 and X1 moved to C20 and its old R4 to C07 (C20 "depends on
C01", C07's old "R4 from C01" removed from its Edges); C08 "no C05 edge"; C11's former C04 and C13 edges dropped
(unreciprocated); C15 "no C14 edge" removed (X7 is named in its Experiments).

## Claim nodes
Each node, filled by its argument task, records:
- the final wording;
- the warrant (why the reasons, taken together, lead to the claim);
- qualifiers (limits on the claim);
- the strongest counterargument, with its rebuttal or concession;
- the experiments that bear on the claim;
- the edges to other claims.

The claim column gives the current scope in short; the node's final wording governs. The status is the node's own
Check line.

| Node | Task | Claim (current scope, short) | Status |
|---|---|---|---|
| C01 | RP-118 | A validated plan realised deterministically should meet explicit constraints better than direct note writing, mainly on validity and bar bookkeeping (the lengths and number of bars). The compiler's advantage is untested; two preprints | checked: review-round8-C01 (pass; adversarial-review.md Round 2) |
| C02 | RP-119 | In trained generators, explicit structure is associated with better measured structure. This rests on few studies, and they are unreplicated | red team answered; lead check completed (review rounds 3-5, latest review-round5-C02) |
| C03 | RP-120 | Procedural generators that need no training can realise an LLM's plan. How well the two complement each other is unmeasured | see node |
| C04 | RP-121 | Roles, plans, checks and scopes structure a task in one agent or several. Separate agents gained only under some conditions. Our own rule-based critic names planted places more often than a random pick, but it named most of them without the fault too, so this does not show that it finds faults (E47) | checked: review-round6-C04 (pass; adversarial-review.md Round 2) |
| C05 | RP-122 | In text and code agents, fact-returning tools and validators are associated with fewer hallucinated (invented) facts. Musical diagnoses are untested | round-5 review applied |
| C06 | RP-123 | With a sound check that the reviser cannot edit, bounded revision can raise how well the checked constraints are met. Musical quality is untested | see node |
| C07 | RP-124 | Edit contracts (fixed rules for edits) can keep accepted state unchanged when a proposal is stale (made from an older version) or touches something locked. This holds at the checked granularity | see node |
| C08 | RP-125 | MIDI and MusicXML outputs are readable by named tools. After normalisation, the differences of a roundtrip can be listed one by one; the roundtrip is not lossless | see node |
| C09 | RP-126 | Versioned persistence (saving the work in versions) is designed (not measured) to recover and restore stored states. The history records changes, not causes | round-5 re-review applied; checked: review-round5-C09 (revise, applied; adversarial-review.md Round 2) |
| C10 | RP-127 | Design rationale: explicit boundaries between offline and remote work can reduce unnecessary disclosure. There is no privacy guarantee | checked: review-round5-C10 (revise, applied; adversarial-review.md Round 2) |
| C11 | RP-128 | Design rationale: a common contract, capability checks, per-call cost records (latency is not recorded) and failure categories can make comparisons of stated configurations more interpretable. This is untested | checked: review-round7-C11 (revise, applied; adversarial-review.md Round 2) |
| C12 | RP-129 | The layer can reserve budget before a call and bound the calls (at the pin the studio saves no reservation and sets no money cap). Where a limit is set, this limits by construction the requests and, with max_tokens set, the output tokens (money is only estimated). It also exposes incompleteness. No net gain in predictability is claimed | round-6 re-review applied |
| C13 | RP-130 | Symbolic metrics are diagnostics, not universal quality measures. After RC1 this holds only for metrics whose declared relations hold (E41, E64), and the composite score is not used in quality wording (E59) | review-round5 fixes applied; checked: review-round5-C13 (revise); RP-130 open until the RP-150 OpenAlex rerun |
| C14 | RP-131 | Nondominated selection with diversity can retain trade-offs that a fixed weighted sum discards, under conditions that X7 did not meet | see node |
| C15 | RP-132 | Harmony and motif plans make measures of melody structure settable and checkable. These measures are guards, not quality scores. At its shipped threshold, a hit of the motif finder does not tell a planted theme from chance (E04) | see node |
| C16 | RP-133 | Explicit timing, density and velocity parameters make these attributes settable and measurable. RC1 E03 (later build) set velocity through MGL on drum tracks only; its registered outcome is null, because some swing settings had no effect | checked: review-round8-C16 (revise, applied; adversarial-review.md Round 2) |
| C17 | RP-134 | Section plans state full-song targets that can be checked outside the generator | review rounds 3-6 applied; red team answered |
| C18 | RP-135 | A shared album plan could state and check album-level constraints. The album layer is merged but not evaluated. Coherence and diversity are not claimed | checked: review-round6-C18 (revise, applied; adversarial-review.md Round 2) |
| C19 | RP-136 | Provenance (the record of where material comes from) makes the deterministic part auditable. A library screen flags near-literal overlap at an unmeasured error rate. It is not an assessment of overlap risk | checked: review-round5-C19 (pass; adversarial-review.md Round 2) |
| C20 | RP-137 | Pinned artifacts, stable interfaces and recorded trails can make the deterministic offline path (seeded generation, MGL compilation, export, metrics) re-executable and inspectable (X1: one machine, one build; X8: 183 recorded LLM plans identical across two builds). LLM results are recorded, not reproducible. Repetition is not replication, robustness or correctness | RP-157 answered; round-5 review confirmed |

## Known weak points the evidence work must address
- **C04-R4:** three counted studies, none about music.
- **Thin reasons:** C14-R1 has only 2 verified links, and 13 reasons have 3 (matrix, read 2026-12-23).
- **No direct evidence:** 8 reasons have no direct link (C03-R4, C07-R3, C09-R1, C09-R4, C12-R2, C12-R3, C18-R3, C19-R1). Their support is by analogy from databases, code agents,
  reproducibility and privacy research.
- **Counterevidence:**
  - C04: single strong agents match role ensembles at equal budget.
  - C06: intrinsic self-critique is unreliable.
  - C14: in X7 the composite score was no better than a random ranking.
- **Experiments against the thesis:** the fallback to the default genre in X2, the overlapping notes dropped in X5 and the parameter mapping in X3. In RC1, E41, E49, E59 and E64 did not meet their criterion, and E02 and E47 met theirs but narrow C02-R1 and C04-R3. These are
  limits of the current system, not of the design argument, and must be stated as such.

## Short forms and terms

This list was added on 2026-12-22 and extended on 2026-12-23. It explains words only. The thesis is unchanged. The claim table was put into shorter sentences on 2026-12-23. The final wording stays in each claim's node. One cell was brought in line with its node: C11 said that configurations are made comparable; the node says only that comparisons can become more interpretable, and that this is untested.

| Term | Meaning |
|---|---|
| C and two digits; -R and a digit | a claim of the paper; one of its reasons |
| X and one digit | one of the numbered experiments in [experiments.md](experiments.md) |
| RP and a number; T and a number | a research work item; a task inside it |
| P1 to P5 | the five pillars in the table above |
| LLM | large language model, such as Claude or Qwen |
| MGL | the program's text language for song plans |
| substrate | the parts of the program that give the same output for the same input |
| pinned | fixed to one named version |
| byte-identical | the two files are equal in every byte |
| cell | one planned run of a study |
| replication | an independent repeat of a study, with new data or by other people |
| red team | reviewers whose task is to find the strongest objections |
| direct link, indirect link | the source studied the same thing as the reason; the source fits only by analogy or gives background |
| deterministic | the same input gives the same output |
| realise | turn a plan into notes |
| procedural generator, engine | a part of the program that makes notes by written rules, without training |
| validated, validator | checked against the rules of the plan language; the program part that checks |
| design rationale | the reason given for a design choice |
| bounded | held within set limits |
| stale | made from an older version than the current one |
| granularity | how fine the parts are that a check looks at |
| roundtrip | write to another format and read back |
| lossless | nothing is lost |
| normalisation | bringing two versions into the same form before they are compared |
| by construction | it follows from how the program is built |
| nondominated | no other candidate is at least as good on every objective and better on one |
| guard | a measure that warns of a problem; it does not rate quality |
| preprint | a paper made public before peer review |
| max_tokens | the setting that limits the length of a model's answer |
