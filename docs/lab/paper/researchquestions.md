# Research questions

Primary: Under matched tasks and resource constraints, what measurable controllability, structural adherence, validity and reproducibility advantages or disadvantages arise from combining general-purpose LLM agents, MGL and deterministic symbolic engines? No participant data or listening outcomes.

Update 2026-12-03: the questions are kept as first written. Each now carries a "Node scope" line stating what its
argument node (docs/lab/paper/argument-nodes/C##.md, Claim (final) and Qualifiers) supports; no answer goes further.

## RQ01 / C01 — Plan-and-compile architecture
Question: Under what conditions, if any, does the following hold? A structured planning and deterministic compilation pipeline can improve constraint adherence over direct note generation.

Test: Direct notation vs MGL+engines vs engines only; compare feasibility and brief adherence. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Two preprints with unisolated mechanisms suggest an advantage mainly where direct writing fails structurally (validity, bar bookkeeping); a plan-free LLM reads explicit key and time signature as well; the compiler's advantage is untested here (LLM arm blocked). <!-- node: C01 -->

## RQ02 / C02 — Hierarchical representation
Question: Under what conditions, if any, does the following hold? Hierarchical musical plans can improve explicit long-form structural control.

Test: Flat vs hierarchical plan with matched brief and resources. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Evidence is from trained symbolic generators (association, few unreplicated studies); no study tests LLM-written form plans. <!-- node: C02 -->

## RQ03 / C03 — Procedural engines
Question: Under what conditions, if any, does the following hold? Procedural generators complement general-purpose LLMs without requiring specialized model training.

Test: Compare representative engine families and direct LLM under matched tasks. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Engines can serve as realisers (constraints by construction, reproducible from plan and seed); complementarity with an LLM is unmeasured. <!-- node: C03 -->

## RQ04 / C04 — Role specialization
Question: Under what conditions, if any, does the following hold? Specialized agents may improve multitrack coordination under matched inference budgets.

Test: Single generalist vs role agents vs uncoordinated roles; match resources. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Separate specialized agents gained only conditionally in the literature (parity or loss at matched budgets in most comparisons); the matched arm is blocked. <!-- node: C04 -->

## RQ05 / C05 — Tool grounding
Question: Under what conditions, if any, does the following hold? Executable musical tools can reduce unsupported revision diagnoses.

Test: No tools vs precomputed facts vs tool calls; diagnose seeded faults. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Text and code evidence only; musical diagnoses are untested, validators err both ways. <!-- node: C05 -->

## RQ06 / C06 — Bounded revision
Question: Under what conditions, if any, does the following hold? Bounded critique and revision can improve specified constraints without necessarily improving aesthetics.

Test: No revision vs random matched proposals vs critique; report failures. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Only with a sound deterministic check the reviser cannot edit, for the checked constraints; resampling is a competitive baseline; musical quality untested. <!-- node: C06 -->

## RQ07 / C07 — Transactional edits
Question: Under what conditions, if any, does the following hold? Revision-aware edit contracts can preserve accepted composition state under conflicting proposals.

Test: Inject stale, invalid and locked-track proposals; verify state hashes. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Only at the checked granularity and at the cost of refusing valid proposals (false refusals unmeasured). <!-- node: C07 -->

## RQ08 / C08 — Representation interoperability
Question: Under what conditions, if any, does the following hold? Editable symbolic outputs can support deterministic roundtrip and cross-tool inspection.

Test: Roundtrip representative fixtures; measure event differences and unsupported semantics. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Formats are readable by named tools and roundtrip differences are enumerable; deterministic or lossless roundtrip is not claimed. <!-- node: C08 -->

## RQ09 / C09 — Persistence
Question: Under what conditions, if any, does the following hold? Versioned workspace persistence can improve computational recoverability and provenance.

Test: Crash injection, archive roundtrip and deterministic replay. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Designed, not measured: recovery, exact restore of stored states, draft isolation; history records changes, not causes. <!-- node: C09 -->

## RQ10 / C10 — Local-first architecture
Question: Under what conditions, if any, does the following hold? Explicit offline and remote execution boundaries can reduce unnecessary network disclosure.

Test: Synthetic canary tests, traffic inspection, threat model; no privacy guarantee. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Design rationale only; no privacy guarantee; minimization does not bound inference. <!-- node: C10 -->

## RQ11 / C11 — Provider comparison
Question: Under what conditions, if any, does the following hold? A provider-neutral layer enables scoped local-versus-remote comparison.

Test: Compare pinned Claude and Qwen versions only with authorization; otherwise existing logs and mocks. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Can make comparisons of stated configurations more interpretable, not comparisons of locality (local versus remote); untested. <!-- node: C11 -->

## RQ12 / C12 — Resource governance
Question: Under what conditions, if any, does the following hold? Budget reservation and bounded calls can improve operational predictability.

Test: Offline mocked failures, resource ceilings and existing approved logs. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Bounds spend by construction and exposes detectable incompleteness; no net predictability gain measured. <!-- node: C12 -->

## RQ13 / C13 — Metric validity
Question: Under what conditions, if any, does the following hold? Symbolic metrics are diagnostics rather than universal musical-quality measures.

Test: Reuse MG-287; invariance, known groups, adversarial optimization and missingness. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Open (RP-130, RP-150): diagnostics of selected constructs, each needing a matched reference; exploitable under strong optimisation. <!-- node: C13 (open) -->

## RQ14 / C14 — Multiobjective optimization
Question: Under what conditions, if any, does the following hold? Pareto search can retain distinct tradeoffs better than an unqualified single score.

Test: Same candidate pool; Pareto vs scalar ranking and sensitivity analysis. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Only when few objectives genuinely conflict and the pool populates the front; better music not shown; X7 missed the condition. <!-- node: C14 -->

## RQ15 / C15 — Harmony and motif
Question: Under what conditions, if any, does the following hold? Explicit harmonic context and motifs can improve defined melody-structure measures.

Test: AI hooks vs engine leads vs hybrid; all lead tracks and held-out briefs. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Plans make melody-structure measures controllable and checkable against reference bands (guards, not quality); ranges make crossing checkable, no evidence they reduce collisions. <!-- node: C15 -->

## RQ16 / C16 — Rhythm and expression
Question: Under what conditions, if any, does the following hold? Explicit rhythmic and expressive parameters can improve control of measurable performance attributes.

Test: Measure requested timing, density and velocity; no perceptual claims. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Attributes become settable and measurable by construction; reported as fidelity to style-relative ranges; no quality claim. <!-- node: C16 -->

## RQ17 / C17 — Full-song structure
Question: Under what conditions, if any, does the following hold? Section-level plans can improve measurable full-song brief adherence.

Test: Use P0/P1 as exploratory; sealed holdout for length, sections, recurrence, transitions. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): Section plans make full-song targets checkable outside the generator; whether LLM-authored plans improve adherence or the music is untested. <!-- node: C17 -->

## RQ18 / C18 — Album structure
Question: Under what conditions, if any, does the following hold? A shared album plan can coordinate measurable cross-track constraints while retaining diversity.

Test: Shared bible vs independent songs vs shuffled order; no perceived coherence claims. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): An album plan could state and check album-level constraints with reported error; perceived coherence, heard links and diversity are not claimed. <!-- node: C18 -->

## RQ19 / C19 — Originality risk
Question: Under what conditions, if any, does the following hold? Provenance and similarity screening support auditable overlap-risk assessment, not proof of originality.

Test: Synthetic positive/negative controls; lawful reference material; error rates. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): An auditable record of the deterministic part and a near-literal top-line screen at an unmeasured error rate; not overlap-risk assessment, originality, lawful use or quality. <!-- node: C19 -->

## RQ20 / C20 — Reproducibility
Question: Under what conditions, if any, does the following hold? An openly documented hybrid platform can serve as a reproducible computational research instrument.

Test: Independent replay, artifacts, build environment and novelty matrix; report limitations. Define null, alternative, unit, primary endpoint, comparator, expected confounds, effect size and stopping rule before running.

Node scope (2026-12-03; the question above is unchanged): The deterministic offline path can be re-executable and inspectable; LLM results are recorded, not reproducible; repetition is not replication. <!-- node: C20 -->
