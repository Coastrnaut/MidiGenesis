# RP-179 answers, G6 (C10, C11, C12, C20)

Applied 2026-12-04 against the final verifier files `lit/review-round15-systems.json`, `-agents.json`,
`-ethics.json` and `-stats.json`. Code facts are the verifiers' checks at the pin f30c9b8d. Claims describe the
pinned build; post-pin fixes are noted as planned (Round 6 chores) or, where Table A1 records them, as landed after
the pin. Files written: `lit/C10.json`, `lit/C11.json`, `lit/C12.json`, `lit/C20.json`, this log.

| Objection | Claim/reason | Answer | Fields changed | New links (work_key, reason) | Contrary entries | Note |
|---|---|---|---|---|---|---|
| ethics-05 | C10 (claim), C10-R2 | b | C10.revised_claim; C10-R2.revised_text, argument_note; C10.gaps (two edits) | - | doi:10.1007/s00146-025-02601-6 (Herington et al.), C10-R2 | Fewer content categories now limited to prompt and turn text; song.notes (11 of 20 role tool sets, not every role) sent bar, tick, duration, pitch, velocity and track name, up to 200 notes per call, unredacted; provider retention and training terms are outside MidiGenesis's control and consent covers only agreement to send. Post-pin 6a3fe843 (tool-result redaction, track-name aliases) noted in gaps |
| systems-07 | C10-R1 | c (already answered) | none | - | - | Recorded only; the egress-capture sentence is a manuscript future-work item |
| agents-05 | C11 (claim) | c | C11.revised_claim; C11.gaps; C11-R1.argument_note; C11-R2.argument_note | doi:10.48550/arxiv.2506.09501 (Yuan et al.), C11-R1; openalex:W7202357543 (Abraham and Bucknall), C11-R2 | openalex:W7242029918 (Tan et al.), C11-R1, context | Kept as design rationale with no evaluation (owner rule); recorded names can be aliases; by owner decision connect picks the newest Opus though Anthropic names pinned snapshots; comparisons over time need the served version recorded; benefit untested without a crossed design. Post-pin dde52f17 pin option noted in gaps |
| systems-11 | C11 (claim) | c (merged with agents-05) | via agents-05 | - | - | "Recorded" is no longer readable as "fixed" |
| agents-06 | C12 (claim), C12-R1 | b | C12.revised_claim; C12-R1.revised_text, argument_note (two edits) | - | openalex:W7241633487 (Zhang et al.), C12-R1 | Request count and declared max_tokens bounded by construction; money bound an estimate (heuristic input bound budget.cpp:78-90, base input rate :251-255, no bound without price :256-257, approver :269, output term 0 without max_tokens :235); Zhang not counted (relays do not apply to direct API calls) |
| systems-04 | C12 (claim), C12-R1 | b (merged with agents-06) | as agents-06 | - | - | Overrun recorded after the call (provider_budget.cpp:283-284) and counted by later admissions (:103-110); spend can exceed the cap by in-flight overruns; overrun rate unmeasured |
| systems-05 | C12 (claim), C12-R3 | b | C12.revised_claim ("at the application layer"); C12-R3.revised_text, argument_note | - | arxiv:2611.23353 (Xu), C12-R3; doi:10.5281/zenodo.23377447 (Medipally), C12-R3 | At-most-once holds at the application layer; Qt 6.8.3/6.11.1 HTTP/1.1 can resend a POST after the body is sent and before a reply header, without connection reuse (verifier: broader than the referee said); loopback path affected; HTTP/2 for provider calls not checked; ambiguity without reconciliation stated as a cost |
| systems-03 | C20-R1 | c | C20-R1.revised_text, argument_note; rebuttal_hint of contrary doi:10.1145/3510003.3510163 | - | doi:10.3389/fninf.2015.00012 (Glatard et al.), C20-R1; doi:10.1145/1353445.1353446 (Monniaux), C20-R1 | Hint "CPU-only integer/symbolic code" corrected: the Gaussian sampler (std::log, std::cos; random.cpp:73) and four of the chaotic engines (Thomas, Ikeda, sine circle, Chirikov; dynamical_systems.cpp:48, 55, 73, 78) use library transcendental functions; byte identity expected only for the same binary and runtime library; Monniaux's 11.5% marked as an adversarial argument |
| stats-05 | C20 (claim) | c | C20.revised_claim | - | - | Only the authors can re-execute so far: outputs outside version control (.gitignore:71), release held, Windows MSVC and Qt 6 build needed |
| stats-08 | C20 (claim), C20-R1 | b | C20.revised_claim; C20-R1.revised_text, argument_note | doi:10.3389/fninf.2017.00076 (Plesser), C20-R1 | - | Term kept with the definition: same-machine, same-build re-execution (ACM 2016 repeatability; Goodman et al. methods reproducibility); ACM sense dated because ACM swapped terms in 2020 |
| stats-09 | C20-R1 | a | C20-R1.revised_text, argument_note; C20.gaps | - | - | VS 2022 (CI) and VS 2026 (local) pass the same pinned-hash tests when CI is green (deviation 18): reported as a small cross-compiler observation, not as the proposed census |

Additional verified link outside a G6 objection: openalex:W7242542998 (Lian, preprint) on C11-R4 (round-15 agents
verdict supports, raised under agents-09, which the lead owns); C11-R4.argument_note gained one sentence. Logged in
wording_log under "agents-09 (verified link on C11-R4)"; no redteam_response item, since agents-09 is not a G6 row.

Totals: 11 objections answered (a 1, b 5, c 5; of these 2 recorded as already answered or merged: systems-07,
systems-11). New counted links 4 (Yuan, Abraham, Lian on C11; Plesser on C20; all indirect). Contrary or context
entries 7. Rejected or irrelevant candidates in G6: none (no round-15 verdict of irrelevant or contradicted-identity
fell on C10, C11, C12 or C20). Counted links after the edits (counted/direct, by the integrate.py rule, read-only
check): C10 6/3, 6/2, 8/6, 4/2; C11 5/2, 5/4, 4/3, 4/3; C12 10/5, 6/4, 6/2, 7/5; C20 5/3, 4/4, 4/4, 6/2.

## Not applied as decided (with reason)

- agents-05: Tan et al. is in the decision's basis but not counted. The verifier gave "supports" with locator and
  finding only partly accurate (the 28 and 20 runs cover every top-20 entry of a board; one clean contrast is four
  cells), so it fails the counting rule; it is a context entry on C11-R1 and is cited in the claim as a preprint.
- agents-05: "the product records model aliases" is written as "records model names, which can be aliases": the
  verifier found the recorded id is whatever the model list returns (claude-opus-5-5 in the logs), not shown to be
  an alias in every case.
- systems-03: "UCRT updates with Windows" is the referee's fact, not in Glatard or Monniaux (verifier note); it is
  stated as the referee's point, not tested. Whether MSVC inlines any of these calls, and whether any X1 piece used
  the affected strategies, was not verified; both are stated.
- ethics-05: what the consent dialog says about provider retention and training was not checked, so the claim says
  consent records agreement to send and does not cover retention or training, and gaps says the dialog text is not
  reported. The referee's "every role" and "sec 3.4 does not say so" were corrected per the verifier.
- agents-06: the referee's acceptance test (ratio of reported input tokens to the preflight estimate over MG-286
  records) was not run (research does not change product code; no new runs in this task); the overrun rate is stated
  as unmeasured.
- stats-09: the referee's alternative (run the X8 census on the CI build) was not run; only the existing green-CI
  agreement is reported.

## Manuscript items for the lead (claim text the manuscript repeats, if any; line and fix)

Line numbers are at HEAD 2c17857de (the working copy is being edited by the lead).

1. Line 993 (C.3): "fewer requests, content categories and destinations" -> "fewer requests, fewer content categories
   in prompt and turn text and fewer destinations; at the pin, tool-using role tasks also sent note content and track
   names through song.notes (11 of 20 role tool sets)". Lines 994-995: "under its own retention terms" -> "under its
   own retention and training terms, which consent does not cover" (ethics-05).
2. Line 995 (C.3): "Caps, per-role shares and at-most-once dispatch bound spend by construction" -> "bound the request
   count and each call's declared output by construction; the money bound is an estimate and overruns are recorded
   after the call" (agents-06, systems-04).
3. Lines 225 (Sec 3.4) and 1283 (E.4): "budget reservation with hard caps" / "and hard caps" -> "caps on reserved
   spend, with overruns recorded after the call" (systems-04).
4. Lines 225 and 1284: "no automatic resend of an uncertain request" -> add "by the application; the HTTP library may
   resend below it on HTTP/1.1 (untested)" (systems-05).
5. Lines 1287-1289 (E.4): track names "reached the provider through song.summary and song.notes" -> add that song.notes
   also sent each note's bar, tick, duration, pitch and velocity, up to 200 notes per call (ethics-05).
6. Line 370 (Sec 5.1) or 1524, and Sec 9 lines 708 and 2178: add "The offline path calls library transcendental
   functions (logarithm and cosine in the Gaussian sampler, sine and cosine in four chaotic engines), which IEEE 754
   does not fix and which can differ between math-library versions (Monniaux 2008; Glatard et al. 2015); byte identity
   is expected only for the same binary and runtime library" (systems-03). Bibliography entries for Monniaux, Glatard
   and Plesser if cited.
7. Lines 224 and 1276: "versions are recorded, not pinned" -> add that recorded names can be aliases and that Anthropic
   offers pinned snapshots the connect step did not use at the pin (agents-05; Abraham and Bucknall).
8. Future work or Sec 6 (systems-07): "An OS-level egress capture of one offline and one declined-consent run is the
   cheapest test of the boundary and was not run."
9. stats-05, stats-08, stats-09: already reflected at HEAD (line 48 "narrow sense of repeatable"; lines 761-764
   outside re-execution and the two-compiler observation). If ACM is named, date it (2016 terms; swapped in 2020).

## Grade proposal after answers (A-D rubric in peer-review/claim-strength.md)

| Claim | R1 | R2 | R3 | R4 | Before | Proposed | Basis |
|---|---|---|---|---|---|---|---|
| C10 | 6/3 | 6/2 | 8/6 | 4/2 | C | C | design rationale; no traffic capture; content-category clause narrowed to prompt and turn text |
| C11 | 5/2 | 5/4 | 4/3 | 4/3 | C | C | design rationale with no evaluation of its benefit (conceded, owner rule keeps the claim) |
| C12 | 10/5 | 6/4 | 6/2 | 7/5 | A | B | R1 now bounds requests and declared output only, money as an estimate; R3 holds at the application layer only, transport resend untested; both are concessions inside narrowed reasons |
| C20 | 5/3 | 4/4 | 4/4 (conceded) | 6/2 (conceded) | B | B | R3 and R4 conceded; one machine; only the authors can re-execute so far; math-library dependence conceded |
