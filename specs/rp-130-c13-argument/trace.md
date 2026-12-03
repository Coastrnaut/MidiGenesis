# Trace: argument node C13 (RP-130)

Node: `docs/lab/paper/argument-nodes/C13.md` (273 words without heading and Check line; lead limit 275).
Sources re-read 2026-12-03: `lit/C13.json` after RP-086..RP-089, `claim-evidence-matrix.csv` rows 178-189 (12 counted
links; direct R1 2, R2 2, R3 1, R4 1), `counterarguments.md` § C13, `experiments.md` X1-X7, `argument-map.md` lines
28, 36-37, 62, nodes C02, C03, C05, C06, C08, C11.

Change against research.md D3: matrix already lists McKay and Fujinaga as indirect (RP-087 aligned lit/C13.json to it);
counts unchanged. RP-086..RP-089 merged 13 entries (11 links, 2 contrary; 11 distinct works, Yin et al. and Urbano et al. 2013 under
both R1 and R4) that are not counted until re-review; the node cites none of them as support.

## Statements

| field | statement | source type | source id | locator |
|---|---|---|---|---|
| Claim | diagnostics, not universal quality measures; selected construct; matched reference; exploitable under strong optimisation; directional agreement in narrow settings | revised claim | lit/C13.json `revised_claim` | distilled, no new content |
| Warrant | metrics describe selected facets | counted link | C13-R1 doi:10.1145/3769106 (Lerch et al.); doi:10.1007/s00521-018-3849-7 (Yang and Lerch) | matrix rows 178-179 |
| Warrant | standard metrics largely independent | counted link | C13-R1 arxiv:1511.01844 (Theis et al.) | matrix row 180 |
| Warrant | values differ by genre and corpus | counted link | C13-R2 Yang and Lerch; arxiv:2008.01951 (MusPy) | matrix rows 181-182 |
| Warrant | McKay and Fujinaga support jointly only | counted link | C13-R2 ismir:2004-000240 (indirect) | matrix row 183; R2 argument_note |
| Warrant | hard optimisation raises proxy, lowers target | counted link | C13-R3 arxiv:2210.10760 (Gao); arxiv:2201.03544 (Pan); arxiv:1611.02796 (Sequence Tutor) | matrix rows 184-186 |
| Warrant | point comparisons mislead without uncertainty and missingness | counted link | C13-R4 arxiv:2108.13264 (Agarwal); ismir:2011-000023 (Urbano 2011); doi:10.1136/bmj.b2393 (Sterne) | matrix rows 187-189 |
| Warrant | so a value reports one construct, not overall quality | inference | R1-R4 jointly | revised claim |
| Qualifiers | listener agreement directional and style-bound | counterargument entry | counterarguments.md § C13 (Jazz Transformer, Sequence Tutor) | C13-R1 contrary |
| Qualifiers | encoding effects unshown | reason wording | C13-R2 revised_text | lit/C13.json |
| Qualifiers | small-pool selection bounds exploitation | counterargument entry | C13-R3 contrary doi:10.52202/068431-0687 (Skalse) | counterarguments.md § C13 |
| Qualifiers | missingness evidence non-music | reason note / reviewer | counterarguments.md § C13 Reviewer line; C13-R4 `missingness_gap` (RP-089) | lit/C13.json |
| Qualifiers | our metrics lack perceptual validation | counterargument entry | counterarguments.md § C13 | strongest counterargument text |
| Qualifiers | revision-3 merges await re-review | process | RP-086..RP-089 merges (`merged_from`) | lit/C13.json |
| Counterargument | metric bundles agree with listening tests | counterargument entry | counterarguments.md § C13; C13-R1 contrary arxiv:2008.01307, arxiv:1611.02796 | Sec 4-7; Sec 5.1 |
| Response | concession: diagnostic is not unrelated to quality | revised claim | lit/C13.json `revised_claim` | - |
| Response | rebuttal: directional, narrow, reference-matched; no correlations computed | counterargument entry | C13-R1 contrary arxiv:2008.01307 finding | counterarguments.md § C13 |
| Experiments | X6: 5 of 5 testable pitch metrics passed; 2 misassigned; velocity invariance partly failed; 39 of 110 metrics reported | experiment result | experiments.md X6 | table and Readings |
| Experiments | X7: ND fraction outside top 3 0.68 vs random 0.70 | experiment result | experiments.md X7 | post hoc references, interpretation |
| Experiments | X1-X5 do not bear on C13 | experiment scope | experiments.md X1-X5 headings and endpoints | no metric-validity endpoint |

## Edges (proposed, unconfirmed; the lead confirms in argument-map.md)

| other claim | relation | reason | checked against | kept or dropped |
|---|---|---|---|---|
| C05 | qualifies | diagnoses from musical tools rest on metrics that are diagnostics | argument-map.md line 36 (C05, C06 → C13); node C05 Edges (depends on C13) | kept |
| C06 | qualifies | bounded revision checks are diagnostics, not quality; C06 revised claim leaves aesthetics untested | argument-map.md line 36; node C06 Edges (qualified by C13); lit/C06.json revised_claim | kept |
| C14 | supports in part | no single score stands for quality (R1); X7 found weak trade-offs, as C14's revised claim states | lit/C14.json revised_claim (X7 sentence); argument-map.md line 36 | kept, qualified |
| C19 | joint (P5) | both set what may not be concluded | argument-map.md lines 28 and 37; lit/C19.json revised_claim (no perceived-quality claim) | kept |
| C02, C03, C08, C11 | qualified by C13 (incoming) | stated in those nodes' own Edges fields | nodes C02, C03, C08, C11 | not repeated in the C13 node (length limit); noted for the lead |

## Round 3 revision (2026-12-03, review-round3-C13; supersedes the rows above where they differ)

Node: 273 words by `wc -w` on the whole file, 257 without heading and Check line (limit 275). Counts after the
round-3 review (counted once integrate.py reruns): R1 6/3, R2 4/3, R3 5/2, R4 5/1 countable/direct; Madaan et al.
countable (indirect) after rewording, pending re-review. Directness rule recorded on every reason (`directness_rule`).
Not cited as support: Beirami et al. (qualifier, contrary list), Madaan et al. (pending), McFee et al. 2016 (context).

| field | statement | source type | source id | locator |
|---|---|---|---|---|
| Claim | unchanged distillation; directional agreement includes Huang et al. 2025 | revised claim | lit/C13.json `revised_claim` | - |
| Warrant | audio FAD barely tracked listener preference | counted link | C13-R1 arxiv:2503.16669 (Huang et al. 2025, direct, audio) | Table 2 p. 8 |
| Warrant | values differ by corpus | counted link | C13-R2 arxiv:2304.08953 (Kumar and Sarmento) | Tables 2-4 'Real' |
| Warrant | proxy up, unmeasured quality down (symbolic) | counted link | C13-R3 arxiv:2511.17879 (Wu et al. 2026, direct) | Table 1 p. 15 |
| Warrant | uncertainty changes interpretation | counted link | C13-R4 arxiv:2108.13264 (Agarwal); doi:10.1007/s10994-023-06309-w (Yin, direct) | Sec 1; pp. 1807-1808 |
| Qualifiers | small pools limit pressure; large imperfectly scored pools exploitable | counterargument entry | C13-R3 contrary arxiv:2401.01879 (Beirami, qualifier); arxiv:2503.21878 (Huang et al. 2025 best-of-N) | Eq. 4; Fig. 1 |
| Qualifiers | missingness evidence non-music | reason wording | C13-R4 revised_text and missingness_gap | lit/C13.json |
| Counterargument | MAD tau 0.62, p 0.07, seven audio systems | counted link (same-work counterevidence) | C13-R1 arxiv:2503.16669 counterevidence field | Table 2 |
| Counterargument | NotaGen proxy optimisation raised preferred musicality | counterargument entry | C13-R3 contrary doi:10.24963/ijcai.2025/1134 | Sec. 4.2, Fig. 3 |
| Response | moderate pressure, no significance test | counterargument entry | NotaGen limitations (round 3) | Sec. 4.2, Table 2 |
| Experiments | X7: objectives nearly uncorrelated; composite matched random ranking (0.68 vs 0.70) | experiment result | experiments.md X7 | correlations line; post hoc references; interpretation |
| Edges | C14: X7 gives no evidence the composite discards trade-offs | experiment result | experiments.md X7 interpretation | replaces "X7 found weak trade-offs" |

Shortened in the node: "X1-X5 do not bear on C13" to "X1-X5: none." (T021, FR-006). Removed: "39 of 110 metrics
reported" (length), "Revision-3 merges await re-review" (stale), the Skalse qualifier (overstated; Skalse stays a
qualifier entry in the C13-R3 contrary list), "Listener agreement is directional and style-bound" (now carried by the
counterargument response).

## Red-team revision (2026-12-03, redteam-C13 RP-150; supersedes the rows above where they differ)

Node: 272 words by `wc -w` on the whole file, 256 without heading and Check line (limit 275). Red-team verdicts:
R1 concede, R2 stands, R3 narrow, R4 stands; claim narrow. RP-150 merges (5 links, 10 contrary; `merged_from`
redteam-RP-150, revision 3) await re-review; the node cites them only as qualifier or counterargument, except
Radzikowski and Modrzejewski 2026 in the R4 warrant (direct symbolic, awaiting re-review). Lerch et al. and Yang and
Lerch dropped from the R1 warrant (now indirect).

| field | statement | source type | source id | locator |
|---|---|---|---|---|
| Claim | construct capture checked per metric; system-level agreement does not license judging pieces | revised claim | lit/C13.json `revised_claim` (red team proposed_claim_wording) | - |
| Warrant | no metric shown to stand for quality | counted link | C13-R1 arxiv:1511.01844 (Theis); arxiv:2503.16669 (Huang 2025) | R1 links |
| Warrant | values differ by genre and corpus | counted link | C13-R2 arxiv:2008.01951 (MusPy); arxiv:2304.08953 (Kumar and Sarmento) | R2 links |
| Warrant | hard optimisation lowers what the proxy misses | counted link | C13-R3 arxiv:2210.10760 (Gao); arxiv:2511.17879 (Wu 2026, direct) | R3 links |
| Warrant | uncertainty and sample size change comparisons | counted link / merge | C13-R4 doi:10.1007/s10994-023-06309-w (Yin); arxiv:2610.34477 (Radzikowski, awaiting re-review) | Table 1; Sec. 4.1 |
| Qualifiers | construct capture untested beyond X6 | reason wording / experiment | C13-R1 revised_text (conceded); experiments.md X6 | - |
| Qualifiers | encoding shifts embedding metrics, unshown for hand-crafted | merge / reason wording | C13-R2 arxiv:2412.07948 (FMD Table 1); revised_text | Table 1 |
| Qualifiers | moderate KL-anchored pressure usually helped | contrary merges | C13-R3 arxiv:2504.16839 (SMART); arxiv:2506.14723 (ReaLchords) | R3 contrary |
| Qualifiers | ten-candidate selection within about 1.4 nats | qualifier entry / inference | C13-R3 contrary Beirami et al.; log 10 - 0.9 | Theorem 1 |
| Qualifiers | seed variation about 1-2%; only small gaps flip | contrary merge | C13-R4 arxiv:2606.20536 (Dufour) | Abstract; Sec. 4 |
| Qualifiers | missingness evidence non-music | reason wording | C13-R4 revised_text; missingness_gap | - |
| Counterargument | distribution metrics ranked systems as listeners did | contrary merges | C13-R1 arxiv:2511.07268 (Lehmkuhl); arxiv:2506.19085 (Grotschla); arxiv:2603.22677 (MuQ-Eval) | red team strongest_counterargument |
| Response | conceded for system ranking; per-piece agreement only for audio evaluators; no symbolic per-piece validation | contrary merges / gap | MuQ-Eval utterance SRCC 0.838; arxiv:2311.01616 (Gui, per-song FAD); lit/C13.json `gaps` | - |
| Experiments | X6, X7 (0.68 vs 0.70), X1-X5 none | experiment result | experiments.md X6, X7, X1-X5 | unchanged |
| Edges | C05, C06, C14, C19 | unchanged | rows above | unchanged |

## Round 4 revision (2026-12-03, review-round4-C13; supersedes the rows above where they differ)

Node: 278 words by `wc -w` on the whole file, 262 for the six fields (limit 275). Counts after the round-4 fixes
(counted once re-reviewed): R1 6/1, R2 7/5 (Gui reworded), R3 5/2, R4 9/3 (Radzikowski corrected; Dufour moved from
contrary into links). The ten-candidate premise is withdrawn: src/evolution ships evolution.cpp, local_refinement.cpp
(hill climbing, beam, annealing, Pareto), diversity_search.cpp, campaign.cpp and staged_campaign.cpp, and MG-622
melody_guards.cpp cites the docs/lab/mcp-trial.md evolve_search gaming case (read 2026-12-03).

| field | statement | source type | source id | locator |
|---|---|---|---|---|
| Warrant | uncertainty changes comparisons | counted link | C13-R4 arxiv:2108.13264 (Agarwal); doi:10.1007/s10994-023-06309-w (Yin) | Radzikowski removed until re-review |
| Qualifiers | construct capture checked only in X6 | experiment | experiments.md X6 | - |
| Qualifiers | several music studies report listener gains | contrary entries | C13-R3 arxiv:2504.16839 (SMART); arxiv:2506.14723 (ReaLchords, reward > distillation alone) | Sec. 4.3; Sec. 5.1 |
| Qualifiers | one ranking of ten moves at most about 1.4 nats; evolutionary search iterates selection | qualifier entry / repository | C13-R3 contrary arxiv:2401.01879 (Beirami); src/evolution; docs/lab/mcp-trial.md | ln 10 - 0.9 = 1.4026 |
| Qualifiers | gaps of a few percent can be seed artefacts | link (moved, pending re-review) | C13-R4 arxiv:2606.20536 (Dufour) | Sec. 4.1 (per-seed means span about 5%) |
| Counterargument | distribution metrics ranked systems as listeners did; learned evaluator per clip | contrary entries | C13-R1 arxiv:2511.07268 (FMD exact, KLD/OA close); arxiv:2506.19085 (every FAD variant, 7,800 preferences); arxiv:2603.22677 (MuQ-Eval, learned per-sample) | Table 1; Fig. 5; Sec. 5 |
| Response | conceded for system ranking; no symbolic per-piece validation was found | claim-level | lit/C13.json `counterargument`, `redteam_response` CL-02, CL-04 | - |
| Edges | C14 wording shortened (X7: no sign of discarded trade-offs) | unchanged meaning | experiments.md X7 | - |

## Code alignment (2026-12-03, paper-code-mismatches)

| Field | Statement | Source |
|---|---|---|
| Qualifiers | MG-622 guards cover MCP evolve tools only; CLI campaign unguarded | lit/C13.json gaps and C13-R3 argument_note (code alignment 2026-12-03; src/evolution/campaign.cpp:160-164; MG-622 gated 2026-12-03, pass at origin/main a3408665) |

## Round 5 (review-round5-C13, 2026-12-03)

Node words: 268 in the six fields including bold labels (heading and Check line excluded; the convention of review-round5-C13 node_review); 267 before.

| Field | Statement | Source | Locator |
|---|---|---|---|
| Counterargument | distribution metrics ranked systems roughly as listener panels did | contrary entries | C13-R1 arxiv:2511.07268 (FMD by a narrow margin, App. C Table 4 176.38 reverses it; KLD and OA one swap each); arxiv:2506.19085 (correlated in the expected direction; VGGish/EnCodec about -0.3 to -0.5, CLAP-MA about -0.85) | Table 1, Table 4; Fig. 5 |
| Warrant | uncertainty changes comparisons | counted link | C13-R4 Radzikowski accepted (review-round5-C13), '(pending re-review)' dropped from the R4 argument_note; warrant still cites Agarwal and Yin | Table 1 |
| Qualifiers | MG-622 guards cover MCP evolve tools only; CLI campaign unguarded | repository | src/mcp/evolution_tools.cpp; src/evolution/campaign.cpp:160-164; MG-622 pass (gate 20261203T181655Z) | origin/main |
| Check | review-round5-C13 fixes applied (pending lead) | outside word count | lit/C13.json round5_review_response | - |

## FR-002 joining clause (2026-12-03, RP-002)

Node words: 275 by node_words.py (RP-002 rule); 269 before.

| Field | Statement | Source | Locator |
|---|---|---|---|
| Warrant | Jointly, R1 bars reading quality; R2-R4 make values conditional, hence diagnostic. | lit/C13.json revised_claim; C13-R1..R4 revised_text and argument_note | R1 'none has been shown to stand for overall quality'; R2 matched reference; R3 'exploitation is a risk that grows with optimisation pressure'; R4 'gaps of a few percent can be seed artefacts' |
