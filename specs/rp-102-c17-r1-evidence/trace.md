# Trace: RP-102 (C17-R1) changes

| target (work_key / field) | old | new | source |
|---|---|---|---|
| doi:10.5281/zenodo.1492519 / links | (absent) | merged: direct, revision 3, scout-music, music_domain, awaiting re-review; locator pages corrected | scout-music/C17-R1.json; verification in sk-c17/rp102-verify.json |
| doi:10.24963/ijcai.2025/1134 / contrary | (absent) | merged: revision 3, scout-contra, music_domain, awaiting re-review; finding corrected (92 = total participant pool; baselines not all flat); openalex W4414359717 added | scout-contra/C17.json; own reading Sec 4.1, 4.3, Fig. 4 |
| C17-R1 / argument_note | The Jazz Transformer measures that a locally trained generat... | rewritten (StructureNet, NotaGen pending re-review; phrase-scale caveat) | research D5; verified merges |
| C17-R1 / note | Revision 2: ... | Revision 3 sentence appended | RP-102 |
| doi:10.5281/zenodo.4245389 / directness | direct | indirect | claim-evidence-matrix.csv (independent-review-4) |
| doi:10.1109/tmm.2022.3161851 / directness | direct | indirect | claim-evidence-matrix.csv (independent-review-4) |
| doi:10.1109/taslp.2022.3178203 / directness | direct | indirect | claim-evidence-matrix.csv (independent-review-round2-a; partial, not counted) and review-round2-C01-C02-C03-C17.json |
| C17-R1 / no_direct_search | (absent) | one-line string added | research D6; search-log RP-102 |
| screening-C17.csv | - | 2 include rows (merges), 3 defer rows (TOMI, M6(GPT)3, Compose & Embellish), 4 exclude rows | RP-102 |
| search-log-C17.jsonl | - | 9 no-direct queries + 1 identity record tagged RP-102 | RP-102 |
| doi:10.5281/zenodo.4245389 / directness | indirect | direct | lead decision 1, review-round3-C17.json (C17 rule) |
| doi:10.1109/tmm.2022.3161851 / directness | indirect | direct | lead decision 1, review-round3-C17.json (C17 rule) |
| arxiv:2209.00182 / directness | indirect | direct | lead decision 1, review-round3-C17.json (C17 rule) |
| doi:10.1109/taslp.2022.3178203 / directness | indirect | direct (partial, not counted) | C17 rule applied consistently |
| doi:10.5281/zenodo.1492519 / entailment, limitations, review_status | pending | phrase-scale only (<= 16 crotchets), no test; reviewed, counted | review-round3-C17.json |
| doi:10.24963/ijcai.2025/1134 / bearing, finding, directness | "approach human-rated coherence" | 41.7 vs 50.0 vote share, no test, coherence not separate; direct | review-round3-C17.json |
| C17-R1 / no_direct_search | "no counted direct link" | what was not found; closure provisional (TOMI, M6(GPT)3) | review-round3-C17.json |
| C17-R1 / argument_note | "gap persists" at full-song spans; NotaGen near-human | Museformer structural prior; vote shares; no pending markers | review-round3-C17.json |
| C17 reason note | revision-3 text | round-3 sentence appended | review-round3-C17.json |
| arxiv:2506.23094 (TOMI) / contrary | - | merged (redteam-RP-154), verified: DataCite, ISMIR 2025 footer, sha256, Table 2/Sec 4.2 read | redteam-C17.json R1 |
| doi:10.18653/v1/2024.findings-acl.373 (ChatMusician) / contrary | - | merged, verified (Crossref, sha256, Table 5) | redteam-C17.json R1 |
| doi:10.18653/v1/2024.findings-emnlp.94 (Suri) / contrary | - | merged, verified (Crossref, sha256, Tables 4-5) | redteam-C17.json R1 |
| doi:10.18653/v1/2022.emnlp-main.815 (Deng) / link | - | merged, counted false (text analogue) | redteam-C17.json R1 evidence |
| Museformer, Music Transformer contrary / finding | summary | numbers; 10-15 s caveat | redteam-C17.json R1 overstated_links |
| C17-R1 all entries / directness, music_domain | partly unset | filled | redteam-C17.json directness_disputes |
| C17-R1 / revised_text, argument_note, redteam_response | round-3 text | red-team wording (narrow); 11 responses | redteam-C17.json R1 |
| reason note | round-3 text | red-team RP-154 sentence appended | redteam-C17.json |
