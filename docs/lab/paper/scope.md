# RP-003 Scope: a computational-only systems paper

Date: 2026-12-03. Source pin: f30c9b8d (see [baseline.md](technical-report.md#merged-from-docslabpaperbaselinemd-rp-223-wave-2-2026-12-10)).

## Contribution (falsifiable and bounded)
1. **System description.** A hybrid architecture in which general-purpose LLMs (Claude via API, local Qwen) write a
   typed plan (MGL), deterministic seeded C++ engines compile it to multitrack MIDI, and a registry of symbolic metrics
   and lint checks measures the result. It runs behind a transactional song workspace and a provider-neutral,
   budget-governed call layer.
   - Each component is labelled implemented, tested, observed, planned or blocked, as in baseline.md.
2. **Computational evaluation of objective, predeclared properties only:**
   - validity and exportability;
   - adherence to explicit brief constraints (tempo, metre, key, length, sections, requested chords);
   - reproducibility;
   - resource use;
   - edit and transaction safety;
   - structural measures with stated construct limits.
3. **A literature-grounded argument** for 20 claims, each with explicit reasons and verified evidence links, a
   counterargument register and a closest-work comparison.
   - Update 2026-12-03: each claim is stated no more strongly than its argument node's Claim (final) and Qualifiers
     ([argument-nodes/](argument-nodes/)); most are design rationale or literature by analogy, not results about
     MidiGenesis. C13 is open, so the combined thesis in [argument-map.md](argument-map.md) is a scoped draft.
4. **Reported negative and null results:**
   - MG-287 metric-validity failures;
   - the offline benchmark result contradicting its H2;
   - Qwen tool-loop failures in MG-286 and MG-375;
   - P1a plan refusals and the defect where the brief's tempo was overridden.

## Explicit exclusions
- No human participants, listening tests, surveys, preference ratings (including the owner's informal ratings),
  usability studies or interviews.
- No claims of musical quality, creativity, perceived coherence, aesthetic superiority or legal originality. Automated
  metrics and LLM judgements are diagnostics only.
- No new product implementation, and no provider spend without a separate owner-approved cap. Arms that need it are
  reported as blocked.
- No efficacy claim for MidiGenesis is inferred from other systems' papers. Literature supports reasons, not our
  results.

## Research questions
RQ01-RQ20 in [candidate-studies.md](candidate-studies.md#merged-from-docslabpaperresearchquestionsmd-rp-223-wave-1-2026-12-10). Each test is classified in
[experiments.md](experiments.md) as one of:
- feasible offline;
- partial (offline arms only);
- needs provider (blocked without a cap);
- blocked.

## Venue shortlist (author policies to be checked before submission; not decided)
- **ISMIR** conference (systems, symbolic music, evaluation). It has an LLM-use policy that must be checked.
- **TISMIR** (Transactions of ISMIR), journal-length systems and evaluation.
- **AIMC** (AI Music Creativity) conference.
- **ICCC** (International Conference on Computational Creativity), for the architecture and evaluation framing.
- **Journal of New Music Research.**

The choice depends on whether the confirmatory experiments run (journal) or the paper stays an architecture and
methods contribution (conference or workshop).
