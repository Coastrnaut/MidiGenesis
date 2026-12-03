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
