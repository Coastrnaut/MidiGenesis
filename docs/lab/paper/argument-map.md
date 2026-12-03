# Argument map: how the 20 claims combine (RP-118..RP-137)

Status: skeleton, 2026-12-03. Each claim node is filled by its argument task once its four reason-evidence tasks
(RP-038..RP-117) are done. Evidence counts come only from `claim-evidence-matrix.csv` (counted links) and the paper's
own experiments (X1-X7). Nothing here is a quality or listening claim.

## Combined thesis
An LLM-assisted symbolic composition system is more **controllable, checkable, re-executable (on its deterministic path) and safe to edit** when
the LLM plans and a typed, deterministic, transactional substrate realises, verifies and records the music. The
substrate makes the following measurable:
- plan adherence;
- structure;
- edit safety;
- provenance;
- cost and privacy boundaries.

The thesis does **not** claim better music. Musical quality stays outside what the substrate's metrics can establish.

The thesis is the conjunction of five pillars. Each pillar rests on its claims, and the pillars depend on each other
as shown.

| Pillar | Claims | Role in the thesis |
|---|---|---|
| P1 Plan, then realise | C01, C02, C03, C17 | A typed plan with procedural engines gives checkable targets and long-form structure without training a model |
| P2 Musical control surfaces | C15, C16, C18 | Harmony, motifs, rhythm, expression and album constraints are explicit, so they are controllable and measurable |
| P3 Grounded collaboration | C04, C05, C06 | Roles, executable tools and bounded revision act on observable facts, not unsupported judgements |
| P4 Safe, recorded state | C07, C08, C09, C20 | Transactions, open formats, versioning and pinned artifacts keep accepted work intact; the deterministic offline path is re-executable (one machine, one build), LLM results are recorded, not reproducible |
| P5 Bounded operation and honest evaluation | C10, C11, C12, C13, C14, C19 | Privacy, provider, budget and rights boundaries, and metrics treated as diagnostics with trade-offs kept |

## Dependency structure (to be confirmed per node)
- **P1 → P2:** the plan is where the control surfaces live (C01 enables C15, C16, C17, C18).
- **P1 + P4 → re-execution:** the deterministic offline path (seeded generation, MGL compilation, export; X1)
  plus pinned artifacts (C20) gave byte-identical output for a fixed plan and seed on one machine and one build;
  LLM-dependent results are recorded but not reproducible, and no cross-machine test exists.
- **P3 needs P4:** tool proposals are safe only because edits are transactional (C05 → C07). Revision is bounded
  because state is versioned (C06 → C09).
- **P3 needs P5:** diagnoses rest on metrics that are diagnostics, not quality (C05, C06 → C13). Selection keeps trade-offs (C14).
- **P5 qualifies everything:** C13 and C19 set what may not be concluded. C10-C12 bound the cost of P3.

## Claim nodes
Each node, filled by its argument task, records:
- the final wording;
- the warrant (why the reasons jointly entail the claim);
- qualifiers;
- the strongest counterargument, with its rebuttal or concession;
- the experiments that bear on the claim;
- the edges to other claims.

| Node | Task | Claim (current wording base) | Status |
|---|---|---|---|
| C01 | RP-118 | Structured planning and deterministic compilation can improve constraint adherence | pending |
| C02 | RP-119 | Hierarchical plans can improve explicit long-form structural control | pending |
| C03 | RP-120 | Procedural generators complement general-purpose LLMs without model training | pending |
| C04 | RP-121 | Specialized agents may improve multitrack coordination under matched budgets | pending |
| C05 | RP-122 | Executable musical tools can reduce unsupported revision diagnoses | pending |
| C06 | RP-123 | Bounded critique and revision can improve specified constraints, not necessarily aesthetics | pending |
| C07 | RP-124 | Revision-aware edit contracts can preserve accepted state under conflicting proposals | pending |
| C08 | RP-125 | Editable symbolic outputs support roundtrip and cross-tool inspection | pending |
| C09 | RP-126 | Versioned persistence can improve recoverability and provenance | pending |
| C10 | RP-127 | Explicit offline/remote boundaries can reduce unnecessary disclosure | pending |
| C11 | RP-128 | A provider-neutral layer enables scoped local-vs-remote comparison | pending |
| C12 | RP-129 | Budget reservation and bounded calls improve operational predictability | pending |
| C13 | RP-130 | Symbolic metrics are diagnostics, not universal quality measures | pending |
| C14 | RP-131 | Pareto search retains distinct trade-offs better than an unqualified single score | pending |
| C15 | RP-132 | Explicit harmonic context and motifs can improve defined melody-structure measures | pending |
| C16 | RP-133 | Explicit rhythmic and expressive parameters improve control of measurable attributes | pending |
| C17 | RP-134 | Section-level plans can improve measurable full-song brief adherence | pending |
| C18 | RP-135 | A shared album plan can coordinate cross-track constraints while retaining diversity | pending |
| C19 | RP-136 | Provenance and similarity screening support auditable overlap-risk assessment | pending |
| C20 | RP-137 | An openly documented platform can make its deterministic offline path re-executable (one machine, one build); LLM results recorded, not reproducible | narrowed; under re-review |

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
