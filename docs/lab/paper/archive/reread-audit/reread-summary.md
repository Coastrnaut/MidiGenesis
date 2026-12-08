# RP-176 re-read audit: summary

Pin: commit 541a5aa63529, evidence-register sha256 5705f398de0f, 373 counted links (2026-12-04).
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


## Manuscript changes: old and new text (T038)

- line 71 (C06-R1 doi:10.31224/7995; C06-R4 doi:10.31224/7995)
  - old: An LLM song plan expanded by non-neural engines (Poćwiardowski et al. 2025), LLM-written code in a typed music language rendered deterministically (Ding 2026; Kim et al. 2026) and stale-source refusal for LLM-proposed score edits (Gao 2026) all exist.
  - new: An LLM song plan expanded by non-neural engines (Poćwiardowski et al. 2025), LLM-written code in a live-coding music language rendered deterministically (Ding 2026; Kim et al. 2026) and stale-source refusal for LLM-proposed score edits (Gao 2026) all exist.
- line 102 (C06-R1 doi:10.31224/7995; C06-R4 doi:10.31224/7995)
  - old: A typed language between the model and the MIDI output is therefore not new, but there the program's expressions denote the notes.
  - new: A validated code language between the model and the rendered notes is therefore not new (StruSpec admits only a bounded, deterministic Strudel subset), but there the program's expressions denote the notes.
- line 111 (C01-R3 arxiv:2605.13431)
  - old: Text2Score's matched comparison favours its plan route mainly on validity and bar bookkeeping; direct LLM writing (ComposerX) was valid for half of the prompts, but on those it matched the requested key and time signature every time.
  - new: Text2Score's matched comparison favours its plan route mainly on validity, bar bookkeeping and instrument match (83.15% against 55.07% on valid files); direct LLM writing (ComposerX) was valid for half of the prompts, but on those it matched the requested key and time signature every time.
- line 123 and 1078 (C04-R4 arxiv:2601.13295)
  - old: At matched budgets or workloads, separate specialised agents gained only conditionally, with parity or loss in most comparisons (Khatua et al. 2026).
  - new: At the same workload, two coding agents that split the work between them succeeded less often than one agent doing all of it, for every model tested (Khatua et al. 2026).
- line 132 (C07-R1 doi:10.1016/j.softx.2026.103158)
  - old: Its R1 manuscript reports all 180 constructed invalid patches rejected, 3 of 20 valid controls also rejected, and 34 of 110 live-model tasks wrongly refused.
  - new: Its R1 manuscript reports all 180 constructed invalid patches rejected after one detector fix, 3 of 20 valid controls also rejected, and 34 of 110 live-model tasks wrongly refused.
- line 592 (C20-R3 doi:10.1145/3298689.3347058; C20-R3 arxiv:1707.05589)
  - old: Two earlier studies, run under their own protocols, delimit our hypotheses (Dacrema et al. 2019; Melis et al. 2018).
  - new: Two earlier studies in our repository, run under their own protocols, gave negative results, and negative findings delimit hypotheses (Dacrema et al. 2019; Melis et al. 2018).
- line 761 (C11-R1 arxiv:2405.14782)
  - old: Leo Gao, Jonathan Tow, Baber Abbasi, et al. (2024). Lessons from the Trenches on Reproducible Evaluation of Language Models. arXiv preprint. arXiv:2405.14782.
  - new: Baber Abbasi, Jessica Zosa Forde, Leo Gao, et al. (2024). Lessons from the Trenches on Reproducible Evaluation of Language Models. arXiv preprint (v3, 31 May 2026, read). arXiv:2405.14782.
- line 767 (C17-R2 arxiv:2010.07518)
  - old: Harmony in Popular Music. arXiv preprint. arXiv:2010.07518. **Preprint.**
  - new: Harmony in Popular Music. Proceedings of the 2020 Joint Conference on AI Music Creativity (CSMC-MuMe 2020). arXiv:2010.07518 (author's version read).
- line 771 (C05-R3 doi:10.31224/7995)
  - old: - Ding (2026). Executable but Wrong:
  - new: - Zhengyang Ding (2026). Executable but Wrong:
- line 829 (C01-R1 arxiv:2201.10936; C16-R1 arxiv:2201.10936)
  - old: FIGARO: Generating Symbolic Music with Fine-Grained Artistic Control.
  - new: FIGARO: Controllable Music Generation using Expert and Learned Features.
- line 830 (C20-R1 doi:10.1093/gigascience/giad113)
  - old: doi:10.1093/gigascience/giad113; arXiv:2209.04308.
  - new: doi:10.1093/gigascience/giad113; arXiv:2308.07333.
- line 932 (C02-R1 doi:10.1109/icassp43922.2022.9747802)
  - old: In trained symbolic generators, hierarchical or cascaded generation conditioned on a whole-song form layer is associated with better whole-song structure than flat generation; form labels alone, given to a flat generator, did not produce it (Wang et al. 2024; Zou et al. 2022).
  - new: In trained symbolic generators, hierarchical or cascaded generation conditioned on a whole-song structure layer (a form or a bar-relation graph) is associated with better whole-song structure than flat generation (Wang et al. 2024; Zou et al. 2022); form labels alone, given to a flat generator, did not produce it (Wang et al. 2024).
- line 933 (C02-R1 doi:10.1109/icassp43922.2022.9747802)
  - old: The support is not uniform: in Zou et al. (2022), a generator conditioned on an explicit structure graph (PopMNet) was rated slightly below an unconditioned baseline on structure, so an explicit structure layer is not sufficient by itself.
  - new: The support is not uniform: in Zou et al. (2022), a generator conditioned on its own generated structure graph (PopMNet) was rated slightly below an unconditioned baseline on structure (2.31 against 2.41; no test reported) and slightly above it with a real-song graph (2.54), so an explicit structure layer is not shown to be sufficient by itself.
- line 937 (C02-R3 arxiv:2209.00182; C17-R1 arxiv:2209.00182)
  - old: In real pop songs, phrase and section boundaries are marked by cadential harmony and long notes (S. Dai et al. 2020; S. Dai et al. 2022).
  - new: In real pop songs, phrase and section boundaries are marked by cadential harmony and long notes (S. Dai et al. 2020), and the melodic tonic is more frequent at phrase ends than elsewhere (S. Dai et al. 2022).
- line 956 (C10-R3 doi:10.1145/3605764.3623985)
  - old: Default-deny destinations block exfiltration paths that LLM-integrated applications otherwise expose, provided the allowed hosts do not relay or redirect (Greshake et al. 2023).
  - new: Default-deny destinations block exfiltration paths that LLM-integrated applications otherwise expose (Greshake et al. 2023), provided the allowed hosts do not relay or redirect.
- line 957 (C11-R3 arxiv:2407.01502; C12-R1 arxiv:2407.01502)
  - old: LLM call costs are not reliably bounded by the model itself, so the caller must cap spend before dispatch (Kapoor et al. 2025).
  - new: Agent designs that retry or sample repeatedly can raise LLM call costs without a natural bound, agent costs can differ by almost two orders of magnitude at similar accuracy and are rarely reported, and evaluations should control cost (Kapoor et al. 2025); so the caller caps spend before dispatch.
- line 958 (C12-R3 doi:10.1145/2080.357392)
  - old: After an uncertain failure the caller cannot know whether a remote call executed, so refusing automatic resend avoids silent duplicate execution (Birrell and Nelson 1984).
  - new: After an uncertain failure the caller cannot know whether a remote call executed (Birrell and Nelson 1984), so refusing automatic resend avoids silent duplicate execution.
- line 975 (C07-R3 url:cs.purdue.edu/homes/bb/cs542-20spr/readings/cc/granularity-locks.pdf)
  - old: Locks on hierarchical units, such as a track over its notes, keep other actors from modifying the locked unit, and lock granularity sets the trade-off between protection and permitted edits (Gray et al. 1976).
  - new: Locks on hierarchical units, such as a track over its notes, keep other actors from modifying the locked unit, and lock granularity trades concurrency against locking overhead (Gray et al. 1976); by analogy, a coarser lock also refuses more permitted edits.
- line 1015 (C01-R1 doi:10.48550/arxiv.2609.23665; C01-R4 doi:10.48550/arxiv.2609.23665)
  - old: Across families, zero-shot general LLMs did far worse on bar-duration bookkeeping (at most 0.248) and length (at most 0.281) than the two strongest did on key (0.719 and 0.767); a 4B model trained on the benchmark's deterministic verifiers, with no plan layer, reached 0.580 all-satisfied over all items (Liu and Tang 2026).
  - new: Across families, zero-shot general LLMs did far worse on the metre family, which checks the requested time signature and every bar's duration (at most 0.248), and on length (at most 0.281) than the two strongest did on key (0.719 and 0.767); a 4B model trained on the benchmark's deterministic verifiers, with no plan layer, reached 0.580 all-satisfied over all items (Liu and Tang 2026).
- line 1026 (C06-R1 doi:10.31224/7995; C06-R4 doi:10.31224/7995)
  - old: A typed, validated language between the LLM and the MIDI output is therefore not new.
  - new: A validated code language between the LLM and the rendered notes is therefore not new (StruSpec admits only a bounded, deterministic Strudel subset and checks it against typed contracts).
- line 1047 (C01-R3 arxiv:2605.13431)
  - old: Any general statement that plans beat direct notes is therefore Text2Score's result, about trained executors and mainly validity and bar bookkeeping, and not ours.
  - new: Any general statement that plans beat direct notes is therefore Text2Score's result, about trained executors and mainly validity, bar bookkeeping and instrument match, and not ours.
- line 1101 (C07-R4 doi:10.1016/j.softx.2026.103158)
  - old: It also reports that, with one live model on development tasks, the full SeraEdit pipeline changed no non-target content but erroneously refused 34 of 110 tasks.
  - new: It also reports that, with one live model on development tasks, none of the 73 scores the full SeraEdit pipeline produced had a measured non-target change, but the pipeline erroneously refused 34 of 110 executable tasks.
- line 1129 (C05-R3 doi:10.31224/7995)
  - old: M6(GPT)3, MusicAgent, StruSpec and Okuda and Jo use hosted models.
  - new: M6(GPT)3, MusicAgent and Okuda and Jo use hosted models, and StruSpec names four frontier model profiles (DeepSeek V4 Pro, GLM-5.2, GPT-5.6-terra and Claude Sonnet 4.6) without describing a local deployment.
- line 1928 (C13-R4 arxiv:2108.13264)
  - old: The unknown values above change how the remaining results can be read (Agarwal et al. 2021; Sterne et al. 2009).
  - new: The unknown values above change how the remaining results can be read (Sterne et al. 2009), and the unstable bootstrap rankings above show that point comparisons of these metrics need interval estimates (Agarwal et al. 2021).

## Every record fix (T039)

| Claim | # | reason | work_key | field | outcome |
|---|---:|---|---|---|---|
| C01 | 1 | C01-R1 | arxiv:2201.10936 | identity (title) | applied |
| C01 | 2 | C01-R1 | arxiv:2201.10936 | reference (manuscript line 829) | manuscript item |
| C01 | 3 | C01-R1 | doi:10.48550/arxiv.2609.23665 | manuscript (line 1015) | manuscript item |
| C01 | 4 | C01-R2 | acl:2024.findings-acl.373 | locator | applied |
| C01 | 5 | C01-R2 | arxiv:2201.11227 | finding (major) | applied |
| C01 | 6 | C01-R3 | arxiv:2605.13431 | limitations | applied |
| C01 | 7 | C01-R3 | arxiv:2605.13431 | manuscript (line 111) | manuscript item |
| C01 | 8 | C01-R3 | arxiv:2605.13431 | manuscript (line 1047) | manuscript item |
| C01 | 9 | C01-R3 | arxiv:2306.00110 | locator | adapted |
| C01 | 10 | C01-R4 | doi:10.48550/arxiv.2407.04331 | limitations (major) | applied |
| C01 | 11 | C01-R4 | doi:10.48550/arxiv.2609.23665 | manuscript (line 1015) | manuscript item |
| C02 | 1 | C02-R1 | arxiv:2405.09901 | music_domain | applied |
| C02 | 2 | C02-R1 | doi:10.1109/icassp43922.2022.9747802 | music_domain | applied |
| C02 | 3 | C02-R1 | doi:10.1109/icassp43922.2022.9747802 | manuscript (line 932) | applied (to lead) |
| C02 | 4 | C02-R1 | doi:10.1109/icassp43922.2022.9747802 | manuscript (line 933) | applied (to lead) |
| C02 | 5 | C02-R1 | doi:10.1109/icassp49357.2023.10095098 | music_domain | applied |
| C02 | 6 | C02-R2 | doi:10.1109/tmm.2022.3161851 | music_domain | applied |
| C02 | 7 | C02-R2 | doi:10.1109/taffc.2017.2737984 | music_domain | applied |
| C02 | 8 | C02-R2 | doi:10.1007/978-3-031-90167-6_1 | music_domain | applied |
| C02 | 9 | C02-R3 | arxiv:2010.07518 | music_domain | applied |
| C02 | 10 | C02-R3 | arxiv:2010.07518 | finding | applied |
| C02 | 11 | C02-R3 | arxiv:2209.00182 | manuscript (line 937) | applied (to lead) |
| C03 | 1 | C03-R1 | doi:10.1145/3108242 | locator | applied |
| C03 | 2 | C03-R2 | doi:10.5281/zenodo.851176 | finding | applied |
| C04 | 1 | C04-R1 | doi:10.5281/zenodo.14877425 | music_domain | applied |
| C04 | 2 | C04-R2 | doi:10.18653/v1/2024.acl-long.269 | finding | applied |
| C04 | 3 | C04-R2 | doi:10.18653/v1/2024.acl-long.269 | locator | applied |
| C04 | 4 | C04-R2 | doi:10.1145/3672456 | finding | applied |
| C04 | 5 | C04-R2 | doi:10.1145/3672456 | limitations | applied |
| C04 | 6 | C04-R2 | arxiv:2610.06481 | finding | applied |
| C04 | 7 | C04-R3 | arxiv:2402.08115 | finding | applied |
| C04 | 8 | C04-R3 | arxiv:2402.08115 | limitations | applied |
| C04 | 9 | C04-R4 | arxiv:2610.07261 | limitations | applied |
| C04 | 10 | C04-R4 | arxiv:2601.13295 | manuscript (line 123) | applied (to lead list) |
| C04 | 11 | C04-R4 | arxiv:2601.13295 | manuscript (line 1078) | applied (to lead list) |
| C05 | 1 | C05-R1 | arxiv:2302.04761 | identity (version) | applied |
| C05 | 2 | C05-R2 | arxiv:2510.12487 | entailment | applied |
| C05 | 3 | C05-R3 | arxiv:2304.05128 | identity (version) | applied |
| C05 | 4 | C05-R3 | doi:10.31224/7995 | manuscript (line 1129) | applied (to lead list) |
| C05 | 5 | C05-R3 | doi:10.31224/7995 | reference (line 771) | applied (to lead list) |
| C06 | 1 | C06-R1 | doi:10.31224/7995 | manuscript (line 71) | applied (to lead list) |
| C06 | 2 | C06-R1 | doi:10.31224/7995 | manuscript (line 102) | applied (to lead list) |
| C06 | 3 | C06-R1 | doi:10.31224/7995 | manuscript (line 1026) | applied (to lead list) |
| C06 | 4 | C06-R2 | doi:10.18653/v1/2023.acl-long.910 | identity (venue) | applied |
| C06 | 5 | C06-R3 | arxiv:2303.17651 | limitations | applied |
| C06 | 6 | C06-R3 | arxiv:2410.08105 | locator | applied |
| C06 | 7 | C06-R3 | arxiv:2411.17501 | locator | applied |
| C06 | 8 | C06-R4 | doi:10.31224/7995 | manuscript (line 71) | applied (to lead list) |
| C06 | 9 | C06-R4 | doi:10.31224/7995 | manuscript (line 102) | applied (to lead list) |
| C06 | 10 | C06-R4 | doi:10.31224/7995 | manuscript (line 1026) | applied (to lead list) |
| C07 | 1 | C07-R1 | doi:10.1145/319566.319567 | locator | applied |
| C07 | 2 | C07-R1 | doi:10.1145/319566.319567 | counterevidence | applied |
| C07 | 3 | C07-R1 | doi:10.1145/223784.223785 | locator | applied |
| C07 | 4 | C07-R1 | doi:10.1016/j.softx.2026.103158 | finding | applied |
| C07 | 5 | C07-R1 | doi:10.1016/j.softx.2026.103158 | locator | applied |
| C07 | 6 | C07-R1 | doi:10.1016/j.softx.2026.103158 | music_domain | applied |
| C07 | 7 | C07-R1 | doi:10.1016/j.softx.2026.103158 | manuscript (line 132) | applied (lead) |
| C07 | 8 | C07-R2 | url:jimgray.azurewebsites.net/papers/thetransactionconcept.pdf | counterevidence | applied |
| C07 | 9 | C07-R2 | doi:10.1016/j.softx.2026.103158 | music_domain | applied |
| C07 | 10 | C07-R3 | url:cs.purdue.edu/homes/bb/cs542-20spr/readings/cc/granularity-locks.pdf | manuscript (line 975) | applied (lead) |
| C07 | 11 | C07-R4 | doi:10.1016/j.softx.2026.103158 | music_domain | applied |
| C07 | 12 | C07-R4 | doi:10.1016/j.softx.2026.103158 | manuscript (line 1101) | applied (lead) |
| C08 | 1 | C08-R1 | url:colinraffel.com/publications/ismir2016extracting.pdf | music_domain | applied |
| C08 | 2 | C08-R1 | arxiv:2008.01951 | music_domain | applied |
| C08 | 3 | C08-R1 | arxiv:2206.01071 | music_domain | applied |
| C08 | 4 | C08-R2 | url:colinraffel.com/publications/ismir2016extracting.pdf | music_domain | applied |
| C08 | 5 | C08-R2 | doi:10.1145/3394171.3413671 | music_domain | applied |
| C08 | 6 | C08-R2 | arxiv:2310.08497 | music_domain | applied |
| C08 | 7 | C08-R2 | doi:10.48550/arxiv.2410.00210 | identity (version) | applied |
| C08 | 8 | C08-R2 | doi:10.48550/arxiv.2410.00210 | music_domain | applied |
| C08 | 9 | C08-R3 | arxiv:2008.01951 | music_domain | applied |
| C08 | 10 | C08-R3 | arxiv:2206.01071 | locator | applied |
| C08 | 11 | C08-R3 | arxiv:2206.01071 | finding | applied |
| C08 | 12 | C08-R3 | arxiv:2206.01071 | music_domain | applied |
| C08 | 13 | C08-R3 | url:ismir2010.ismir.net/proceedings/ismir2010-108.pdf | music_domain | applied |
| C08 | 14 | C08-R3 | doi:10.48550/arxiv.2410.00210 | identity (version) | applied |
| C08 | 15 | C08-R3 | doi:10.48550/arxiv.2410.00210 | music_domain | applied |
| C08 | 16 | C08-R4 | doi:10.1145/3358664.3358671 | music_domain | applied |
| C08 | 17 | C08-R4 | doi:10.5281/zenodo.1418160 | finding (major) | applied |
| C08 | 18 | C08-R4 | doi:10.5281/zenodo.1418160 | music_domain | applied |
| C08 | 19 | C08-R4 | doi:10.1007/978-3-031-70552-6_4 | music_domain | applied |
| C08 | 20 | C08-R4 | doi:10.1145/3273024.3273027 | music_domain | applied |
| C09 | 1 | C09-R1 | url:jimgray.azurewebsites.net/papers/thetransactionconcept.pdf | locator | applied |
| C09 | 2 | C09-R2 | doi:10.1145/568513.568515 | music_domain | applied |
| C09 | 3 | C09-R2 | doi:10.1145/3635636.3656195 | music_domain | applied |
| C09 | 4 | C09-R2 | arxiv:2611.29225 | finding | applied |
| C09 | 5 | C09-R2 | arxiv:2611.29225 | music_domain | applied |
| C09 | 6 | C09-R3 | doi:10.14778/2947618.2947619 | locator | applied |
| C09 | 7 | C09-R3 | doi:10.1145/568513.568515 | music_domain | applied |
| C09 | 8 | C09-R3 | doi:10.1145/3635636.3656195 | music_domain | applied |
| C09 | 9 | C09-R4 | doi:10.3233/DS-210053 | identity (version) | applied |
| C09 | 10 | C09-R4 | doi:10.3233/DS-210053 | counterevidence | applied |
| C09 | 11 | C09-R4 | url:usenix.org/legacy/event/atc11/tech/final_files/GuoEngler.pdf | limitations | applied |
| C10 | 1 | C10-R2 | arxiv:2310.07298 | entailment | applied |
| C10 | 2 | C10-R2 | arxiv:2610.41045 | entailment | applied |
| C10 | 3 | C10-R3 | doi:10.14722/ndss.2025.241131 | identity (title) | applied |
| C10 | 4 | C10-R3 | doi:10.1145/3605764.3623985 | manuscript (line 956) | declined (record) |
| C11 | 1 | C11-R1 | arxiv:2211.09110 | entailment | applied |
| C11 | 2 | C11-R1 | arxiv:2405.14782 | identity (authors) | applied |
| C11 | 3 | C11-R1 | arxiv:2405.14782 | reference (manuscript line 761) | applied (lead) |
| C11 | 4 | C11-R1 | arxiv:2510.11977 | identity (venue) | applied |
| C11 | 5 | C11-R1 | arxiv:2510.11977 | locator | applied |
| C11 | 6 | C11-R2 | doi:10.1162/99608f92.5317da47 | identity (venue) | applied |
| C11 | 7 | C11-R2 | arxiv:2410.20247 | locator | applied |
| C11 | 8 | C11-R2 | arxiv:2410.20247 | counterevidence | applied |
| C11 | 9 | C11-R2 | arxiv:2610.33949 | locator | applied |
| C11 | 10 | C11-R3 | arxiv:2305.05176 | finding | applied |
| C11 | 11 | C11-R3 | arxiv:2305.05176 | entailment | applied |
| C11 | 12 | C11-R3 | arxiv:2407.01502 | manuscript (line 957) | applied (lead) |
| C11 | 13 | C11-R3 | arxiv:2404.14618 | identity (venue) | applied |
| C11 | 14 | C11-R4 | doi:10.1162/99608f92.5317da47 | identity (venue) | applied |
| C11 | 15 | C11-R4 | arxiv:2510.11977 | identity (venue) | applied |
| C11 | 16 | C11-R4 | arxiv:2510.11977 | locator | applied |
| C12 | 1 | C12-R1 | arxiv:2305.05176 | locator | applied |
| C12 | 2 | C12-R1 | arxiv:2407.01502 | locator | applied |
| C12 | 3 | C12-R1 | arxiv:2407.01502 | manuscript (line 957) | declined |
| C12 | 4 | C12-R1 | arxiv:2609.28585 | identity (authors) | applied |
| C12 | 5 | C12-R1 | arxiv:2609.28585 | locator | applied |
| C12 | 6 | C12-R1 | doi:10.1109/hpca68181.2026.11408569 | locator | applied |
| C12 | 7 | C12-R1 | doi:10.18653/v1/2023.emnlp-main.614 | locator | applied |
| C12 | 8 | C12-R2 | arxiv:2603.00356 | identity (venue) | applied |
| C12 | 9 | C12-R2 | arxiv:2603.00356 | locator | applied |
| C12 | 10 | C12-R2 | arxiv:2603.00356 | limitations | applied |
| C12 | 11 | C12-R3 | doi:10.1145/2080.357392 | manuscript (line 958) | declined |
| C12 | 12 | C12-R3 | arxiv:2609.29095 | locator | applied |
| C12 | 13 | C12-R4 | arxiv:2609.38699 | identity (venue) | applied |
| C13 | 1 | C13-R1 | doi:10.1145/3769106 | music_domain | applied |
| C13 | 2 | C13-R1 | doi:10.1007/s00521-018-3849-7 | music_domain | applied |
| C13 | 3 | C13-R1 | doi:10.1007/s10994-023-06309-w | locator | applied |
| C13 | 4 | C13-R2 | doi:10.1007/s00521-018-3849-7 | music_domain | applied |
| C13 | 5 | C13-R2 | arxiv:2008.01951 | identity (version) | applied |
| C13 | 6 | C13-R2 | arxiv:2008.01951 | locator | applied |
| C13 | 7 | C13-R2 | arxiv:2008.01951 | limitations | applied |
| C13 | 8 | C13-R2 | arxiv:2008.01951 | music_domain | applied |
| C13 | 9 | C13-R2 | ismir:2004-000240 | music_domain | applied |
| C13 | 10 | C13-R3 | arxiv:1611.02796 | music_domain | applied |
| C13 | 11 | C13-R3 | arxiv:2511.17879 | finding | applied |
| C13 | 12 | C13-R3 | arxiv:2511.17879 | locator | applied |
| C13 | 13 | C13-R4 | arxiv:2108.13264 | manuscript (line 1928) | applied |
| C13 | 14 | C13-R4 | doi:10.1007/s10994-023-06309-w | directness | applied |
| C13 | 15 | C13-R4 | arxiv:2610.34477 | locator | applied |
| C13 | 16 | C13-R4 | arxiv:2606.20536 | locator | applied |
| C13 | 17 | C13-R4 | arxiv:2606.20536 | limitations | applied |
| C14 | 1 | C14-R4 | doi:10.1007/s11081-023-09839-3 | locator | applied |
| C14 | 2 | C14-R4 | doi:10.1136/bmj.b2393 | finding | applied |
| C14 | 3 | C14-R4 | arxiv:1403.5607 | locator | applied |
| C14 | 4 | C14-R4 | doi:10.2514/6.2024-4401 | limitations | applied |
| C15 | 1 | C15-R1 | doi:10.1080/09298215.2021.1873392 | identity (version) | applied |
| C15 | 2 | C15-R1 | doi:10.1080/09298215.2021.1873392 | music_domain | applied |
| C15 | 3 | C15-R1 | arxiv:2010.07518 | music_domain | applied |
| C15 | 4 | C15-R1 | doi:10.1109/access.2021.3065831 | music_domain | applied |
| C15 | 5 | C15-R1 | doi:10.2197/ipsjjip.34.998 | locator | applied |
| C15 | 6 | C15-R2 | doi:10.1109/tmm.2022.3161851 | identity (version) | applied |
| C15 | 7 | C15-R2 | doi:10.1109/tmm.2022.3161851 | music_domain | applied |
| C15 | 8 | C15-R2 | arxiv:2208.14345 | music_domain | applied |
| C15 | 9 | C15-R2 | ismir:2013-161 | music_domain | applied |
| C15 | 10 | C15-R3 | arxiv:2010.07518 | music_domain | applied |
| C15 | 11 | C15-R3 | arxiv:2008.01307 | music_domain | applied |
| C15 | 12 | C15-R3 | arxiv:2208.14345 | music_domain | applied |
| C15 | 13 | C15-R3 | doi:10.30535/mto.22.1.3 | locator | applied |
| C15 | 14 | C15-R3 | doi:10.30535/mto.22.1.3 | limitations | applied |
| C15 | 15 | C15-R4 | arxiv:1612.01010 | music_domain | applied |
| C15 | 16 | C15-R4 | doi:10.1525/mp.2021.38.5.473 | music_domain | applied |
| C15 | 17 | C15-R4 | doi:10.30535/mto.28.3.6 | music_domain | applied |
| C16 | 1 | C16-R1 | doi:10.1145/3394171.3413671 | music_domain | applied |
| C16 | 2 | C16-R1 | doi:10.1007/s00521-018-3708-6 | identity (version) | applied |
| C16 | 3 | C16-R1 | doi:10.1007/s00521-018-3708-6 | finding | applied |
| C16 | 4 | C16-R1 | doi:10.1007/s00521-018-3708-6 | music_domain | applied |
| C16 | 5 | C16-R1 | arxiv:2201.10936 | limitations | applied |
| C16 | 6 | C16-R1 | arxiv:2201.10936 | music_domain | applied |
| C16 | 7 | C16-R1 | arxiv:2201.10936 | reference (manuscript line 829) | declined (record) |
| C16 | 8 | C16-R2 | doi:10.1145/3394171.3413721 | music_domain | applied |
| C16 | 9 | C16-R2 | arxiv:2210.06007 | music_domain | applied |
| C16 | 10 | C16-R2 | arxiv:2407.10462 | music_domain | applied |
| C16 | 11 | C16-R3 | arxiv:1905.06118 | music_domain | applied |
| C16 | 12 | C16-R3 | doi:10.3389/fdigh.2018.00025 | music_domain | applied |
| C16 | 13 | C16-R3 | doi:10.1007/s00521-018-3758-9 | locator | applied |
| C16 | 14 | C16-R3 | doi:10.1007/s00521-018-3758-9 | music_domain | applied |
| C16 | 15 | C16-R4 | ismir:2004-151 | music_domain | applied |
| C16 | 16 | C16-R4 | ismir:2004-165 | music_domain | applied |
| C16 | 17 | C16-R4 | doi:10.1007/s00521-018-3849-7 | music_domain | applied |
| C16 | 18 | C16-R4 | doi:10.3389/fdigh.2017.00020 | locator | applied |
| C17 | 1 | C17-R1 | doi:10.5281/zenodo.4245389 | finding | applied |
| C17 | 2 | C17-R1 | doi:10.1109/tmm.2022.3161851 | entailment | applied |
| C17 | 3 | C17-R1 | arxiv:2209.00182 | manuscript (line 937) | passed to lead |
| C17 | 4 | C17-R2 | arxiv:2010.07518 | identity (venue) | applied |
| C17 | 5 | C17-R2 | arxiv:2010.07518 | reference (line 767) | passed to lead |
| C17 | 6 | C17-R2 | doi:10.5281/zenodo.1415037 | locator | applied |
| C17 | 7 | C17-R3 | arxiv:2010.07518 | identity (venue) | applied |
| C17 | 8 | C17-R3 | arxiv:2010.07518 | reference (line 767) | passed to lead |
| C17 | 9 | C17-R3 | arxiv:2210.02829 | finding | applied |
| C17 | 10 | C17-R3 | doi:10.30535/mto.17.1.8 | locator | applied |
| C17 | 11 | C17-R4 | doi:10.1109/taffc.2017.2737984 | entailment | applied |
| C17 | 12 | C17-R4 | arxiv:2511.19342 | finding | applied |
| C18 | 1 | C18-R1 | doi:10.5281/zenodo.849592 | locator | applied |
| C18 | 2 | C18-R1 | doi:10.5281/zenodo.849592 | limitations | applied |
| C18 | 3 | C18-R2 | doi:10.1007/978-3-031-34732-0_24 | finding | applied |
| C18 | 4 | C18-R2 | doi:10.5281/zenodo.1417134 | locator | applied |
| C18 | 5 | C18-R3 | doi:10.1080/09298215.2024.2423610 | entailment | applied |
| C18 | 6 | C18-R3 | doi:10.1080/09298215.2024.2423610 | limitations | applied |
| C18 | 7 | C18-R3 | doi:10.1140/epjds/s13688-025-00531-3 | locator | applied |
| C18 | 8 | C18-R4 | arxiv:2407.14364 | locator | applied |
| C19 | 1 | C19-R2 | doi:10.1007/s42979-022-01220-y | finding | applied |
| C19 | 2 | C19-R2 | doi:10.1007/s42979-022-01220-y | music_domain | applied |
| C19 | 3 | C19-R2 | doi:10.1007/s10618-022-00835-2 | music_domain | applied |
| C19 | 4 | C19-R2 | arxiv:2107.09889 | limitations | applied |
| C19 | 5 | C19-R3 | doi:10.1609/aies.v8i1.36528 | locator | applied |
| C19 | 6 | C19-R3 | doi:10.1609/aies.v8i1.36528 | finding | applied |
| C19 | 7 | C19-R3 | doi:10.1609/aies.v8i1.36528 | music_domain | applied |
| C19 | 8 | C19-R4 | doi:10.3389/fnins.2017.00147 | music_domain | applied |
| C19 | 9 | C19-R4 | doi:10.31234/osf.io/wtd8n | counterevidence | applied |
| C20 | 1 | C20-R1 | doi:10.1038/s41597-022-01143-6 | entailment | applied |
| C20 | 2 | C20-R1 | doi:10.1038/s41597-022-01143-6 | music_domain | applied |
| C20 | 3 | C20-R1 | doi:10.1007/s10664-021-09961-9 | finding | applied |
| C20 | 4 | C20-R1 | doi:10.1007/s10664-021-09961-9 | music_domain | applied |
| C20 | 5 | C20-R1 | doi:10.1093/gigascience/giad113 | finding | applied |
| C20 | 6 | C20-R1 | doi:10.1093/gigascience/giad113 | counterevidence | applied |
| C20 | 7 | C20-R1 | doi:10.1093/gigascience/giad113 | limitations | applied |
| C20 | 8 | C20-R1 | doi:10.1093/gigascience/giad113 | music_domain | applied |
| C20 | 9 | C20-R1 | doi:10.1093/gigascience/giad113 | reference (manuscript line 830) | declined |
| C20 | 10 | C20-R2 | url:colinraffel.com/publications/ismir2014mir_eval.pdf | music_domain | applied |
| C20 | 11 | C20-R2 | doi:10.1007/978-3-030-58595-2_41 | music_domain | applied |
| C20 | 12 | C20-R2 | doi:10.5281/zenodo.3527749 | locator | applied |
| C20 | 13 | C20-R3 | doi:10.1145/3298689.3347058 | manuscript (line 592) | declined |
| C20 | 14 | C20-R3 | doi:10.1145/3298689.3347058 | music_domain | applied |
| C20 | 15 | C20-R3 | arxiv:1707.05589 | manuscript (line 592) | declined |
| C20 | 16 | C20-R3 | arxiv:1707.05589 | music_domain | applied |
| C20 | 17 | C20-R3 | doi:10.1007/978-3-030-58595-2_41 | music_domain | applied |
| C20 | 18 | C20-R4 | url:jmlr.org/papers/v22/20-303.html | music_domain | applied |
| C20 | 19 | C20-R4 | doi:10.1145/3351095.3372873 | music_domain | applied |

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
