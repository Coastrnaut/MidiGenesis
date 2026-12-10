# B2: the 400 USD study re-scoped to one question, "do MCP tools improve full MIDI songs?"

Date: 2026-12-10 (EST). Author: research agent B2 for the research lead. Doc-only proposal for a prospective
amendment. It registers nothing, seals nothing and spends nothing. Nothing was built or run. The sealed files
(study400-funding-triggers.md at aa9786350, amendments 001-004, preregistration.json) are not edited. No RC1 outcome
or adherence value was read. No bench or pilot outcome figure is used for sizing.

Read on research/paper at 9d4884ca2: agents-1210/a8-study400-plan.md; study400-funding-triggers.md and amendments
001-004; tool-use-pilot-feasibility.md; midi-frozen-vs-optimised-draft.md (O4-O6); steer13/r2-research-answers.md
(G8, G9); listening-plan-owner-60min-draft.md; mg-375-full-song-workflow.md; specs/375-mg-375-full-song-workflow/
(spec, contract); tests/tools/real_validation.cpp `cmdFullSong` (lines 1967-2090).

Owner steer (research session, ~10:45 EST, verbatim excerpt): "it would be interesting to prove that the tools
actually improve full midi song results".

## 1. Route facts that shape the design

- `real_validation fullsong --variant plan_only|tool_use` is the only route that switches tools on and off on a full
  song with everything else equal. Both variants share the request text, repairs (default 2), critique rounds and
  token limits. `--check-draft yes` gives both arms a matched "check your draft" instruction (line 2020).
- **It composes one fixed song.** It always calls `orch::offlineReference()` (line 1992), the MG-060 five-minute,
  seven-track, 160-bar reference. There is no brief input. `midigenesis_ws compose` already builds a request from
  `--preset/--seed/--tempo/--key/--form/--title`, so the pattern exists, but fullsong does not use it.
- **It is not on the safe spend path.** It reads one `--key-file` (line 2005) and its own wire cap. It has no key
  ring, shares, credit gate or dry-run worst case W. CLAUDE.md forbids `fullsong --dry-run` as a no-send probe.
- **Cost per song is the main unknown.** The song has about 140 window tasks. The MG-375 mock run made 168 calls
  (plan_only) versus 336 (tool_use) per song. At 0.70-1.50 USD per song that is under 1 cent per call, which is
  unlikely at 3000 output tokens on the pinned model. So the form will probably have to shrink (section 6, risk 1).
- The aisong `--role-tools off` option (O6) is a possible second route. It is not on this branch, and its tools-off
  arm also drops tool turns. This design keeps fullsong as the route and names aisong T0 only as the fallback.

## 2. Arms, unit and pairing

- **Arm P (plan_only)** and **arm T (tool_use)**: `real_validation fullsong` on one qualified release, with the same
  pinned model id and effort (O06), max tokens, repairs (2), critique rounds (fixed, recommended 0 so the review
  stage does not add a provider effect), `--check-draft yes`, workers 1, and one fixed tool set (plain or
  `--rich-tools yes`, chosen in the protocol, never switched).
- **Same budget:** one per-song cap, identical in both arms, set to arm T's dry-run worst case W for the chosen form.
  A song stopped by the cap is a completed attempt that is not acceptable. Cost per song and per acceptable song are
  reported, so the price of tools is visible beside any benefit.
- **Unit:** one song. **Pair:** one fresh brief with one fresh seed, run once in each arm. More briefs beat more seeds
  per brief for this question.
- **Order:** pairs run in the frozen list order. Within a pair the arms run back to back. Which arm goes first
  alternates by pair, fixed in the order file before any send, so both arms see the same time window and provider state.
- **Estimand:** tools offered versus not offered, as delivered by the route (intention to treat). A loop-limit or
  repair failure counts against the arm where it happens. The loop-limit failure class must be fixed and qualified
  first (G3, Round 8), so it is not a route defect.

## 3. The one primary outcome

**Primary: acceptable full song (yes or no per song).** A song is acceptable when all of these hold, computed by the
offline oracle with no person involved:
1. the run ended normally: no provider error, no `uncertain` request, not stopped by the per-song cap;
2. every window task was accepted (none failed or quarantined after its repairs);
3. the structure check passes: the planned tracks, bars and sections, 0 notes outside their window;
4. the export is a valid MIDI file whose hash matches the run record;
5. every registered guard is inside its band (for example: no empty track, pitch and density bands, in-key share).
   The guard list and bands are frozen in the protocol before the pilot.

**Why this one.**
- It is binary, objective and computed by an oracle, so it needs no listener and no quality judgement.
- Metrics enter only as guards ("not broken, not garbage"), never as a quality score, as the research rule requires.
- It matches the paired Newcombe interval, and its sample size depends only on discordance.
- It answers the owner's question in the form this system can defend: "did offering the tools raise the share of
  full songs that come out whole and pass the guards?". It does not claim better music.

**Not primary:** a composite metric score (metric validity is not shown), and owner listening (one listener, at most
60 minutes, limited evidence only; G9, O4).

## 4. Analysis (frozen in the protocol)

- **Primary estimate:** share acceptable in T minus share acceptable in P, over all intended pairs. Discordant counts
  (T only, P only) are reported with the total.
- **Primary interval:** paired Newcombe interval, **Newcombe 1998 method 10** (Stat Med 17:2635-2650, p. 2639: Wilson
  score limits without continuity correction, combined with the continuity-corrected phi), **level 95%**. The oracle's
  `newcombe_paired_score` must be tested at 0.95, with a golden row where methods 8 and 10 differ (a8 N1, N2).
- **Reading rule (stated now):** "tools raised the acceptable share" only if the lower 95% limit is above 0; "tools
  lowered it" only if the upper limit is below 0; otherwise "no clear difference". No p value and no alpha unless the
  owner changes the study from exploratory to confirmatory (owner question Q1, section 7).
- **Sensitivity:** method 8 at 95%; the same estimate on pairs where neither song had a provider-side technical
  failure (labelled sensitivity, never replacing the primary).
- **Secondary, descriptive, each with its own interval:** first-attempt window acceptance per song (paired
  difference, Hodges-Lehmann estimate with the exact Wilcoxon-inverted interval at 95%, `hlExactInterval` with the
  level passed explicitly; a8 R26 option (a)); repair turns; calls, tool calls and tokens; cost per song and per
  acceptable song; each guard value. No secondary can change the primary reading.
- **Missing pairs:** every intended pair is reported with a missing reason. The no-output rule makes a missing song
  "not acceptable", except a pair lost to a cap stop of the whole study, which is reported as not run.

## 5. Sample size and cost (all figures planning values, not outcomes)

Rule: 400 USD total. Pilot = 10 dev briefs x 2 arms + an arm-P retest on 8 of them (28 songs). A 40 USD reserve for
in-flight reservations and overruns (released if unused). Retry allowance 10% on the main block. n = largest multiple
of 10 in [60, 150] that fits; 150 is the brief-writing ceiling.

| Price per song (P / T) | Pilot USD | Main room USD | USD per pair incl. retry | n pairs | Planned spend USD |
|---|---|---|---|---|---|
| 0.70 / 0.70 | 19.60 | 340.40 | 1.54 | 150 (ceiling) | 250.60 |
| 1.00 / 1.00 | 28.00 | 332.00 | 2.20 | 150 | 358.00 |
| 0.70 / 1.50 | 27.60 | 332.40 | 2.42 | 130 | 342.20 |
| 1.25 / 1.25 | 35.00 | 325.00 | 2.75 | 110 | 337.50 |
| 1.50 / 1.50 | 42.00 | 318.00 | 3.30 | 90 | 339.00 |

Precision of the primary, half-width about 1.96 x sqrt((d - g^2) / n), d = discordant share, g = true difference:

| d - g^2 | n = 90 | n = 110 | n = 130 | n = 150 |
|---|---|---|---|---|
| 0.10 | 0.065 | 0.059 | 0.054 | 0.051 |
| 0.20 | 0.092 | 0.084 | 0.077 | 0.072 |
| 0.30 | 0.113 | 0.102 | 0.094 | 0.088 |

So the study reaches about plus or minus 0.05-0.11 across the price range. Above about 1.50 USD per song n falls
below 90 and the form must shrink (risk 1). Funding then follows triggers sealed before the pilot (section 7, B).

## 6. Fresh briefs and seeds

- A new set of full-song briefs written by research: 10 pilot briefs plus a main set of at least 1.3 x 150 = 195,
  sealed by the custodian, so T5-style capping still works. They share no text with RC1, protocol O, the M3 briefs,
  T1/T1b/T2/RR, the A5 briefs or the tuning prompts; an overlap audit (as E17) reports 0 shared briefs.
- Seeds come from a recorded RNG seed committed before the pilot. Seeds 4 and 5 and every RC1 or O seed are excluded.
- RC1 and the O-min pilot (O5/O6) are cited only as feasibility input (does the machinery run, what a call costs),
  never as evidence and never to choose the primary or a threshold.

## 7. What transfers from the a8 rows, what is obsolete, what is new

**Transfers (closes as in a8):** E18 (paired Newcombe and HL in the oracle, now at 0.95), R25 (hand goldens), N1
(method 10 wording), N2 (level as a tested parameter), R26 (exact HL at 0.95, for the secondary), E19 (output path),
J01 (X06 closeout), E16-like dry-run, E17 (overlap audit, on the new set), R08 (literature and novelty: closest
alternative for tool use in music generation), R12 (protocol assembly as one frozen file), R13 (gate readiness), R24
(command list), R19-R21 (inclusion, list freeze, re-check, on the new brief set), O06, O08, O09, O17, O19, O21.

**Obsolete under the re-scope:** F1 (native B vs C) and the A5 pilot, arm D and SEALED T6, S-nolock, H3 and T4 (lock
presence), R01, R03, R06, R11 (S-6 and S-10 items for F1/F2), R22 (amendment-005 T1e for three arms), O16 (Holm, moot),
O07 (volunteers, ruled out), C17, C18. E01-E03, E09, E10 are obsolete where they serve only A5; each is re-checked.
O20 becomes the owner-only 60-minute session below. O12 (oracle or product values primary) stays, for the new oracle.

**New engineering rows (Round 8):**
- NE1 fullsong on the key ring, shares and credit gate; `--key-file` never read on the ring route.
- NE2 dry-run worst case W per song for both variants, with no send, through the shared preflight (never
  `fullsong --dry-run` as it is now).
- NE3 brief and seed input for fullsong (a ComposeRequest from a brief file, as `compose` does), with `--brief-id`.
- NE4 no-send tests: unknown variant refused; T options refused with plan_only; defaults byte-identical; the cap
  stop and the no-resend rule exercised on mocks.
- NE5 song-level acceptability oracle (section 3 items 1-5) with goldens and planted failures.
- NE6 the order file and pair driver (alternating arm order, checkpoint, every intended pair recorded).
- NE7 qualification on mock and on local Qwen (0 USD) at the chosen form, including the loop-limit fix (G3).

**New research rows:** NR1 brief set and seed draw; NR2 guard list and bands; NR3 form-size ruling from W (fixed
ladder: full 160 bars, then 3 sections and 64 bars, then 4 tracks); NR4 route ruling (fullsong, or aisong T0 only if
NE1-NE7 cannot pass); NR5 the amendments below. **Owner:** Q1 exploratory or confirmatory label; Q2 keys and budget
activation; Q3 listening yes or no.

**Listening (optional, limited evidence):** one owner-only session, at most 60 minutes, blind and seeded, answer key
outside the folder, 45 s excerpts by the O4 rule. Part A: 20 P vs T pairs where both songs are acceptable, one per
brief, seeded draw. Part B: 10-excerpt garbage screen. Counts only, own table, never pooled, never primary.

## 8. Amendment outline (numbers follow whatever is sealed first; 005 is taken if R22 is sealed)

**A (expected 005): release of the F2 family and arm D.** Owner decision quoted with time, made before any F2 pilot
send. It only narrows funding (sealed section 9 allows narrowing after A5): F2, D and the 80 USD reserve are "not run
(re-scoped)". The 400 USD (minus anything spent) is released to study B. F1 is "not run" too, or kept as a 0 USD
side study by the owner's choice.

**B (expected 006): protocol 400-T, tools versus plan-only on full songs.** A new frozen protocol with its own funding
triggers, sealed before its pilot:
- T1' cost: c_a = 1.5 x the largest charged USD per song in each arm's pilot; n_fit as section 5 (reserve 40, retry
  10%, in-flight K); met if n_fit >= 80.
- T2' technical validity: at most 2 of 10 failed songs per arm, and no `uncertain` request anywhere.
- T3' noise: arm-P retest discordance on acceptable at most 0.25 on at least 8 pairs (script shows only the count).
- T4' not at floor or ceiling: pooled acceptable share of both arms together in [0.10, 0.90]. The script shows the
  pooled share only, never a per-arm value or a direction.
- T5' at least 1.3 n sealed briefs; NE1-NE7 recorded pass on the qualified release.
- Decision: all met, fund n; otherwise release. Unknown is not met. The owner accepts or releases, nothing more.

## 9. Preregistration checklist (all before the first main-block send)

- [ ] Amendments A and B sealed with sha256; owner approvals quoted with times.
- [ ] Route, form, tool set, model id, effort, max tokens, repairs, critique rounds, check-draft text frozen.
- [ ] Per-song cap = arm T's W; dry-run output committed.
- [ ] Primary definition, guard list and bands, oracle commit and goldens frozen.
- [ ] Analysis: method 10, 95%, reading rule, sensitivity, secondaries, missing-pair rule; oracle commit named.
- [ ] Brief set sealed, overlap audit 0, seed draw recorded, order file hashed.
- [ ] Pilot run and T1'-T5' recorded; n fixed before the withheld set opens.
- [ ] Owner Q1-Q3 answered; venue (O08) and outside reviewer (O09) named.
- [ ] Listening plan frozen if used; label text for every exploratory part.

## 10. Risks

1. **Cost.** At 140 windows the song will likely cost more than 1.50 USD. Mitigation: NR3 ladder fixed before the
   pilot; T1' releases the money if even the smallest form does not fit.
2. **Ceiling.** With 2 repairs both arms may pass almost always, so discordance is low and the study says little.
   T4' catches this on the pilot without showing a direction.
3. **Cap asymmetry.** Tools cost more tokens, so an equal cap can stop T songs more often. That is part of the
   estimand; cost is reported beside the result.
4. **Instruction asymmetry.** The check-draft text must mention tools in T only. It is fixed and quoted in the protocol.
5. **Narrow claim.** "Acceptable" is validity plus guards, not musical quality. The paper says so.
6. **One model, one route.** The result covers the pinned model and fullsong only.
7. **Keys and dates.** Needs new keys (O17) after the Dec 13 expiry; time drift is handled by alternating order.
8. **Fixed reference leakage.** Until NE3 lands every song is the same reference, and a study on it would be one
   brief. No paid send before NE3 passes.
