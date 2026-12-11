# Directness of uncounted links: REV-02-style ratings

Research audit, 2026-12-09. Follow-up to [directness-disagreements.md](directness-disagreements.md). That audit found that the 43 uncounted links of C01-C19 marked `direct` were never rated by REV-02. It judged three of them (RetryBench, MOODS, SeraEdit). This pass rates the other 40, and the three side-note links, and applies the results to the claim JSONs.

## Method

- Rule: REV-02's rule, from the round 2 addendum of `docs/lab/paper/evidence/literature/WORKER-BRIEF.md` as REV-02 applied it ([rev02-source-audit.md](rev02-source-audit.md), [rev02-link-verdicts.csv](rev02-link-verdicts.csv)). A link is direct if the study itself tests the reason's mechanism on symbolic music or LLM-driven music, or on the exact property the reason names. Analogues from other domains are indirect. For the LLM claims (C04-C06, C10-C12), REV-02 rates a study direct when it tests the mechanism in an LLM setting. Surveys and position papers without their own test are indirect. Per-claim rules count where REV-02 kept them (the C14 rule covers learned generative models).
- Each link was rated against the reason's current text (`revised_text`), as REV-02 did. Inputs: the link's finding and entailment, REV-02's ratings of the same or similar works, and the cached text extract in `docs/lab/pdf` where one exists by exact file name. Extracts read: arxiv-2208.14345.txt, arxiv-2611.29225.txt, arxiv-2303.17651.txt, arxiv-2408.03314.txt, arxiv-2310.08118.txt, arxiv-2407.01502.txt, arxiv-2408.02442.txt, 2603.03116.txt. The other links have no extract under an exact name; they were rated from the record.
- Directness is a question of mechanism and domain. A gap in scope or support belongs to the verdict (`partial`), not to directness. This follows the SeraEdit ruling in the earlier audit.
- Changes: `directness` only, with one wording_log entry each. MOODS under C07-R3 also had its `directness_scope` text updated, because it said "direct by the C07 domain rule". No `counted` status, source or claim text was changed.

## Ratings

Rows 1-3 are the three links judged in [directness-disagreements.md](directness-disagreements.md). Rows 4-6 are the side-note links (MeloForm is also one of the 40).

| # | Claim | Reason | Work | JSON before | Rating | Reason for rating |
|---|---|---|---|---|---|---|
| 1 | C12 | C12-R3 | RetryBench (arXiv 2610.15884) | direct | **indirect** (changed) | Scores an agent's choice to retry a tool call, not an application resending an LLM API call; REV-02 rated arXiv 2609.29095 indirect for this gap. |
| 2 | C07 | C07-R3 | MOODS (doi:10.1145/568513.568515) | direct | **indirect** (changed) | Per-role permission profiles set in advance by an archivist, not locks on accepted units. |
| 3 | C07 | C07-R3 | SeraEdit (doi:10.1016/j.softx.2026.103158) | direct | direct | Protected scope with whole-patch rollback on LLM-proposed MusicXML edits; the gap is scope, not mechanism. |
| 4 | C02 | C02-R2 | MeloForm (arXiv 2208.14345) | direct | direct | An expert system develops given motifs to a set form, measured on symbolic melody; REV-02 rates it direct under C15-R2 and C15-R3. The older round-review "indirect" is not followed. |
| 5 | C03 | C03-R2 | Braga et al., IJCAI-25 (doi:10.24963/ijcai.2025/1116) | indirect | **direct** (changed) | A tension-curve input to a training-free symbolic realiser, rated for alignment; REV-02 rates the single-example MorpheuS fit direct here. |
| 6 | C13 | C13-R1 | Aria-Structure (arXiv 2612.00553) | indirect | **direct** (changed) | A theme-return metric tracked raters on its construct but not overall preference, on a symbolic model; this is the reason's own clause, and REV-02 rates SFS direct for the same clause. |
| 7 | C01 | C01-R3 | Verifiable rewards, ABC (doi:10.48550/arxiv.2609.23665) | direct | **indirect** (changed) | Constraints are already explicit in the prompt, so the brief-to-targets translation that R3 now concerns is not tested; checking is C06's mechanism. |
| 8 | C01 | C01-R3 | Twelve-tone harness (doi:10.48550/arxiv.2607.11334) | direct | **indirect** (changed) | Checks notes against fixed serial rules, not a plan translated from a prose brief; REV-02 rated it indirect for C01-R4 on the same kind of mismatch. |
| 9 | C02 | C02-R1 | Skeleton-to-texture cascade (doi:10.1038/s41598-026-46750-0) | direct | direct | Upper harmonic layer against a flat generator, measured on symbolic music; REV-02 rates such cascade studies direct here. |
| 10 | C02 | C02-R2 | Similarity-label game music (arXiv 2611.01047) | direct | direct | Recurrence of an explicitly given theme, measured in a symbolic generator; like Theme Transformer, which REV-02 rates direct. |
| 11 | C02 | C02-R3 | Sears et al. 2017, JNMR (doi:10.1080/09298215.2017.1367010) | direct | **indirect** (changed) | Models expectancy at cadences annotated in advance; it does not measure how often boundaries carry cadences. REV-02 rated the same group's cadence-perception study indirect here. |
| 12 | C02 | C02-R4 | Twelve-tone harness (arXiv 2607.11334) | direct | direct | A sound verifier with repair raised the share of LLM-written music meeting its rules; same mechanism as the direct counted links. |
| 13 | C04 | C04-R4 | Passes Alone, Fails Together (doi:10.1145/3842650.3843171) | direct | direct | Parallel LLM coding agents; semantic conflicts pass textual merge, the contrast clause the reason names (direct for that half only, as the note says). |
| 14 | C05 | C05-R1 | CSyMR (doi:10.1145/3805712.3809923) | direct | direct | LLM agent calling music21 operators on symbolic scores: tool observations in music. |
| 15 | C05 | C05-R2 | IteraSong (arXiv 2611.29225) | direct | direct | Scoped edit primitives in an LLM music editor, wrong targets rejected visibly; the missing rewrite arm is a scope gap. |
| 16 | C06 | C06-R1 | Self-Refine (arXiv 2303.17651) | direct | direct | Feedback-driven revision of LLM output, an LLM setting under the C04-C06 rule; REV-02 rates it direct under C06-R3. |
| 17 | C06 | C06-R2 | MusiChat (arXiv 2607.24873) | direct | direct | Edits to a persistent symbolic song state against regeneration, in an LLM music tool. |
| 18 | C06 | C06-R2 | Snell et al., ICLR 2025 (arXiv 2408.03314) | direct | direct | LLM revision turned about 38% of correct answers wrong (p. 671 of the extract); REV-02 rates the similar Huang et al. link direct here. |
| 19 | C06 | C06-R2 | Executable but Wrong (doi:10.31224/7995) | direct | direct | Localized repair of LLM music programs with a preservation re-check; REV-02 rates this work direct under C06-R1 and C06-R4. |
| 20 | C06 | C06-R3 | ProCo, EMNLP 2024 (doi:10.18653/v1/2024.emnlp-main.714) | direct | direct | Round counts of a verification-guided LLM loop; same kind as CRITIC and Self-Refine, rated direct here. |
| 21 | C06 | C06-R4 | LLM Critics (arXiv 2407.00215) | direct | **indirect** (changed) | An LLM critic against human reviewers on inserted bugs; no sound check and no contrast with self-review. REV-02 rated it indirect under C04-R3. |
| 22 | C06 | C06-R4 | Twelve-tone harness (arXiv 2607.11334) | direct | direct | An independently implemented check disagreed with process acceptance on LLM-written music. |
| 23 | C06 | C06-R4 | Valmeekam et al. 2023 (arXiv 2310.08118) | direct | direct | GPT-4 verifier against the sound VAL verifier on LLM plans; REV-02 rates it direct under C02-R4. |
| 24 | C07 | C07-R1 | MOODS (doi:10.1145/568513.568515) | direct | **indirect** (changed) | Serialises edits through a master copy and drops stale commands silently at derivation; no commit-time refusal of a stale proposal. Same mechanism gap as row 2. |
| 25 | C07 | C07-R2 | IteraSong (arXiv 2611.29225) | direct | direct | Transactional mutations in an LLM music editor; REV-02 rates SeraEdit direct here on the same basis. |
| 26 | C08 | C08-R4 | Format translation case study, MEC 2019 | direct | direct | Counted losses across symbolic format translations; REV-02 rates similar conversion studies direct here. |
| 27 | C10 | C10-R2 | Rescriber, CHI 2025 (doi:10.1145/3706598.3713701) | direct | direct | Minimisation of what users send to LLM chatbots, the reason's mechanism in an LLM setting. |
| 28 | C10 | C10-R4 | Privacy control walkthrough, CHI 2026 (doi:10.1145/3772318.3791054) | direct | direct | Transcript retention controls and defaults on LLM platforms, the exact property named. Borderline: it measures no content. |
| 29 | C11 | C11-R1 | AI Agents That Matter (arXiv 2407.01502) | direct | direct | Re-implemented evaluation scripts make agent results incomparable (extract, item 1, p. 593); exact property for R1. REV-02's indirect ratings are for cost reasons. |
| 30 | C11 | C11-R1 | Agentic benchmark best practices, NeurIPS 2025 (doi:10.52202/085713-5547) | direct | direct | Evaluation-code flaws changed LLM agent scores by up to 100%. |
| 31 | C11 | C11-R3 | Prompt caching audit, ICML 2025 (arXiv 2502.07776) | direct | direct | LLM API latency depends on cache state, the qualifier R3 names; REV-02 rates a similar cache-latency study direct here. |
| 32 | C11 | C11-R4 | Let Me Speak Freely (doi:10.18653/v1/2024.emnlp-industry.91) | direct | direct | Parse errors counted apart from task failures in LLM output (extract, Sec 5.3). |
| 33 | C12 | C12-R1 | Budget-aware tool use (arXiv 2511.17006) | direct | direct | Caller-tracked budget for LLM agents; REV-02 rates comparable LLM spend studies direct here. |
| 34 | C12 | C12-R4 | The Illusion of Success (doi:10.1007/978-3-032-37682-4_29) | direct | direct | LLM agent runs that end normally but are corrupt successes (extract, abstract), the exact property R4 names. |
| 35 | C14 | C14-R1 | Diversity-rewarded CFG distillation (arXiv 2410.06084) | direct | direct | Quality-diversity trade-off in a learned music generator; direct under the C14 rule and its music rule, as C14.json records. |
| 36 | C14 | C14-R1 | MetaCompose (doi:10.1007/s10710-017-9307-y) | direct | direct | Conflicting musical objectives in a symbolic composer, by design; REV-02 rates the by-design Freitas pair direct here. |
| 37 | C14 | C14-R1 | Adversarial post-training, ICLR 2026 (arXiv 2511.17879) | direct | direct | Coherence against diversity in symbolic chord generation; REV-02 rates it direct under C13-R3. |
| 38 | C15 | C15-R3 | Explicit structure encoding, MMRP 2019 (doi:10.1109/mmrp.2019.00022) | direct | direct | Repetition patterns of symbolic generators compared; supports the "some generators fall short" clause. |
| 39 | C15 | C15-R4 | Harmonicity and hearing out voices (doi:10.1038/s41598-025-16404-8) | direct | direct | Perceived part segregation by register position on music stimuli; REV-02 rates Fischer et al. direct here on the same basis. |
| 40 | C17 | C17-R1 | Structural complexity, TASLP 2022 (doi:10.1109/taslp.2022.3178203) | direct | direct | Whole-piece hierarchical structure of note-by-note symbolic generators against human music. |
| 41 | C17 | C17-R1 | M6(GPT)3, ICMEW 2025 (doi:10.1109/icmew68306.2025.11152218) | direct | direct | An LLM-written section plan realised as multi-minute MIDI against an unplanned model. |
| 42 | C17 | C17-R3 | Controllability in infilling, IEEE Access 2025 (doi:10.1109/access.2025.3554648) | direct | direct | Two-sided symbolic infilling checked against set targets; REV-02 rates such infilling studies direct here. |
| 43 | C17 | C17-R4 | MusIAC, EvoMUSART 2022 (doi:10.1007/978-3-031-03789-4_22) | direct | direct | Per-bar tension tokens on a fixed bar grid, separate from density, in a symbolic generator; like MorpheuS, rated direct here. |
| 44 | C19 | C19-R2 | Velardo et al. 2016, CMJ (doi:10.1162/comj_a_00359) | direct | **indirect** (changed) | A survey with no test of its own; REV-02 rates surveys and position papers indirect. |
| 45 | C19 | C19-R2 | Park et al., ISMIR 2024 (doi:10.5281/zenodo.14877451) | direct | direct | Symbolic melody similarity against court outcomes; REV-02 rates a similar court-outcome study direct here. |

## Result

- Links rated: 45 (the 43 uncounted links marked direct, plus 2 side-note links marked indirect).
- Changed: 10. Direct to indirect: 8 (RetryBench C12-R3, MOODS C07-R3, MOODS C07-R1, two C01-R3 links, Sears C02-R3, LLM Critics C06-R4, Velardo C19-R2). Indirect to direct: 2 (Braga et al. C03-R2, Aria-Structure C13-R1).
- Kept: 35. SeraEdit (C07-R3) stays direct.
- Count effect: none. All 45 links are uncounted. After `python -I tools/integrate.py`, the register still has 392 counted links, 317 works and 196 indirect counted links. Only `directness_worker` of these 10 uncounted links and the wording_log counts changed in the generated files.
- Same pass: REV-17 leftover fix 5 ([rev17-leftover-fixes.md](rev17-leftover-fixes.md)) was applied to the C17-R1 red-team response in C17.json, with its wording_log entry.

## Limits

- One AI reader rated each link, mostly from the record. Only 8 links had a cached text extract under an exact file name.
- Rows 11, 24 and 28 are borderline calls.
