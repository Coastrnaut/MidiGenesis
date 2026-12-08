# RP-180 answers, H1 (C01, C02, C05, C08)

Applied 2026-12-05 from the H1 rows of `review2/objections.md` against the verifier files
`lit/review-round16-pl.json`, `lit/review-round16-cc.json` and `lit/review-round16-rse.json`. Every changed text field
has a `wording_log` entry with old and new text. Answer items: C01 claim level `redteam_response.rp180` (pl-01, pl-05),
`reasons[C01-R2].redteam_response` (pl-02), C02-R1 `redteam_response.findings` (cc-10), C05-R3 and C05-R4
`redteam_response.responses` (pl-07, rse-08), C08-R4 `redteam_response` (pl-04). One item per objection.

| Objection | Claim/reason | Answer | Fields changed | New links (work_key, reason) | Contrary entries | Note |
|---|---|---|---|---|---|---|
| cc-10 | C02-R1 | a | C02 revised_claim ("one or two" to "one to three flat baselines"); reasons[C02-R1].revised_text (Lattner clause) | arxiv:1612.04742, C02-R1 (direct, music) | - | Verifier correction used: each of the 34 pieces served as its own template (102 samples per model); IR shown as a box plot, no test; authors' quality remark kept as counterevidence |
| pl-01 | C01 claim, C01-R2, C01-R3, C02-R4 | b | C01 revised_claim (two log entries); reasons[C01-R2].revised_text; reasons[C01-R3].revised_text; reasons[C02-R4].revised_text | - | - | "typed plan" replaced by "a plan in a schema- and range-validated language"; discipline stated (syntax, names, ranges; reals with ranges; PARAM density truncated; P019 compile failure after validation, 1 of 229 cells). Code check holds |
| pl-02 | C01-R2 | b | reasons[C01-R2].revised_text (one log entry with pl-01) | arxiv:2609.23742, C01-R2 (indirect, preprint) | doi:10.1145/3729274 (Mundler, partial context); arxiv:2305.19234 (grammar prompting, partial); arxiv:2501.10868 (JSONSchemaBench, partial) on C01-R2 | Verifier recount: 37 budget/protocol (18 truncated, 12 tool-loop, 1 uncertain, 6 no MGL document), 4 parse (all after truncated turns), 3 unknown names, 2 at compile after validation; at most 4 (7) preventable; Claude direct repaired in all 54 accepted plans |
| pl-04 | C08 claim, C08-R4 | b | C08 revised_claim; reasons[C08-R4].revised_text | - | doi:10.1145/1411204.1411257 (Quotient lenses, partial, framing) on C08-R4 | Roundtrips (X5, X8: 181 of 183) are note serialisation into an engine-free plan, not plan recovery; decompiler never re-runs engines (decompiler.cpp:2-3, 50, 347-445) |
| pl-05 | C01 claim (novelty) | b (already answered, D.6) | C01 gaps | - | - | Quick and Hudak 2013 (Kulitta) named in gaps as reasoning only, not read |
| pl-07 | C05-R3 (and C05-R1 link) | b | reasons[C05-R3].revised_text; reasons[C05-R1].revised_text | doi:10.1145/3689728, C05-R1 (indirect) | - | Harness full diagnostics plus transcript vs product codes and locations only; 125 of 183 does not estimate product acceptance. Blinn not used for the repair-content point (verifier: overstated) |
| rse-08 | C05-R4 | b | reasons[C05-R4].revised_text | - | - | Narrowed to the code check ("partly"): failed cells keep an error string with code and position, enough for a coarse syntactic/other split, not the rejected text |

Rejected or irrelevant candidates for this group: none (all H1 candidates in the verifier files were "supports" or
"partial"). Lattner et al.'s C15-R1 entry belongs to H2 and was not touched.

## Not applied as decided (with reason)
- rse-08 also targets C20-R4; C20 is group H6, so only C05-R4 was changed here.
- pl-01 target "C01" was read as the claim plus every C01 reason using "typed plan" (R2 and R3); C01-R4 has no such
  wording. pl-01 is recorded once, at C01 claim level; C02-R4's change is in C02's wording_log only.
- pl-02: the decision says "2 compile failures after validation"; the verifier lists one `mgl.compile.engine_failed`
  and one `mgl.patch.overlap`. R2 says "2 at compile after validation (an engine precondition, a patch overlap)", as
  decided; the stage of the patch-overlap failure was not rechecked by the verifier.
- pl-02: JSONSchemaBench is not named in the decision; added as a partial contrary entry under brief rule 2.
- pl-05: no manuscript change made here (see below). Kulitta is not in C02's text.

## Manuscript items for the lead
- pl-01: "typed" wording at manuscript.md:34 ("a plan in a typed language (MGL)"), :73, :181, :189, :808, :1193-1194,
  :1279, :1296, :2331. Proposed: "a plan in a schema- and range-validated language (MGL)"; in sec 3.2 (from :222) add:
  "MGL validation checks syntax, name resolution and parameter ranges; parameters are reals with ranges (PARAM density
  is truncated to an integer), and a validated plan can still fail at compile on an engine precondition (1 of 229
  recorded cells, P019)." Keep "typed representation" at :179 (it describes Euterpea).
- pl-02: sec 5.8 near :518 and sec 8: "Of the 46 recorded cells without an accepted plan, 37 failed on output budget or
  the tool protocol, 4 on syntax (all after truncated earlier turns), 3 on unknown names and 2 at compile after
  validation (final-turn errors; repair-turn diagnostics were not recorded). Grammar-constrained decoding could have
  prevented at most 4 (7 with enumerated names). Claude writing MGL directly needed a repair turn in all 54 accepted
  plans."
- pl-04: Abstract :17 and Thesis :51 ("survived decompilation and recompilation"): "their realised notes survived
  serialisation into an engine-free MGL plan (one exact-note PATCH per track) and recompilation, except 8 same-pitch
  overlapping notes; the decompiler does not recover the original plan." Sec 5.5 :465: say that generated projects
  and fixtures alike are serialised as explicit notes (matching G.5 :1785). Sec 5.8 :561 and :606 similarly.
- pl-05: sec 2.6 near :178-179: "Grammar-based generation in Haskell (Quick and Hudak 2013) is a pre-LLM
  plan-then-realise language system." Only if the reference can be added (not read; reasoning only).
- pl-07: Appendix G.8 :1902 and sec 5.8: "The harness returned full diagnostics with hints and the conversation; the
  product's single repair turn returns diagnostic codes and locations only, without the rejected plan, so the 125
  accepted within one harness repair turn do not estimate the product's acceptance."
- rse-08: sec 5.8 or limitations: failed cells keep an error string with code and position, not the rejected text.

## Grade proposal after answers (A-D rubric in peer-review/claim-strength.md)
Counts direct/counted before integration; integration of the round-16 verdicts will confirm them.
- C01: R2 gains Chavan (indirect), so about 2/6; R3 still conceded; claim names two preprints. Stays **B**; all
  major objections (pl-01, pl-02) answered.
- C02: R1 gains Lattner (direct), about 5/5; claim still says few, unreplicated studies. Stays **B**.
- C05: R1 gains Blinn (indirect), about 1/4; R1 and R4 conceded in part. Stays **B**; pl-07 answered.
- C08: no new counted link; R4 conceded. Stays **B**; pl-04 answered.
