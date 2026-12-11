# b124: manuscript References audit (entry by entry)

Scope: `docs/lab/paper/manuscript.md` References (lines 1771-1900, 121 entries) as on the research/paper worktree at
2026-12-10 ~16:00 EST (uncommitted body edits by another agent present; body read only, nothing edited). Outcome-blind:
no run outputs read. Metadata checked against Crossref (DOIs), arXiv API (arXiv ids; a 429 rate limit hit part-way, the
remaining 40 ids were checked through OpenAlex's arXiv-DOI records) and OpenAlex (Zenodo/DataCite DOIs and the 5 entries
without an identifier). Literature numbers were checked in the cached text extracts in `docs/lab/pdf` (line numbers below
are lines of the .txt file) or, where no extract exists, against the abstract from Crossref/OpenAlex.
Citation coverage: the manuscript body (lines 1-1770) and `technical-report.md`, which per its line 22 "cites author-year
against the reference list of `manuscript.md`" and has no list of its own.

## Counts

| Verdict | Entries |
|---|---|
| ok (metadata matches, cited) | 98 |
| metadata error (wrong title wording) | 1 (von Rütte 2023) |
| metadata incomplete or inconsistent style (fix recommended, not wrong) | 22 (section C: 13 surname-only author lists, 9 missing pages/issue) |
| missing entry (cited in text, no entry) | 1 (Newcombe 1998) |
| uncited anywhere | 0 |
| cited in the technical report only (not in the manuscript body) | 65 (section D; ok by the TR's own rule, but the reader of the manuscript alone sees 65 orphan entries) |
| literature numbers checked | 14 claims: 10 match, 3 partly verifiable (full text not cached), 1 not checkable |

Every DOI resolved at Crossref or OpenAlex (DataCite DOIs 10.48550/10.5281 are not in Crossref; their arXiv/Zenodo records
match). Every arXiv id resolved and its title matches the entry (similarity >= 0.9 after removing venue text), except
FIGARO (section B). Years agree with the version of record everywhere (online-first years noted in entries are correct:
Oore 2018/2020, Yang and Lerch 2018/2020, Gao 2026 SoftwareX issue December 2026).

## A. Missing entry (1)

Body line 1063 (Section 5/7 methods text): "phi numerator; Newcombe 1998)". No entry. Crossref-verified entry to add
(alphabetical, between Naruse 2022 and Okuda 2023):

- Robert G. Newcombe (1998). Improved confidence intervals for the difference between binomial proportions based on paired data. Statistics in Medicine 17(22):2635-2650. doi:10.1002/(SICI)1097-0258(19981130)17:22<2635::AID-SIM954>3.0.CO;2-C.

(Methods named without an author-year anywhere in the body, so needing no entry under the current style: Wilson,
Holm, McNemar, Wilcoxon, Clopper-Pearson. If the owner wants method citations, see b120.)

## B. Metadata error (1)

von Rütte et al. (2023): the title words are swapped. The ICLR 2023 version (pdf/arxiv-2201.10936.txt line 3-4, "Published
as a conference paper at ICLR 2023") reads "FIGARO: Controllable Music Generation using Expert and Learned Features"; the
arXiv listing title is the older "FIGARO: Generating Symbolic Music with Fine-Grained Artistic Control". Corrected:

- Dimitri von Rütte, Luca Biggio, Yannic Kilcher and Thomas Hofmann (2023). FIGARO: Controllable Music Generation using Expert and Learned Features. ICLR 2023 (International Conference on Learning Representations). arXiv:2201.10936.

## C. Incomplete metadata or inconsistent style (exact corrected entries)

Surname-only author lists (13 entries; the list otherwise gives full names). Names from arXiv/Crossref/OpenAlex:

- Richard Allmendinger, Andrzej Jaszkiewicz, Arnaud Liefooghe and Christiane Tammer (2022). What if we increase the number of objectives? Theoretical and empirical implications for many-objective combinatorial optimization. Computers & Operations Research 145, 105857. doi:10.1016/j.cor.2022.105857; arXiv:2106.03275.
- Keshav Bhandari, Sungkyun Chang, Abhinaba Roy, Francesca Ronchini, Emmanouil Benetos, Dorien Herremans and Simon Colton (2026). Text2Score: Generating Sheet Music From Textual Prompts. arXiv preprint. arXiv:2605.13431v2. **Preprint.**
- Aaron C. Elkins, Sanchit Singh, Adrian Kieback, Sawyer Blankenship, Uyiosa Philip Amadasun and Aman Chadha (2025). DAWZY: A New Addition to AI powered "Human in the Loop" Music Co-creation. NeurIPS 2025 AI for Music workshop. arXiv:2512.03289v1. **Preprint.**
- Yuan Gao (2026). SeraEdit: Scoped and validated language-guided MusicXML editing. SoftwareX 36, 103158. doi:10.1016/j.softx.2026.103158. Read as the author's R1 manuscript and code in the Zenodo deposit doi:10.5281/zenodo.23117392.
- Emmanouil Karystinaios (2025). WeaveMuse: An Open Agentic System for Multimodal Music Understanding and Generation. ISMIR 2025 / LLM4MA. arXiv:2509.11183v1. **Preprint.**
- Yewon Kim, Apurva Gandhi, David Chung, Graham Neubig and Chris Donahue (2026). Decomposer: Learning to Decompile Symbolic Music to Programs. arXiv preprint. arXiv:2607.01849v1. **Preprint.**
- Xia Liang, Xingjian Du, Jiaju Lin, Pei Zou, Yuan Wan and Bilei Zhu (2024). ByteComposer: a Human-like Melody Composition Method based on Language Model Agent. arXiv preprint. arXiv:2402.17785v2. **Preprint.**
- Di Lu, Xinran Zhang, Yan Gao, Yuan Zhang, Xiaoqing Wang, Qingwen Zhou, et al. (2026). IteraSong: LLM-Guided Iterative Symbolic Music Creation in a Web DAW. arXiv preprint. arXiv:2611.29225v1. **Preprint.**
- Finn McClellan and Fabio Morreale (2025). It's All About Speed: AI's Impact on Workflow in Music Production. AES International Conference on Machine Learning and AI for Audio, London. Read from arXiv:2605.29931.
- Jakub Poćwiardowski, Mateusz Modrzejewski and Marek Sylwester Tatara (2025). M6(GPT)3: Generating Multitrack Modifiable Multi-Minute MIDI Music from Text using Genetic Algorithms, Probabilistic Methods and GPT Models in any Progression and Time Signature. IEEE ICME Workshops (ICMEW) 2025, pp. 1-6. doi:10.1109/ICMEW68306.2025.11152218; arXiv:2409.12638v3 (the edition read; the IEEE version is not in the archive).
- Peiwen Xing, Aske Plaat and Bas van Stein (2025). CoComposer: LLM Multi-agent Collaborative Music Composition. arXiv preprint. arXiv:2509.00132v1. **Preprint.**
- Yichen Xu (2026). Libretto: Giving LLM Agents a Sense of Musical Structure. arXiv preprint. arXiv:2606.22708v1. **Preprint.**
- Dingyao Yu, Kaitao Song, Peiling Lu, Tianyu He, Xu Tan, Wei Ye, et al. (2023). MusicAgent: An AI Agent for Music Understanding and Generation with Large Language Models. Proceedings of EMNLP 2023: System Demonstrations, pp. 246-255. doi:10.18653/v1/2023.emnlp-demo.21; arXiv:2310.11954v2.

Missing pages, issue or volume (values from Crossref, the arXiv journal-ref, OpenAlex or the cached PDF):

- Abraham and Bucknall (2026): add "9(1):72-83" after AIES 2026 (Crossref).
- Gillick et al. (2019): "PMLR 97:2269-2279" (arXiv journal-ref).
- Gray et al. (1976): replace "pp. 365ff" with "pp. 365-394" (pdf/gray1976.txt lines 95 and 2295).
- Pillai et al. (2014): add "pp. 433-448" after "(OSDI 2014)" (OpenAlex).
- Scholak et al. (2021): add "pp. 9895-9901" after "(EMNLP)" (Crossref).
- Shih et al. (2023): "IEEE Transactions on Multimedia 25:3495-3508." (Crossref).
- Sterman et al. (2022): "Proceedings of the ACM on Human-Computer Interaction 6(CSCW2):1-25." (Crossref).
- Malandrino et al. (2022): "Data Mining and Knowledge Discovery 36(4):1301-1334." (Crossref).
- Yin et al. (2022): "SN Computer Science 3(5):340." (Crossref).
- Optional, same style as the CHI/ACM entries that give pages: Louie et al. (2020) pp. 1-13; Wu et al. (2022) pp. 1-22 (Crossref).

Minor style items (no change of substance; apply only if the list is restyled):
- Order: Huang et al. (2020, AI Song Contest) sits between Haerder and Hajic; move it after Herremans and Sörensen (2013),
  before Huang et al. (2024). Luyu Gao et al. (2023, PAL) sits after Gao (2026); put both 2023 Gao entries before 2026.
- Two "Gao et al. 2023" and two "Yang et al. 2026" entries: the manuscript writes "Gao, Schulman and Hilton 2023" and the
  TR writes "C.-H. Yang" / "W. Yang", so they are distinguishable; 2023a/b and 2026a/b would be the conventional fix.
- Diacritics: Hajič, Novotný, Pokorný (Hajic 2016 and Mayer 2024), Guimarães (Freitas 2011), Atıl (Atil 2025, Crossref) are
  printed without them, while other entries keep diacritics.
- Gao et al. (2023, PAL) gives only the DataCite DOI; add "arXiv:2211.10435" as for the other arXiv works.
- Glatard et al. (2015) uses "et al." for the first author only (12 authors); other entries list six then "et al.".
- Okuda and Jo (2023): Zenodo and OpenAlex list only Tomoki Okuda; the paper PDF (pdf/zenodo-8329765-okuda-aimc2023.txt
  line 22) lists Kazuhiro Jo as second author. The entry is right; no change.

## D. Citation coverage

All 56 entries cited in the manuscript body resolve to an entry (author-year or, in Table 1, by system name: ComposerX,
CoComposer, ChatMusician, Libretto, ByteComposer, MuseCoco, Text2Score, M6(GPT)3, StruSpec, Decomposer, Okuda and Jo,
IteraSong, WeaveMuse, MusicAgent, DAWZY, SeraEdit). Only unmatched author-year citation in either file: Newcombe 1998
(section A). The technical report's author-year citations all resolve to entries.

Cited only in the technical report (65; all found there by surname and year): Agarwal 2021; Agres 2023; Allmendinger 2022;
Anders 2007; Bernstein 1987; Biderman 2024; Birrell 1984; Cancino-Chacón 2018; Cemri 2025; Chen 2026; Choi 2021; Dai 2020;
Dai 2026; Dong 2024; Du 2024; Ducca Fernandes 2026; Foscarin 2019; L. Gao 2023 (PAL); Geng 2023; Gillick 2019; Gray 1976;
Greshake 2023; Hadjeres 2017; Haerder 1983; C.-Z. A. Huang 2020; Hajic 2016; Herremans and Chew 2019; J. Huang 2024;
Hudak 2012; Ibrahim 2026; Kambhampati 2024; Kapoor 2025; Keller 2007; Khatchadourian 2025; Khatua 2026; Kleppmann 2019;
Liang 2023; Liao 2026; Louie 2020; Maddox 2016; Malandrino 2022; Mayer 2024; Musgrave 2020; Naruse 2022; Oore 2020;
Pan 2023; Poesia 2022; Qian 2024; Sajjadi Mohammadabadi 2026; Samuel 2024; Schick 2023; Smyth 2026; Staab 2024;
Sterman 2022; Sterne 2009; Velardo 2016; Wallis 2011; Wang 2024; Wu 2022; C.-H. Yang 2026; W. Yang 2026; Yeh 2021;
Yin 2022; Zhang 2025; Zou 2022.
Recommendation: add one sentence to the References preamble, e.g. "The list also serves the technical report, which
cites some works not cited here." Without it a journal reviewer reads 65 entries as uncited.

## E. Literature numbers in the body

| Body claim (manuscript line) | Source checked | Verdict |
|---|---|---|
| StruSpec: "Of 4,000 generations, 81.03% compiled and 15.98% met every hard constraint" (189-190; again 1154-1155) | pdf/engrxiv-7995.txt lines 29-30 (abstract) and 924-925 (Section 6.1 RQ1: 3,241 = 81.03%, 639 = 15.98% of 4,000) | match |
| Bhandari et al.: ComposerX baseline matched key and time signature on every valid output, the key significantly more often than Text2Score, valid ABC for only half the prompts (1152-1154) | pdf/arxiv-2605.13431.txt lines 297, 314, 322-323 (key 100.00% * vs 97.41%; time 100.00% n.s.; valid files 50.00%, 119 of 238 invalid) | match |
| ByteComposer "ratings by 15 professionals" (199, Table 1) | pdf/arxiv-2402.17785.txt lines 416-424 (Section 5.3.1: 15 volunteers, professional musicians) | match |
| DAWZY "MOS from 21 participants" (199, Table 1) | pdf/arxiv-2512.03289.txt lines 207-229 (Section 3.3, n = 21) | match |
| Text2Score "24 expert musicians; a matched baseline (ComposerX re-run)" (Table 1) | pdf/arxiv-2605.13431.txt lines 296 and 311 | match |
| M6(GPT)3 "23 participants, each system's 5 best examples; MusPy statistics" (Table 1) | pdf/arxiv-2409.12638v3.txt lines 407-415, 452 | match |
| Libretto "29 structural axes and gates" (Table 1) | pdf/arxiv-2606.22708.txt lines 173, 255 (35 measurements reduced to 29) | match |
| Decomposer "onset F1 and an LLM-judged readability rubric" (Table 1) | pdf/arxiv-2607.01849.txt lines 241-255 | match |
| CoComposer "audio-aesthetics predictor, no listening" (Table 1) | pdf/arxiv-2509.00132.txt lines 13, 33-34 (AudioBox-Aesthetics) | match |
| Rover et al.: "22.1% exact repeats against 95.6% for local models", abstract only (604-605) | Crossref abstract of doi:10.21203/rs.3.rs-9096283/v1 (4,104 experiments, 8 models, 5 providers) | match |
| Laban et al.: "52 domains, music notation among them" (907) | OpenAlex abstract of arXiv:2604.15597 (DELEGATE-52, 52 professional domains incl. music notation) | match |
| Laban et al.: "four models given generic file and Python tools damaged documents more than without tools" (907) | no cached extract; the abstract says only that agentic tool use "does not improve performance" | partly verifiable: "four models" and "more than without tools" need the full text (Section on tool use); if the paper only shows no improvement, soften to "did not do better with tools" |
| Liu and Tang: "best-of-8 verifier reranking raised a general 4B LLM writing ABC from 0.160 to 0.393" (1228-1229) | no cached extract; OpenAlex abstract gives the 0.160 baseline for Qwen3-4B-Instruct-2507 on mixed constraints (and 0.807 after GRPO) | partly verifiable: 0.160 matches; best-of-8, 0.393 and "ABC" are not in the abstract; check the full text and cache it in docs/lab/pdf |
| Rajesh et al.: models followed a wrong tool conclusion and failed more as derivation depth grew (908-910) | no cached extract; title only | partly verifiable (title consistent); qualitative, no number |
| SeraEdit "180 invalid patches" (Table 1) | no cached extract of the R1 manuscript | not checkable here |

Also checked, not a number: Dai, Yu and Dannenberg (2022) for "interactions between structure and melody, rhythm and
harmony" (line 1168-1169): supported by its abstract finding (3) (pdf/arxiv-2209.00182.txt lines 20-23). The same finding
is the main result of Dai, Zhang and Dannenberg (2020) (pdf/arxiv-2010.07518.txt lines 14-16), which the 2022 paper cites
for it (line 219-221); citing both there would be more exact, optional.

## F. Not verified (outside these APIs; no change proposed)

Venue claims for arXiv-only records where the arXiv metadata carries no journal-ref: Cemri 2025 (NeurIPS D&B), Kapoor
2025 (TMLR), Stechly 2025 (ICLR), Du 2024 (ICML), Leo Gao 2023 (ICML), Liang 2023 (TMLR, confirmed by journal-ref),
Huang 2024 and Gou 2024 (ICLR, confirmed by arXiv comment), Agarwal 2021 (NeurIPS, confirmed by comment). Biderman 2024
states "v3, 31 May 2026, read"; arXiv v1 is 23 May 2024 and the v3 date could not be read (API rate limit), so check it.
McClellan and Morreale: conference year 2025 against an arXiv posting in 2026 (2605.*), consistent with a later preprint;
not verified against the AES programme. Books and theses (Anders 2007, Bernstein et al. 1987, Hudak 2012) checked for
title and year only.

## G. Entries ok as printed (98)

All other entries: authors (first eight compared), year, title, venue, volume/pages and identifiers agree with the
registry record; no change.
