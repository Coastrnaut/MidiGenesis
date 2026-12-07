# RP-179 answers, G4 (C04, C05, C06)

Applied 2026-12-04 against `lit/review-round15-agents.json`, `lit/review-round15-hci.json` and
`lit/review-round15-stats.json`. Every answer is recorded as a `redteam_response` item (`responses` list for the
dict-shaped C04 and C05 reason structures; the reason list for C06) and every changed text field has a
`wording_log` entry. `python -I tools/test_integrate_redteam.py`: ok.

| Objection | Claim/reason | Answer | Fields changed | New links (work_key, reason) | Contrary entries | Note |
|---|---|---|---|---|---|---|
| agents-03 | C04-R1 | b | reasons[C04-R1].revised_text, argument_note, contrary | none | openalex:W7225258514 (Yang et al. 2026, contradicts); openalex:W7233915691 (PACE, support-side partial, context) | R1 now claims partitioning as an organisational device only; no accuracy benefit. Numbers from the verifier: first-pass accuracy unchanged without roles; recovery exploratory (+0.009, -0.014 to +0.033); forced submission 0.198 to 0.613; PACE -0.042 (PI -0.515 to +0.125), 53 of 123. Which of the 9 running role profiles gate proposals was not checked; said so. |
| agents-04 | C06-R4 (and C06 claim, C05-R3) | b | revised_claim (C06); reasons[C06-R4].revised_text, argument_note, contrary; reasons[C05-R3].revised_text | none | openalex:W7242542668 (Garbage In, Verified Out; partial, context) on C06-R4 | Soundness claimed only for MGL validation and lock checks. Unsound deterministic checks listed with the verifier's file:line (manuscript.md:252-253, 449, 545, 561, 580, 588-590, 660, 1303-1304, 1652, 1888, 1893-1894; paper-code-mismatches.md:231-232). Reviser at pin f30c9b8d gates on critic metrics including leap recovery and accent alignment (revision_specialist.cpp:66-75, 238-268; critic_guided.cpp:290-291); worded as "the reviser in the pinned code", because manuscript.md:895, :903 say its multi-round loop ran only through tests and real_validation. Mandated-repair caveat stated. Answer recorded at C06-R4 and C05-R3. |
| agents-07 | C06-R2 | b | reasons[C06-R2].revised_text, contrary | none | doi:10.48550/arxiv.2409.12917 (SCoRe, contradicts for trained models) | Evidence dated to models not trained to self-correct; verifier's corrected numbers (15.8% to 1.4% of all MATH problems, Table 2). The premise that Claude and Qwen are RL-trained to self-correct was not verified, so the text says it is not shown. |
| agents-08 | C06-R3 | b | reasons[C06-R3].revised_text, links | openalex:W7223158108 (Adaptive Replay Refinement), C06-R3, indirect, counted via round-15 "supports" | none | Convergence-triggered stop named as an alternative to a fixed limit; "matched" majority voting on three of five benchmarks (fell short on two), up to 2.4x fewer serial passes. C06-R3 counted links 7 to 8. |
| agents-10 | C05-R1 | c (already answered) | none | none | none | ClashEval, GSM-IC, SWE-agent viewer and the 8B tool-calling result are already in revised_text and argument_note (RP-142 concession). Recorded only. |
| hci-06 | C04-R1 | b | reasons[C04-R1].revised_text, argument_note | none | none | Text now says AI Chains, AI Song Contest and Cococo are human-in-the-loop and show that people find decomposed, steerable steps more controllable, not that LLM roles help. No hci verifier entry for this reasoning-only objection. The three links were left counted, as the decision changes wording only (see below). |
| stats-10 | C06-R3 | a | reasons[C06-R3].revised_text | none | none | In-domain repair-turn counts added as observation (48 no repair, 77 after one, 58 after two, 46 failed: 2 Claude, 44 Qwen, of 229), confirmed by the stats verifier at manuscript.md:474-476; harness allowed two turns where the product allows one; no resampling baseline. |
| ethics-07 | C05-R1 | b | reasons[C05-R1].revised_text | none | none | Reasoning only: derived facts are estimates within a major/minor tonal frame and can steer revisions of modal, drone or non-tonal material toward that frame's norms. The referee's basis works were not added (no verifier entry). |

Additional entry outside the G4 objection list: `doi:10.48550/arxiv.2402.01817` (LLM-Modulo, ICML 2024 position
paper), a support-side candidate for C04-R3 that the verifier rated partial, added as a context entry to
`reasons[C04-R3].contrary` with `redteam_note` "RP-179 agents-01". Objection agents-01 belongs to G3 (C01), so no
`redteam_response` item was written for it in C04.

Not added (rejected or irrelevant for G4 scopes): none. The hci verifier's two candidates near G4 (Cococo for
C07-R4, MusiChat for C07-R4) target C07, not G4 reasons.

## Not applied as decided (with reason)
- hci-06: the referee proposed removing AI Chains, AI Song Contest and Cococo from the C04-R1 link count. The lead
  decision asks only for wording, so the links stay counted; the lead may still uncount them (the review files would
  need a verdict change, outside this agent's scope). If they are uncounted, C04-R1 drops from 7 to 4 counted links
  (2 direct), and the grade below is unchanged.
- agents-04: the decision says "the shipped reviser"; the text says "the reviser in the pinned code" because the
  manuscript (lines 895, 903) records that its multi-round loop ran only through tests and real_validation at the pin.
- agents-07: the referee's premise that Claude Opus 5.5 and Qwen3.8 are RL-trained to self-correct is not supported by
  the verifier, so it is stated as unknown rather than as a fact.

## Manuscript items for the lead (claim text the manuscript repeats, if any; line and fix)
- manuscript.md:116-120 (Sec 2.2, roles and multiple agents): add the matched-budget role result and the
  gatekeeping risk, e.g. "At a matched call budget, removing role instructions did not lower first-pass accuracy, and
  a reviewer role that withheld submission reduced recovery (Yang et al. 2026, preprint)", and say role partitioning
  is claimed only as an organisational device.
- Wherever the manuscript says MidiGenesis checks are sound or answers reward hacking by determinism (C06 discussion;
  none found by keyword search for "not writable" or "deterministic and not"): add that only MGL validation and lock
  checks are claimed sound, and metric guards are not (the Sec 5.6, 5.10 and G.9 findings).
- Sec 5.8 (manuscript.md:474-476) already reports the repair-turn counts; the discussion of C06 can cite them as
  observational constraint-satisfaction data with no resampling baseline.

## Grade proposal after answers (A-D rubric in peer-review/claim-strength.md)
- C04: B (unchanged). Counts R1 2/7, R2 3/8, R3 1/4, R4 2/3; R3 has one direct link; every major objection of G4
  answered (agents-03).
- C05: B (unchanged). R1 and R4 conceded; agents-04 answered at C05-R3 by narrowing.
- C06: A (unchanged by the rubric). R3 gains one indirect counted link (7 to 8; direct count unchanged); no reason is
  conceded; the major objection agents-04 is answered by narrowing; the claim now limits soundness in MidiGenesis to
  MGL validation and lock checks, a scope limit rather than a declaration that the evidence is few. The lead may
  judge the new MidiGenesis sentence as weakening the claim to B.
