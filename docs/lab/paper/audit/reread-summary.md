# RP-176 re-read audit: summary

Pin: commit bedb6b5bd4a3, evidence-register sha256 5705f398de0f, 373 counted links (2026-12-04).
Every counted link was re-read in full from its cached, hash-verified file by one reader per claim (20 readers),
against its link record and every manuscript sentence that cites it. Contract: specs/rp-176-reread-audit/.

## Per-claim results

| Claim | links | ok | minor | major | hash_failed | changes_counted | manuscript_non_ok |
|---|---:|---:|---:|---:|---:|---:|---:|
| C01 | 17 | 9 | 6 | 2 | 0 | 0 | 4 |
| C02 | 18 | 10 | 8 | 0 | 0 | 0 | 3 |
| C03 | 21 | 19 | 2 | 0 | 0 | 0 | 0 |
| C04 | 22 | 15 | 6 | 1 | 0 | 0 | 2 |
| C05 | 16 | 12 | 3 | 1 | 0 | 1 | 1 |
| C06 | 21 | 15 | 6 | 0 | 0 | 0 | 6 |
| C07 | 16 | 9 | 6 | 1 | 0 | 0 | 3 |
| C08 | 15 | 0 | 14 | 1 | 0 | 0 | 0 |
| C09 | 15 | 6 | 9 | 0 | 0 | 0 | 0 |
| C10 | 24 | 20 | 4 | 0 | 0 | 0 | 1 |
| C11 | 15 | 4 | 11 | 0 | 0 | 0 | 1 |
| C12 | 29 | 20 | 9 | 0 | 0 | 0 | 2 |
| C13 | 27 | 15 | 11 | 1 | 0 | 0 | 1 |
| C14 | 15 | 11 | 4 | 0 | 0 | 0 | 0 |
| C15 | 15 | 1 | 14 | 0 | 0 | 0 | 0 |
| C16 | 18 | 5 | 13 | 0 | 0 | 0 | 0 |
| C17 | 17 | 7 | 10 | 0 | 0 | 0 | 1 |
| C18 | 17 | 11 | 6 | 0 | 0 | 0 | 0 |
| C19 | 17 | 11 | 6 | 0 | 0 | 0 | 0 |
| C20 | 18 | 7 | 10 | 1 | 0 | 0 | 2 |
| **Total** | **373** | **207** | **158** | **8** | **0** | **1** | **27** |

Coverage check: `reread_audit.py check --complete` -> covered=373/373 missing=0 duplicated=0 extra=0 files=20/20.

## Hash failures

None: all 373 cached files matched the manifest sha256 (no re-fetch needed; T025 not run).

## Link-record fixes (T028)

| Claim | applied | adapted | obsolete | declined | log |
|---|---:|---:|---:|---:|---|
| C01 | 5 | 1 | 0 | 5 | audit/fixes-C01.md |
| C02 | 8 | 0 | 0 | 3 | audit/fixes-C02.md |
| C03 | 2 | 0 | 0 | 0 | audit/fixes-C03.md |
| C04 | 9 | 0 | 0 | 2 | audit/fixes-C04.md |
| C05 | 3 | 0 | 0 | 2 | audit/fixes-C05.md |
| C06 | 4 | 0 | 0 | 6 | audit/fixes-C06.md |
| C07 | 9 | 0 | 0 | 3 | audit/fixes-C07.md |
| C08 | 20 | 0 | 0 | 0 | audit/fixes-C08.md |
| C09 | 11 | 0 | 0 | 0 | audit/fixes-C09.md |
| C10 | 3 | 0 | 0 | 1 | audit/fixes-C10.md |
| C11 | 14 | 0 | 0 | 2 | audit/fixes-C11.md |
| C12 | 11 | 0 | 0 | 2 | audit/fixes-C12.md |
| C13 | 17 | 0 | 0 | 0 | audit/fixes-C13.md |
| C14 | 4 | 0 | 0 | 0 | audit/fixes-C14.md |
| C15 | 17 | 0 | 0 | 0 | audit/fixes-C15.md |
| C16 | 17 | 0 | 0 | 1 | audit/fixes-C16.md |
| C17 | 9 | 0 | 0 | 3 | audit/fixes-C17.md |
| C18 | 8 | 0 | 0 | 0 | audit/fixes-C18.md |
| C19 | 9 | 0 | 0 | 0 | audit/fixes-C19.md |
| C20 | 16 | 0 | 0 | 3 | audit/fixes-C20.md |
| **Total** | **196** | **1** | **0** | **33** | |

"declined" here means a manuscript-field defect that the fixer passed to the lead (applied in T029 below), or a
manuscript false match with no fix; no record fix was declined on substance. Adapted: C01 MuseCoco locator (Table 12 is
wholly on p.16). Beyond the audit, fixers set an explicit boolean `music_domain` on every link (rule 5 of the fixer brief)
and named the version actually read. Lead consistency fixes: C07-R3 SeraEdit locator (uncached validator report not read),
C15-R2 Richards limitations (examples transcribed by the author, not by ear).

## Manuscript changes (T029)

Merged by manuscript line; where two claims flagged one sentence the stricter fix won (line 937: C02 over C17, because
S. Dai 2022 reports the melodic tonic at phrase ends and neither cadential harmony nor long notes; line 957: the C11 and
C12 fixes for Kapoor et al. merged into one sentence). Line numbers are at the pin. Each change is logged in the
`wording_log` of every claim record that cites the work.

Sentences changed at lines: 71, 102, 111, 123, 132, 592, 932, 933, 937, 956, 957, 958, 975, 1015, 1026, 1047, 1078, 1101, 1129, 1928 (123 and 1078 are one repeated sentence).
Reference entries changed: 761 Biderman et al. (author order, v3 read), 767 S. Dai et al. 2020 (CSMC-MuMe 2020),
771 Ding (given name Zhengyang), 829 FIGARO (ICLR 2023 title), 830 Samuel and Mietchen (arXiv:2308.07333).

Most consequential: lines 123/1078 (Khatua et al. 2026 reports two agents splitting work below one agent for every
model, not conditional gains); line 1928 (Agarwal et al. 2021 is about interval estimates, not missing values); lines
71/102/1026 (StruSpec admits a validated bounded Strudel subset, not a typed language with MIDI output); line 957
(Kapoor et al. do not test whether a model bounds its own cost).

## Round-14 review (T030)

One defect changed a counted verdict: C05-R2 arxiv:2510.12487 (Diff-XYZ). Independent review
(lit/review-round14-C05.json): verdict partial, finding accurate, indirect: the revised R2 no longer contains the clause
the link was counted for, and the paper has no whole-file baseline, misplaced-edit measure or task resolution. Uncounted;
C05-R2 goes from 4 countable / 2 direct to 3 / 2. The manuscript does not cite Diff-XYZ, so no sentence changes.

## Counted totals (T031-T032)

| | before | after |
|---|---:|---:|
| counted links | 373 | 372 |
| unique works with a counted link | 299 | 298 |
| counted links hash-verified | 373 | 372 |

`integrate.py` and `build_sources.py --offline` ran without error (0 network requests). Directness: C13-R4 Yin et al.
changed from direct to indirect.

## Handed to RP-177 (engineering opportunities, not acted on here)

- Per-field adherence report after each compile (C01; sources: {'work_key': 'arxiv:2306.00110', 'locator': 'App. B.4, Table 13 (PDF p.16)'}, {'work_key': 'doi:10.48550/arxiv.2609.23665', 'locator': 'App. D.1, Table 23 (PDF p.25)'})
- Brief-to-plan fidelity check with exposed sub-translations (C01; sources: {'work_key': 'doi:10.1007/978-3-031-37703-7_18', 'locator': 'Table 1 and interactive results (PDF pp.9-10, printed pp.391-392)'}, {'work_key': 'arxiv:2605.13431', 'locator': 'Plan Quality Ablation and Table 4 (PDF pp.6-7)'})
- Abstain with a trace instead of delivering unchecked output (C01; sources: {'work_key': 'doi:10.48550/arxiv.2607.11334', 'locator': 'Sec 5.1 (PDF p.6); App. B, Table 6 (PDF p.10)'})
- Localized, preservation-aware counterexamples in MGL repair turns (C02; sources: {'work_key': 'doi:10.31224/7995', 'locator': 'Sec 3.5 (PDF p.6); Sec 6.2 (PDF p.11)'})
- Phrase-end marking diagnostic for rendered sections (C02; sources: {'work_key': 'arxiv:2010.07518', 'locator': 'Sec 5, Figs 6-7 (PDF pp.6-7)'}, {'work_key': 'doi:10.5281/zenodo.4245421', 'locator': 'Sec 5.2 MTC rules (PDF p.5)'})
- Named motif-development operations in plans (C02; sources: {'work_key': 'doi:10.1007/978-3-031-90167-6_1', 'locator': 'Sec 2.3, Table 1 (PDF pp.6-7)'}, {'work_key': 'doi:10.1109/tmm.2022.3161851', 'locator': 'Sec VIII-C (PDF p.9)'})
- Hard versus soft rule report per engine strategy (C03; sources: {'work_key': 'doi:10.1016/j.eswa.2013.05.071', 'locator': 'Sec 3, Eq 1 and Table 1 (PDF pp.7-8)'}, {'work_key': 'thesis:anders2007-strasheela', 'locator': "Sec 11.2 'Integrating Soft Constraints' (printed p.205)"})
- Adherence report by number of simultaneous constraints (C03; sources: {'work_key': 'doi:10.48550/arxiv.2609.23665', 'locator': 'App. D.20, Table 52 (PDF p.35)'}, {'work_key': 'arxiv:2608.12426', 'locator': 'Abstract; Fig. 1 (PDF p.6)'})
- Seed spread with every engine comparison (C03; sources: {'work_key': 'arxiv:2606.20536', 'locator': 'Sec 4.4 (PDF p.8)'}, {'work_key': 'arxiv:2103.03098', 'locator': 'Sec 1 recommendations (PDF p.2)'})
- Declare per-role track and bar scopes before parallel role edits (C04; sources: {'work_key': 'arxiv:2601.13295', 'locator': 'Sec 5, Fig. 5b (PDF p.8-9)'}, {'work_key': 'arxiv:2610.07261', 'locator': 'Sec 6.1, Table 2 (PDF p.6)'})
- Harness-checked interface commitments between roles (C04; sources: {'work_key': 'arxiv:2610.06481', 'locator': 'Sec 4.3, Sec 5.1 (PDF p.7)'})
- Gate critic feedback on a deterministic verifier (C04; sources: {'work_key': 'arxiv:2402.08115', 'locator': 'Sec 5, Table 1 (PDF p.7)'}, {'work_key': 'arxiv:2306.09896', 'locator': 'Sec 4.2, Fig. 5 (PDF p.7-8)'})
- Measure-then-claim rule for diagnosis and completion claims (C05; sources: {'work_key': 'arxiv:2611.10063', 'locator': 'F1 and single-variable ablation (PDF p.6-7)'})
- Typed, localized counterexamples in MGL repair feedback with preservation check (C05; sources: {'work_key': 'doi:10.31224/7995', 'locator': 'Sec 6.2 RQ2 (PDF p.11); repair loop step (3) (PDF p.6)'})
- Replay to a localized trace node instead of full reruns (C05; sources: {'work_key': 'arxiv:2608.25920', 'locator': 'Sec 5.4 RQ3, Table 4 (PDF p.6)'})
- Preservation re-check before accepting any revision (C06; sources: {'work_key': 'doi:10.31224/7995', 'locator': 'Sec 3.5 (PDF p.6); Sec 6.2 E9 (PDF p.12)'})
- Typed, localized violation feedback in plan repair turns (C06; sources: {'work_key': 'doi:10.31224/7995', 'locator': 'Sec 3.5 (PDF p.6); Sec 6.2 RQ2 (PDF p.11)'}, {'work_key': 'arxiv:2304.05128', 'locator': 'Sec 5.1, Table 2 (PDF p.9)'})
- Round cap with keep-best and a fresh-sample fallback (C06; sources: {'work_key': 'doi:10.18653/2026.emnlp-main.2337', 'locator': 'Sec 4.1; Fig. 7 (PDF p.15)'}, {'work_key': 'doi:10.1038/s41598-025-27846-5', 'locator': 'RQ3 fresh starts (PDF p.7)'})
- Measure false refusals of the whole-head stale check (C07; sources: {'work_key': 'doi:10.1016/j.softx.2026.103158', 'locator': 'R1 manuscript Sec 3.1 table (erroneous editing refusal 34/110)'}, {'work_key': 'doi:10.1145/319566.319567', 'locator': 'Sec 3.1 p.218 (validation on read/write sets)'})
- Refusal reason codes classified by stage (C07; sources: {'work_key': 'doi:10.1016/j.softx.2026.103158', 'locator': 'R1 manuscript Sec 4 (rejections classified by stage)'})
- Hierarchical lock with intention marks for section notes (C07; sources: {'work_key': 'url:cs.purdue.edu/homes/bb/cs542-20spr/readings/cc/granularity-locks.pdf', 'locator': 'pp.366-367 (implicit locking of descendants, intention modes)'})
- MIDI roundtrip report that separates onsets and pitches from durations, metre and tempo level (C08; sources: {'work_key': 'doi:10.48550/arxiv.2410.00210', 'locator': 'Table 5 and footnote 3 (PDF p.5)'}, {'work_key': 'url:colinraffel.com/publications/ismir2016extracting.pdf', 'locator': 'Sec 2.3 (PDF p.3); Sec 4.2 (PDF p.6)'})
- Do not write default key or tempo meta events the song does not define (C08; sources: {'work_key': 'url:colinraffel.com/publications/ismir2016extracting.pdf', 'locator': 'Sec 2.4 (PDF p.3), Table 1 (PDF p.5)'}, {'work_key': 'arxiv:2008.01951', 'locator': 'Sec 4 (PDF p.4)'})
- Per-category canonical diff counts (desynchronised onsets vs changed attributes) (C08; sources: {'work_key': 'doi:10.1145/3273024.3273027', 'locator': 'Sec 4, Table 1 (PDF p.4)'}, {'work_key': 'doi:10.5281/zenodo.1418160', 'locator': 'Sec 3.3, Table 1 (PDF p.5)'})
- Crash-point enumeration test for workspace commits (C09; sources: {'work_key': 'doi:10.1145/2517349.2522726', 'locator': 'Sec 6.1, Table 1 (PDF p.12); Sec 7.2, Table 3 (PDF p.13)'})
- Alternative versions as command lists over a frozen base (C09; sources: {'work_key': 'doi:10.1145/568513.568515', 'locator': 'Sec 5, pp.222-223, Fig. 11 (PDF pp.29-30)'}, {'work_key': 'doi:10.1145/3635636.3656195', 'locator': 'Sec 4.3.1 and 4.4.2 (PDF p.4)'})
- Machine-readable table descriptor inside the portable archive (C09; sources: {'work_key': 'doi:10.3233/ds-210053', 'locator': 'Sec 1 (PDF p.3); Sec 2.2.2 (PDF p.6)'}, {'work_key': 'doi:10.17615/fhkk-dv90', 'locator': '.xml rating results (PDF pp.133-134)'})
- Tool-time destination allowlist with strict host matching and redirect refusal (C10; sources: {'work_key': 'doi:10.1109/eit68936.2026.11670372', 'locator': 'Sec 6.6, Tables 6-7 (PDF p.10); Sec 7.2 (PDF p.11)'}, {'work_key': 'arxiv:2504.11703', 'locator': 'Sec 2.2 (PDF p.3)'})
- Route requests that carry user free text to the local model first (C10; sources: {'work_key': 'arxiv:2604.12064', 'locator': 'Sec 7.2, Tables 5-6 (PDF p.8); Sec 7.9, Table 11 (PDF pp.11-12)'}, {'work_key': 'doi:10.18653/v1/2025.naacl-long.173', 'locator': 'Sec 6.2, Table 4 (PDF p.7)'})
- Fix each role's tool set before untrusted tool results are read (C10; sources: {'work_key': 'doi:10.52202/079017-2636', 'locator': 'Sec 4 and Fig. 9 (PDF pp.8-9); Table 5 (PDF p.20)'}, {'work_key': 'arxiv:2503.18813', 'locator': 'Sec 5.2 (PDF p.8)'})
- Multi-prompt variants per cell in matched provider runs (C11; sources: {'work_key': 'arxiv:2405.14782', 'locator': 'Sec 3.1, Table 1 (PDF p.5)'}, {'work_key': 'arxiv:2211.09110', 'locator': 'Sec 1.2 finding 22 (PDF p.9)'})
- Record the provider-native effort parameter and served model per call (C11; sources: {'work_key': 'arxiv:2510.11977', 'locator': 'App. A3 hurdles 2, 8-9 (PDF p.20-21)'}, {'work_key': 'arxiv:2410.20247', 'locator': 'Sec 5, Table 1 (PDF p.8-9)'})
- Typed failure categories with first-attempt and completion rates (C11; sources: {'work_key': 'arxiv:2610.33949', 'locator': 'Sec 4.1, Table 2 (PDF p.9-10)'})
- Report the cap-truncation rate per model and task (C12; sources: {'work_key': 'arxiv:2503.04697', 'locator': 'App. A.2 (p. 16), hard-violation rates'}, {'work_key': 'arxiv:2609.38699', 'locator': 'Abstract and Fig. 1 (p. 1)'})
- Host-side growth cap on retained tool returns before each provider call (C12; sources: {'work_key': 'arxiv:2609.28585', 'locator': 'Abstract and Sec 7.1 (pp. 1, 10)'})
- Verify completion against workspace state, not the model's claim (C12; sources: {'work_key': 'arxiv:2606.09863', 'locator': 'Abstract and Sec 1 (p. 1)'}, {'work_key': 'arxiv:2308.03688', 'locator': 'Sec 2 finish reasons (pp. 3-4)'})
- Report metric comparisons with sample budget and seed intervals (C13; sources: {'work_key': 'arxiv:2610.34477', 'locator': 'Abstract; Table 1 (p. 4)'}, {'work_key': 'arxiv:2606.20536', 'locator': 'Sec. 4.4 (p. 8); Advice for Practitioners (p. 10)'})
- Corpus-matched reference bands per genre preset (C13; sources: {'work_key': 'arxiv:2304.08953', 'locator': 'Sec. 5.2, Tables 2-4 Real column (p. 5)'}, {'work_key': 'arxiv:2412.07948', 'locator': 'Table 2 (p. 4)'})
- Diversity guard on metric-driven selection (C13; sources: {'work_key': 'arxiv:2511.17879', 'locator': 'Tables 1-2 (p. 15); Fig. 1 (p. 2)'})
- Explicit failure policy for unknown objective values in candidate ranking (C14; sources: {'work_key': 'arxiv:1403.5607', 'locator': 'Sec 4.2-4.3, Fig. 2 (PDF pp.9-11)'}, {'work_key': 'doi:10.2514/6.2024-4401', 'locator': 'Sec III (PDF pp.7-8), Table 4 (PDF p.11)'})
- Per-pair objective conflict report before Pareto filtering (C14; sources: {'work_key': 'arxiv:1611.02796', 'locator': 'Sec 5.1, Fig. 2 (PDF pp.6-7)'}, {'work_key': 'doi:10.52202/075280-2106', 'locator': 'Sec 5, Fig. 3 (PDF p.9)'})
- One-elite-per-cell archive over musical descriptors (C14; sources: {'work_key': 'arxiv:1504.04909', 'locator': 'Sec 3 (PDF p.3)'}, {'work_key': 'doi:10.3389/frobt.2021.639173', 'locator': 'Sec III-A, Figs 7-8 (PDF pp.8-10)'})
- Chord-tone ratio judged against a human reference band, not maximised (C15; sources: {'work_key': 'doi:10.1109/access.2021.3065831', 'locator': 'Sec V-A-2, Table 2 (PDF p.6)'}, {'work_key': 'doi:10.1080/09298215.2021.1873392', 'locator': 'Sec 5.2, Table 1 (arXiv v3 p.18)'})
- Score-computed part-crossing and inter-part pitch-distance metrics (C15; sources: {'work_key': 'doi:10.1525/mp.2021.38.5.473', 'locator': 'Appendix C, Average Interval and Crossing Proportion (PDF p.65-67)'})
- Theme recurrence measured on tagged themes (C15; sources: {'work_key': 'doi:10.1109/tmm.2022.3161851', 'locator': 'Sec VII-A/B, Table II theme inconsistency (PDF p.7-8)'})
- Tempo-conditioned swing and downbeat-delay reference ranges (C16; sources: {'work_key': 'doi:10.1038/s42005-022-00995-z', 'locator': 'Figs. 1-2 and text, p.3'})
- Cross-part metrics with a shuffled-pairing baseline (C16; sources: {'work_key': 'arxiv:2407.10462', 'locator': 'Sec 5.1 CA definition p.23; Table 6 p.24'}, {'work_key': 'doi:10.1145/3394171.3413721', 'locator': 'Sec 4.4.2 p.6; Table 5 p.8'})
- Explicit velocity and microtiming offset layer (C16; sources: {'work_key': 'arxiv:1905.06118', 'locator': 'Sec 3.3 and Fig. 2, p.4; Sec 6.2, p.7'})
- Optional style-relative section-boundary cadence check (C17; sources: {'work_key': 'arxiv:2010.07518', 'locator': 'Sec 5 (PDF p.6)'}, {'work_key': 'doi:10.30535/mto.17.1.8', 'locator': 'para 3.4 (PDF p.5)'})
- Bounded recurrence target with a late-song predictability guard (C17; sources: {'work_key': 'arxiv:2010.07518', 'locator': 'Sec 4.1, Fig. 1 (PDF p.5)'}, {'work_key': 'arxiv:2209.00182', 'locator': 'Sec 4.1.3, Figs 7 and 11 (PDF pp.5-6)'})
- Bar-level re-ranking of candidates toward a tension curve (C17; sources: {'work_key': 'arxiv:2511.19342', 'locator': 'Sec 3.3 bar-level re-ranking (PDF p.7); Table 1 (PDF p.8)'})
- Album timbre-consistency metric against a same-artist baseline (C18; sources: {'work_key': 'ismir:2005-mandel', 'locator': 'Sec 3.3, Table 3 (proceedings p. 598)'}, {'work_key': 'doi:10.5281/zenodo.849592', 'locator': 'Sec 4.1, Table 4 (PDF p.3)'})
- Order-coherence check with an empirical shuffle distribution (C18; sources: {'work_key': 'doi:10.1140/epjds/s13688-025-00531-3', 'locator': 'Sec 4.3-4.5, Eq. (9), Figs. 6-7 (pp. 15-18)'})
- Duplication screen that states its measured recall at fixed precision (C18; sources: {'work_key': 'arxiv:2509.16662', 'locator': 'Sec 6.3, Tables 3-4 (p. 48)'}, {'work_key': 'doi:10.1007/s42979-022-01220-y', 'locator': 'baseline section and Figs. 6-8 (pp. 9-13)'})
- Per-revision provenance diff between song revisions (C19; sources: {'work_key': 'doi:10.1002/cpe.3035', 'locator': 'Sec 3.1, Algorithm 1 PDIFF (PDF pp.8-13)'}, {'work_key': 'doi:10.1007/s10723-006-9055-3', 'locator': 'Sec 4.2.1, Use Case 1, Technical Requirement 1 (printed pp.9-10)'})
- Transformation-robustness fixtures for the similarity screen (C19; sources: {'work_key': 'arxiv:2107.09889', 'locator': 'Sec 2 plagiarism types (PDF p.3); Table 3 (PDF p.7)'})
- Keep a datasheet-style origin record for reference and licence labels (C19; sources: {'work_key': 'doi:10.1145/3458723', 'locator': 'Sec 3.3 and 3.6 (PDF pp.6-9)'}, {'work_key': 'doi:10.1038/s42256-024-00878-8', 'locator': 'Sec 2.3 Data Provenance Card; Sec 3.1, Table 2 (PDF pp.6-8)'})
- Checksum-validated loading of fixtures and reference data (C20; sources: {'work_key': 'doi:10.5281/zenodo.3527749', 'locator': 'Sec. 4.1-4.2 (printed pp.101-102)'})
- Strip embedded timestamps from exported artifacts (C20; sources: {'work_key': 'doi:10.1109/msr66628.2025.00115', 'locator': 'Abstract; Sec. VI-D RQ3 (PDF pp.8-9)'})
- Environment manifest in every run record (C20; sources: {'work_key': 'doi:10.1038/s41597-022-01143-6', 'locator': 'RQ3-RQ5 (pp.5-8)'}, {'work_key': 'doi:10.1007/s10664-021-09961-9', 'locator': 'Best Practices for the Reproducibility of Notebooks'})

60 distinct opportunities from 20 audit files.
