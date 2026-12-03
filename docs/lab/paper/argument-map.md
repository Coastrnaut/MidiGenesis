# Argument map: how the 20 claims combine (RP-118..RP-137)

Status: skeleton, 2026-12-03. Each claim node is filled by its argument task once its four reason-evidence tasks
(RP-038..RP-117) are done. Evidence counts come only from `claim-evidence-matrix.csv` (counted links) and the paper's
own experiments (X1-X7). Nothing here is a quality or listening claim.

## Combined thesis
**Draft until C13 closes (T029).** Replaced 2026-12-03 (RP-002 T060a) from the draft in
`manuscript-node-audit.md`; the earlier comparative wording ("more controllable ... safe to edit") was stronger than
every node. Checked against the 20 nodes' Claim (final): no comparative claim beyond the nodes, scoped to the
deterministic offline path.

MidiGenesis places a typed, deterministic, transactional substrate between a general-purpose language-model planner
and the notes. On its deterministic offline path this substrate can make explicit musical targets checkable outside
the generator (plan fields; section, motif and harmony targets; timing, density and velocity parameters), can refuse
edits that are stale or touch locked units at the granularity it checks, can re-execute a realisation from a recorded
plan and seed on one machine and build, and can make cost and network boundaries explicit by design. Each property
rests on literature by analogy or on design rationale, plus seven offline tests that include no language model.
Whether LLM-written plans beat direct note writing, whether roles or tools help, and how models compare remain
untested; LLM outputs are recorded, not reproducible. Symbolic metrics serve as diagnostics of selected constructs
(C13, open), so the thesis claims no better music, quality or listening benefit.

The thesis is the conjunction of five pillars. Each pillar rests on its claims, and the pillars depend on each other
as shown.

| Pillar | Claims | Role in the thesis |
|---|---|---|
| P1 Plan, then realise | C01, C02, C03, C17 | A typed plan with procedural engines gives checkable targets and long-form structure without training a model |
| P2 Musical control surfaces | C15, C16, C18 | Harmony, motifs, rhythm and expression are explicit, so they are settable and measurable; the album layer (C18) is merged but not evaluated, so album constraints are stated and checkable only |
| P3 Grounded collaboration | C04, C05, C06 | Roles, executable tools and bounded revision act on observable facts, not unsupported judgements |
| P4 Safe, recorded state | C07, C08, C09, C20 | Transactions, open formats and versioning keep accepted work intact at the checked granularity; pinned artifacts make the deterministic offline path (seeded generation, MGL compilation, export, metrics) re-executable on one machine and one build; LLM results are recorded, not reproducible; repetition is not replication, robustness or correctness |
| P5 Bounded operation and honest evaluation | C10, C11, C12, C13, C14, C19 | Privacy, provider, budget and rights boundaries, and metrics treated as diagnostics with trade-offs kept |

## Dependency structure (from the node Edges lines)
Each node's Edges line is the source of truth. An inferential edge holds in this map only when both nodes state it;
the others are listed under "Not reciprocated" below and do not carry the argument. Reconciled 2026-12-03 (RP-002
phase 9; last two closed in phase 10): every one-sided inferential edge is reciprocated or dropped.
- **P1 → P2:** the plan is where the control surfaces live (C01 supports C15, C16, C17, C18, one entry each; each
  states "depends on C01", C18 as proposed). C01's old link to C06 (one source of targets) was non-inferential and is
  dropped; C06 never stated it.
- **P1 + P4 → re-execution:** the deterministic offline path (seeded generation, MGL compilation, export, metrics; X1)
  plus pinned artifacts (C20, which supports C03) gave byte-identical output for a fixed plan and seed on one machine
  and one build. LLM-dependent results are recorded, not reproducible; no cross-machine test exists; repetition is not
  replication, robustness or correctness.
- **P3 needs P4:** revision is bounded because state is versioned and edits are contracted (C06 depends on C09; C09
  supports C06; C07 supports C04, C05 and C06, each of which states it).
- **P3 needs P5:** diagnoses rest on metrics that are diagnostics, not quality (C13 qualifies C05 and C06; reciprocated). C14
  qualifies C06's candidate selection (reciprocated).
- **P5 qualifies everything:** C13 and C19 set what may not be concluded; C13 now states its qualification of C02-C06,
  C08 and C15-C17. C10-C12 bound the cost and disclosure of P3 (C10 → C04, C05, C06 and C12 → C04, C05, C06, all
  reciprocated).

## Edges
Allowed relation labels are supports, depends on and qualifies (with "supported by" and "qualified by" as inverses).
"Relates to", "sibling", "P# with" and "shares premises" are kept only as non-inferential links and carry no argument.

Reciprocated edges (both nodes state them):

| Edge | Relation |
|---|---|
| C03 → C01 | C03 supports C01; C01 depends on C03 (realisers) |
| C01 → C08 | C01 supports C08 (compiled output); C08 depends on C01 |
| C01 → C15 | C01 supports C15 (motif plans); C15 depends on C01 |
| C01 → C16 | C01 supports C16 (timing parameters); C16 depends on C01 |
| C01 → C17 | C01 supports C17 (section plans); C17 depends on C01 |
| C01 → C18 | C01 supports C18 (album plan); C18 depends on C01 |
| C01 → C20 | C01 supports C20 (repeatability, X1: its deterministic realisation is part of the re-executable offline path); C20 depends on C01 |
| C02 → C15 | C02 supports C15 (R2, motif recurrence); C15 supported by C02 |
| C02 → C17 | C02 supports C17 (R1, R3); C17 supported by C02 |
| C03 → C15, C16, C17, C18 | C03 supports; each depends on or is supported by C03 |
| C20 → C03 | C20 supports C03; C03 depends on C20 |
| C05 → C04 | C05 supports C04 (tool-grounded critics); C04 depends on C05 |
| C05 → C06 | C05 supports C06 (checks); C06 depends on C05 |
| C07 → C04 | C07 supports C04 (parallel edits); C04 depends on C07 (spatial conflicts only) |
| C07 → C05 | C07 supports C05 (transactional proposals); C05 depends on C07 |
| C07 → C06 | C07 supports C06 (locks, scoped edits); C06 supported by C07 |
| C09 → C06 | C09 supports C06 (rollback); C06 depends on C09 |
| C09 → C12 | C09 supports C12 (spend records); C12 depends on C09 |
| C09 → C19 | C09 supports C19 (in-workspace audit trail only); C19 depends on C09 |
| C09 → C20 | C09 supports C20 for auditability only; C20 supported by C09 for auditability only |
| C10 → C04, C05, C06 | C10 qualifies (consent); each qualified by C10 |
| C10 → C09 | C10 qualifies C09 (opt-in transcripts limit what versioned storage keeps); C09 qualified by C10 (opt-in transcripts) |
| C10 → C11 | C10 qualifies C11 (consent, same payload) |
| C10 → C12 | C10 qualifies C12 (consent) |
| C11 → C12 | C11 supports C12 (shared caps); C12 depends on C11 |
| C20 → C11 | C20 supports C11-R1 (fixed interface) and qualifies C11 |
| C12 → C04 | C12 qualifies C04 (roles spend) |
| C12 → C05, C06 | C12 qualifies (bounded calls); C05, C06 qualified by C12 |
| C13 → C02, C03, C04, C08, C15, C16, C17 | C13 qualifies (metrics are diagnostics); each qualified by C13 |
| C13 → C05, C06 | C13 qualifies; C05 and C06 qualified by C13 |
| C13 → C14 | C13 supports C14 (its objectives are diagnostics); C14 depends on C13 |
| C14 → C06 | C14 qualifies C06's candidate selection; C06 qualified by C14 |
| C15 → C17 | C15 supports C17; C17 supported by C15 |
| C17 → C18 | C17 supports C18; C18 supported by C17 |

Non-inferential links (stated by both nodes; carry no argument):

| Link | Relation |
|---|---|
| C02 - C03 | relate |
| C07 - C09 | shared premises (Gray, Haerder-Reuter, Pillai; counted once) |
| C07, C08, C09, C20 | P4 siblings (C07, C08, C20 list all three others; C09 states C07 and C20) |
| C13 - C19 | P5 siblings; C19 relates to C13 |
| C14 - C20 | relate (C20: X7 negative delimits only what it could detect) |
| C16 - C17 | relate (C17 states it; C16 reciprocates) |
| C16 - C18 | relate (tempo; C16 states "relates to C18 (tempo)", C18 states "relates to ... C16 (tempo)") |
| C18 - C19 | relate (proposed in both) |
| C19 - C20 | relate (provenance) |

Not reciprocated (stated by one node only; not used in the argument until the other node states it or drops it):

None (2026-12-03, RP-002 phase 10). C09 already stated "qualified by C10", so only C10's "flagged" note was stale;
C01 now states "supports C20 (repeatability, X1)". C17's edges to C13 (C13 "qualifies C02-C06, C08, C15-C17") and
C16 (C16 "relates to C17") were already stated on both sides.

C02's "relates to C01" was dropped from C02 (2026-12-03), matching C01.

Dropped in the reconciliation: C01 → C06 (non-inferential; C06 never stated it), C01 - C02 (non-inferential, see
above), C16's "C15 sibling" (pillar co-membership, held in the pillar table). Label repairs (RP-002 T043): C05 now reads
"qualified by C13" and C13 "supports C14", matching the other side. The "relates to", "sibling" and "P# with" links stay
in the non-inferential table and carry no argument. Node label fixes applied 2026-12-03: C10 labels its C09 edge "qualifies C09" and
marks C04-C06 reciprocated; C18 drops "proposed" on C01; C20 marks C14 reciprocated and reads "depends on C01" instead
of "takes over". No label fixes are left.

Displaced reasons and negatives are not edges: C01's old R3 and X1 moved to C20 and its old R4 to C07 (C20 "depends on
C01", C07's old "R4 from C01" removed from its Edges); C08 "no C05 edge"; C11 "C04, C13 edges dropped"; C15 "no C14
edge" removed (X7 is named in its Experiments).

## Claim nodes
Each node, filled by its argument task, records:
- the final wording;
- the warrant (why the reasons jointly entail the claim);
- qualifiers;
- the strongest counterargument, with its rebuttal or concession;
- the experiments that bear on the claim;
- the edges to other claims.

The claim column gives the current scope in short; the node's final wording governs. The status is the node's own
Check line.

| Node | Task | Claim (current scope, short) | Status |
|---|---|---|---|
| C01 | RP-118 | A typed plan realised deterministically should meet explicit constraints better than direct note writing, mainly on validity and bar bookkeeping; untested compiler, two preprints | checked: review-round8-C01 (pass; adversarial-review.md Round 2) |
| C02 | RP-119 | Explicit structure in trained generators is associated with better measured structure, in few unreplicated studies | red team answered; lead check completed (review rounds 3-5, latest review-round5-C02) |
| C03 | RP-120 | Training-free procedural generators can realise an LLM's plan; complementarity unmeasured | see node |
| C04 | RP-121 | Roles, plans, checks and scopes structure a task in one agent or several; separate agents gained only conditionally | checked: review-round6-C04 (pass; adversarial-review.md Round 2) |
| C05 | RP-122 | Fact-returning tools and validators are associated with fewer hallucinated facts in text and code agents; musical diagnoses untested | round-5 review applied |
| C06 | RP-123 | With a sound check the reviser cannot edit, bounded revision can raise checked-constraint satisfaction; musical quality untested | see node |
| C07 | RP-124 | Edit contracts keep accepted state unchanged under stale or locked proposals, at the checked granularity | see node |
| C08 | RP-125 | MIDI and MusicXML outputs are readable by named tools; roundtrip differences enumerable after normalisation, not lossless | see node |
| C09 | RP-126 | Versioned persistence is designed (not measured) to recover and restore stored states; history records changes, not causes | round-5 re-review applied; checked: review-round5-C09 (revise, applied; adversarial-review.md Round 2) |
| C10 | RP-127 | Design rationale: explicit offline and remote boundaries can reduce unnecessary disclosure; no privacy guarantee | checked: review-round5-C10 (revise, applied; adversarial-review.md Round 2) |
| C11 | RP-128 | Design rationale: a common contract, capability checks, per-call cost records (latency unrecorded) and failure categories make stated configurations comparable | checked: review-round7-C11 (revise, applied; adversarial-review.md Round 2) |
| C12 | RP-129 | Caller-side reservation and bounded calls bound spend by construction and expose incompleteness; no net predictability claim | round-6 re-review applied |
| C13 | RP-130 | Symbolic metrics are diagnostics, not universal quality measures | review-round5 fixes applied; checked: review-round5-C13 (revise); RP-130 open until the RP-150 OpenAlex rerun |
| C14 | RP-131 | Nondominated selection with diversity can retain trade-offs a fixed weighted sum discards, under conditions X7 missed | see node |
| C15 | RP-132 | Harmony and motif plans make melody-structure measures controllable and checkable as guards, not quality scores | see node |
| C16 | RP-133 | Explicit timing, density and velocity parameters make these attributes settable and measurable | checked: review-round8-C16 (revise, applied; adversarial-review.md Round 2) |
| C17 | RP-134 | Section plans state full-song targets checkable outside the generator | review rounds 3-6 applied; red team answered |
| C18 | RP-135 | A shared album plan could state and check album-level constraints; the album layer is merged but not evaluated; coherence and diversity not claimed | checked: review-round6-C18 (revise, applied; adversarial-review.md Round 2) |
| C19 | RP-136 | Provenance makes the deterministic part auditable; a library screen flags near-literal overlap at an unmeasured error rate; not overlap-risk assessment | checked: review-round5-C19 (pass; adversarial-review.md Round 2) |
| C20 | RP-137 | Pinned artifacts and recorded trails can make the deterministic offline path re-executable (one machine, one build); LLM results recorded, not reproducible; repetition is not replication | RP-157 answered; round-5 review confirmed |

## Known weak points the evidence round must address
- **C04-R4:** blocked, with no study.
- **Thin reasons:** 36 reasons have only 2 verified links, and C04-R4 has none.
- **No direct evidence:** 35 reasons have no direct link. Their support is by analogy from databases, code agents,
  reproducibility and privacy research.
- **Counterevidence:**
  - C04: single strong agents match role ensembles at equal budget.
  - C06: intrinsic self-critique is unreliable.
  - C14: in X7 the composite score was no better than a random ranking.
- **Experiments against the thesis:** X2 genre fallback, X5 overlap drops and the X3 parameter mapping. These are
  limits of the current system, not of the design argument, and must be stated as such.
