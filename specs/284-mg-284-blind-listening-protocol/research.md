# Research: MG-284 Blind listening protocol

## Existing scope

- MG-145 protocol: frozen preregistration v1 (arms A0..A4, human scales R1/R2 with 7 levels, blinding rules: random codes from a seeded shuffle with a separate key opened after ratings are locked; order randomized per rater, no two consecutive stimuli share a prompt; same renderer, trimmed, loudness-matched), sealed holdout prompts, human evidence pending.
- MG-093 A/B sessions (anonymized tokens) and the MG-097/MG-100 offline renderer with `kInstrumentSetId`.

## Decisions

- **Follow the preregistration literally**: independent per-rater randomization is the default; the reverse-pairs option exists for exact position balance but would need a new preregistration version before use in the study. Position diagnostics are always reported.
- **No-neighbour rule**: shuffle, then rebuild greedily with a feasibility test (a prompt may fill at most ceil(m/2) of m remaining slots, the previous prompt at most floor(m/2)); infeasible designs are refused rather than silently relaxed.
- **Loudness**: RMS matching with a peak ceiling. Rationale: deterministic, simple, renderer-independent; stated as RMS, not BS.1770 (no registered source for a perceptual loudness model in this run). Alternative: K-weighted loudness — deferred.
- **Codes**: 6 characters from `CDFGHJKLMNPQRTVWXY3479`, so a code can never spell an arm id such as A0..A4.
- **Data flow**: blank forms, owner fills, import validates, export only when every slot is complete. Provenance is explicit; synthetic test data are labelled and never eligible as human evidence.

## Sources (register)

- S037 ITU-R BS.1534-3 and S038 ITU-R BS.1116-3: blind presentation, randomization and level alignment practice in listening tests (both already inform MG-284).
- S034 (the interrogator as critic): cautions about listening-based evaluation of generative music (informs MG-284).
- S040 (standard reliability measure for coding data): later inter-rater analysis (informs MG-284/MG-285).

No new sources.
