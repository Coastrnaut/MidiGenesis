# Literature leftovers: RP-542, RP-648, RP-649, RP-462 and RP-285

Group R26, branch research-runs26, started 2026-12-22 18:34 EST. Results written 19:08 EST. No product program and no model run.

## Plan (written before any new source was opened)

**Question.** Which open points of the five items can be settled now, and does any source speak against a claim of the papers?

**Input.** The pages rp542-c12-leads.md, rp285-citation-health.md (with its .tsv), rp-second-screening.md, rp-missed-works.md,
rp-missed-works-2.md and rp-tooling-paper-wrap.md in this folder; the register `docs/lab/paper/sources.json` (692 works).

**Open points.**

1. RP-462: run the release check again; explain each problem it reports.
2. RP-542: try again to open the six leads that were not read (4, 6, 8, 9, 10, 11).
3. RP-285: read the published versions that are open, and compare every number that our records or papers take from the older copy.
   Read the leads of the forward-citation scan that could be close to our design or oppose a claim.
4. RP-648: judge what is left of the 49 open rows and the works seen only as abstracts.
5. RP-649: the recall of 0.66 (C19-R2), the lost work behind arXiv 1803.06253 (C16-R3), and the 1941 masking paper (C15-R4).

**Rules.** A source is judged only on text that was read. "Abstract only" is never evidence. A page that refuses an automated request is
left alone. Each point ends as done, or as not possible with the reason. The order for leads is fixed: closest title to the claims
first. Every lead opened is reported, also when it changes nothing. A finding that opposes a claim goes first on this page.

## Result, first: what speaks against our texts

**1. A small listening study in music that our C06 text says does not exist.** Feng and Liu, Mnemotif (arXiv 2612.09442v1,
preprint, 6 pages, read in full). An LLM agent edits symbolic melodies in REAPER. One version gets extra evidence about
themes and expected notes and can revise with it; the other has only the editing tools. Twenty listeners compared them blind:
"C received 130/180 choices for overall preference (72.2%)" (p. 5, Section V; C is the version with the evidence).
The 95% interval is 60.6 to 83.3%. For theme development it was 138 of 180 (76.7%; 61.1 to 88.9%).
The limits are large: 3 songs, 9 song-task pairs, one run each, other guidance differed between the versions, no pass-or-fail
check, and no resampling arm. The authors' own note metrics did not separate the two versions (for example coverage, p = .328).
So it does not show that a loop with a sound check improves music. It does make "untested in-domain" too strong.

**2. Seven specialised agents did better than one agent with the same tools.** Bansal, Jindal and Wang (EMNLP 2026 workshop NLLP;
arXiv 2610.19999v1, results, tables and limits read). 153 bills are turned into XML. Overall score, one agent against seven:
Haiku 0.872 and 0.948, Sonnet 0.922 and 0.954, Opus 0.910 and 0.946 (Table 2, p. 8). The report says at technical-report.md:168-173
that splitting work lost or made no difference. This is a case the other way.
The limits: the split version also had 21 written steps against 9, stored state and shorter contexts, and the authors do not
separate these (p. 10). Each cell is one run. Cost was not recorded. The paper gives no test for one agent against seven; the
intervals of Sonnet and Opus overlap. It is not music. It was screened for C11 and C20 only, on its abstract; C04 never saw it.

**3. Symbolic metrics have been compared with listeners, piece by piece.** The gaps text of C13 says no such study exists.
Two do. Row and Fazekas (ISMIR 2026), already cited in our report: 15 excerpts ranked by 25 musicians; the common polyphony
metric correlates -0.40, 0.70 and -0.60 with them in the three groups of five, mean -0.10 (Table 3, p. 5). Li and Liberman (ISMIR 2026,
doi 10.5281/zenodo.25466412): the embedding distance picks the same system as listeners in one comparison (113 of 149, 75.8%)
and the opposite one in another (listeners agreed in only 24 of 159, 15.1%; pp. 965-966, Table 3). Both support the claim itself, that metrics are
diagnostics. Only the statement that no study exists is wrong.

## Result per item

| Item | Open point | Outcome |
|---|---|---|
| RP-462 | Release check | **Done.** Exit 1, 5 problems, all new: five works cited by the papers are not on the cited-only list. Rows below |
| RP-542 | Six unread C12 leads | **Not possible.** No open copy found for any of the six. A report at DTIC that looked like lead 6 is another work |
| RP-542 | The 13 text patches | **Done.** 11 are in the records. The two marked optional are not; both are still a choice, not a fault |
| RP-285 | Published editions against older copies | **Done for 6 works, all numbers agree.** 5 more not possible, listed below |
| RP-285 | Forward leads named on the page | **Done for 8 of 11**, 3 of them in main text. ESMG and the art-song system are closed; the NVA thesis was not found |
| RP-285 | The other screen hits | **Not possible.** The page says they are in the TSV; the TSV has only counts. About 45 titles were never saved |
| RP-648 | 49 open rows | **Partly done.** 4 read: 1 changes a text (point 2 above), 3 agree with our reasons. 45 stay open. See below |
| RP-649 | C19-R2, recall 0.66 | **Done.** It is in footnote 25, p. 939, of Barron-Cedeno et al. 2013. The record is right |
| RP-649 | C16-R3, arXiv 1803.06253 | **Not possible.** The log holds only the number. No record says which work was meant |
| RP-649 | C15-R4, the 1941 masking paper | **Not possible.** Still abstract only. A Crossref search for 1940-1942 did not return it |

**Six editions compared** (every number our records take from the older copy): Reflexion (NeurIPS 2023), Grammar Prompting
(NeurIPS 2023), SWE-agent (NeurIPS 2024), TenseMusic (PLOS ONE), Anchored Cyclic Generation (Findings of ACL 2026) and MuseCP (ISMIR 2026).
**Not possible:** SeraEdit in SoftwareX (publisher refuses the request), M6(GPT)3, the eIT 2026 paper and Debenedetti at SaTML
2026 (IEEE, closed), Antunes and Hill (closed). For the incremental-composition preprint on HAL the PDF is behind a bot
check; its open abstract gives the same main numbers as our record (29.37 to 99.37%, 5.73 to 85.57%, 4.57 to 92.22%).

**Other forward leads.** PAG-Agent (read; audio, not an album measure) and, from abstract or introduction only, MIDI-LLM, CompLex,
SongComposer, the design space of live music agents and real-time jamming: no claim is affected as far as seen.

**Music Atelier (IJCAI 2026)** was in our records already, in a reason of C01 that was later set aside, so no claim uses it now. Yet
the C01 gaps text says it was "not read". Its main result fits C01 and C02: only 29.3% of the ideas a model writes in its
reasoning turn up in the notes it then writes, 16.8 to 50.3% by model (Fig. 3 and Table 4, p. 6; judged by an LLM).

**The 49 open rows.** An abstract was found on open pages for 19. One more row is only a software record.
Four were read in the main text; the first for its results and limits, the others only in the parts that carry the numbers:
- C20-049, the bill study: point 2 above.
- C06-080, Lee 2026 (Zenodo 24456229): when a model reviews its own answer to a fact question, accuracy does not change
  detectably (+0.16 points, -0.37 to +0.68; 3.04% repaired, 2.88% damaged; Table 3, p. 12). It agrees with C06-R2.
- C12-036 (Research Square rs-11020126): agents claim success wrongly in 13.8 to 31.5% of 1,980 runs (p. 20). It agrees with C12-R4.
- C05-020 (Zenodo 23752541): two automatic loop labels disagree on 44.2% of 3,909 windows (p. 6). It agrees with C05-R4.

In the other abstracts I saw nothing that opposes a reason as it is worded now. That is abstract only, so it is not evidence, and those 15 rows stay open.
For the other 30 I found no open abstract or text. Two titles, C04-026 and C06-101, were not found by title in DataCite, Zenodo or a web search.
One recorded reason is wrong: C18-136 (Flexer and Grill 2016) is marked "paywall". Crossref lists it under CC BY; the publisher's page
refuses automated requests, so a person can open it.

## Exact changes proposed (nothing was edited)

**A. `docs/lab/paper/tools/build_sources.py`, list `CITED_ONLY`, after `Zhao2026failure`.** None of the five has an archived copy
in docs/lab/pdf. The copies I read lie in `C:/GIT/MidiGenesis-tmp/runs26-lit/dl/` under these names; they must be put in the
archive first. With them, the check's own function finds no problem in these rows, and a wrong hash gives five.

| key | id | file | sha256 | paper | cited_as |
|---|---|---|---|---|---|
| Ferraz2024decrim | arxiv:2410.06458 | arxiv-2410.06458.pdf | 7fe50e7c790cdaf61ba45ccb09b22b03a28d5617893a95430f23c353777dae84 | technical-report.md | Ferraz et al. 2024 |
| Harikumar2026plancompiler | arxiv:2604.13092 | arxiv-2604.13092.pdf | 21e296f797d130a59942c5b76721c9412727f30e7eaea5ff9023b0d65ae1d723 | technical-report.md | Harikumar 2026 |
| Pape2026silent | arxiv:2605.19537 | arxiv-2605.19537.pdf | bd9e522793859443a61100ee29fa7d7444511b0f1d0864196eb50e5981169609 | technical-report.md | Pape et al. 2026 |
| Row2026first | doi:10.5281/zenodo.25466276 | zenodo-25466276.pdf | 2adce19c3ca8a03783d15f974ba89838c92db849ca3033608621eaedb5648fac | technical-report.md | Row and Fazekas 2026 |
| Zhang2025divide | arxiv:2410.12207 | arxiv-2410.12207.pdf | d69b6a3f873a4aca67360912a022c6f6c94e616594f14b2edcdde3e459c76b6f | manuscript.md | Zhang et al. 2025b |

The numbers the papers take from Harikumar, Pape and Zhang, and the direction taken from Ferraz, are in these copies (p. 14 and 17; p. 5; p. 6; p. 23).

**B. `technical-report.md:517`.** The sentence on the polyphony metric is too flat, and does not say whose measure won.
- Old: "a common polyphony metric based on sounding notes did not follow 25 musicians' rankings of 15 four-part excerpts, while a
  measure of how independent the parts are did (Row and Fazekas 2026)"
- New: "a common polyphony metric based on sounding notes followed 25 musicians' rankings of four-part excerpts in chorales
  (correlation 0.70, five excerpts) but not in two groups of string quartets (-0.40 and -0.60), while the authors' own measure of
  how independent the parts are followed them in all three (Row and Fazekas 2026)"

**C. `technical-report.md:173`, after "(Sajjadi Mohammadabadi 2026, preprint)."** Add: "One study points the other way. With the same
tools, seven specialised agents scored higher than one agent for each of three Claude models when turning bills into XML (0.948
against 0.872, 0.954 against 0.922, 0.946 against 0.910). The split version also had more written steps, stored state and shorter
contexts, each setting ran once, and cost was not recorded (Bansal, Jindal and Wang 2026)."

**D. `manuscript.md:1586`.** Old: "Neither is about music (technical report Section 1.2)." New: "One study found the opposite: seven agents
scored higher than one with the same tools, at unrecorded cost (Bansal, Jindal and Wang 2026). None is about music (technical report Section 1.2)."
C and D need a bibliography entry and a cited-only or register row (doi 10.18653/2026.nllp-1.17 as our screening sheet gives it;
sha256 of the arXiv copy read: ea249f2aa2b44be2f83c2707b8bfb4aac39529a88640870040ba3d4b4c52e381). The same study belongs in C04.json as a contrary entry of C04-R1.

**E. `evidence/literature/C06.json`, `revised_claim` (copy in `assertionoutline.md:279`) and `gaps`.**
- Old: "nothing is shown about musical quality: it is untested in-domain, and in one adjacent text study"
- New: "nothing is shown about musical quality: a loop with a sound check is untested in-domain, one small preprint without such a check
  found that listeners preferred melodies revised with feedback on themes (72% of 180 choices, 3 songs), and in one adjacent text study"
- In `gaps`, old: "musical quality untested in-domain (adjacent:". New: "musical quality of a loop with a sound check untested in-domain (one preprint without one, Mnemotif 2026, favours feedback on 3 songs; adjacent:"

**F. `evidence/literature/C13.json`, `gaps`.** Old: "no symbolic per-piece metric-listener validation in the literature (per-piece
agreement shown only for audio evaluators)". New: "only two small symbolic comparisons of metrics with listeners at the level of excerpts
(Row and Fazekas 2026; Li and Liberman 2026), both with mixed agreement".

**G. `evidence/literature/C01.json:2691`, `gaps`.** Take "(e.g., Music Atelier, IJCAI 2026)" out of the list of works not read. It was read and later set aside.

**H. `manuscript.md:1822`.** Old: "The texts were not compared with newer versions." New: "For six works read in an older copy the published edition was open;
every number we use is the same there (2026-12-22, `research-review-audit/literature-leftovers-1222.md`). The other texts were not compared."

**I. Audit pages.** `rp-second-screening.md:85`: close the open note on 0.66 (footnote 25, p. 939). `rp285-citation-health.md:89`: "The other screen
hits are in the TSV" is not true; say "were not saved". `screening-redteam-C18.csv`, row C18-136: "paywall" should read "CC BY; publisher refuses automated requests".

## How sure

- **Checked twice** (read in the source, then found again by a separate text search or the check's own function): the numbers in points
  1 to 3 and the five rows in A.
- **Read once:** the six edition comparisons, footnote 25, Music Atelier's numbers by category, PAG-Agent.
- **One reader.** No second person judged what a source means for a claim.
- **Not planned:** Lajewska et al. (SIGIR-AP 2024, arXiv 2410.21529), found while looking for C12-R4: crowd workers noticed one-sided answers
  more easily than factual errors. It says nothing about stop messages, so C12-R4 stays as it is.
- **Not used:** OpenAlex. Its free daily budget was used up and the owner's key was not part of this task. So no new forward scan was made.
- **Not done:** no other forward search for papers against the claims; the 45 rows not read in main text; every page behind a paywall or bot check.

Downloads, hashes and scripts: `C:/GIT/MidiGenesis-tmp/runs26-lit/` (`dl/`, `SHA256SUMS`, `rowcheck.py`, `open49.json`). No PDF is in the repository.

# R181: proposed dated paragraph for RP-285 (for `research-review-audit/rp285-citation-health.md`, after "Not done")

Nothing below was written into the repository. Work tables: `C:/GIT/MidiGenesis-tmp/research-r/R181/`
(`lookups.tsv`, `r181-lookups.json`, `r181-forward.tsv`, `r181-forward-leads.tsv`, `r181-requests.log`, scripts).

## Second pass, 2026-12-24 (R181)

Metadata only: Crossref (bibliographic search and `updates:` notices), OpenAlex free tier without a key
(about 0.04 USD of the shared free daily budget; no key was made or used), the arXiv API, DataCite and a few publisher
pages. Only titles, first-author surnames and identifiers were sent. No full text was read and no PDF was saved.

- **Claims.** No counted claim changes. The 69 works of the 12-22 leftover rows (the 2 needs_check matches, the 21
  look-ups, the 8 identifier-less works, the 26 venue rows, the 3 numbers-against-VoR rows, the date and newer-version rows
  and the 23 retraction-gap rows) were looked up again. None is marked retracted in OpenAlex (46 records), and Crossref
  holds no update notice for any of the 17 DOIs asked. The 2 needs_check matches stay false matches. No new published
  version that the register lacks was found.
- **Venues.** One more counted venue is confirmed: 2505.00212 (Zhang et al., failure attribution) is in PMLR volume 267,
  the 42nd ICML (proceedings.mlr.press/v267/zhang25cq). Six counted venues stay open: Guo 2020 and Dai 2020 (CSMC-MuMe
  2020, no proceedings record anywhere), Peeperkorn 2024 (the ICCC 2024 proceedings are a single 246 MB PDF, not
  downloaded), Bouthillier 2021 (the MLSys 2021 site lists no papers without a script; its arXiv comment says only
  "Submitted to MLSys2021"), the CMMR 2025 paper 2511.19342 (only an author upload on Zenodo), and the AAAI 2027 demo
  2611.29225 (not yet published). dblp refused automated requests.
- **Identity and retraction gaps.** The Bernstein, Hadzilacos and Goodman book, Metastable Failures in the Wild (OSDI 2022)
  and the MEC 2019 abstract still have no index record, so they still have no retraction answer. Crossref's nearest hits
  for three identifier-less works are different papers (HotOS 2021 for the OSDI paper, VLDB 1975 for the 1976 lock
  paper, CiSE 2012 for the 2011 CDE paper); the register keeps the works it cites.
- **Numbers against versions of record** (SeraEdit, M6(GPT)3, eIT 2026): still open; the texts are closed or refuse
  automated reads. arXiv 2609.04217 still shows v1 dated 2026-06-25 with no comment; it stays uncounted and supplementary.
- **Forward-citation scan, logged.** For 303 of the 313 counted works with an OpenAlex id, every citing work published
  from 2026-11-15 on was listed (303 requests, 0 errors): 209 works have such citations, 5,745 rows in all, and every
  title is saved this time (`r181-forward.tsv`). A title screen for music together with LLM, agent or evaluation terms
  left 33 distinct works (`r181-forward-leads.tsv`); these are leads, not read. Closest to our design: "Verification Is
  the Hard Part: An Accountability Case Study of an Agent-Built DAW Bridge" (Zenodo 10.5281/zenodo.25394093, 2026-12-18,
  cites 2 counted works), Mnemotif (already reported on 12-22), "Beyond File-Level Splits: Rethinking Symbolic Music
  Evaluation via Multi-View Alignment" (arXiv 2611.28765, cites 3, for C13), "Towards Intelligent Instruments: From
  One-Shot Tools to Collaborative Music AI" (cites 3) and "Agent-as-a-Verifier" (arXiv 2611.34132, cites 2).

# R193: proposed dated paragraph for RP-285 (for `research-review-audit/literature-leftovers-1222.md`, after the 2026-12-24 R181 paragraph)

Nothing below was written into the repository. Work files: `C:/GIT/MidiGenesis-tmp/research-r/R193/`
(`screen.tsv`, `abstracts.json`, `r193_fetch.py`, `r193_screen.py`).

## Abstract screen of the 33 forward-citation leads, 2026-12-24 (R193)

The 33 title leads of the R181 forward scan were screened by abstract only. Abstracts came from OpenAlex without a key
(32 of 33; one request per lead, at most one per second); for the one left (W7214056961, SCORE, Expert Systems with
Applications) neither OpenAlex, arXiv nor Crossref holds an abstract, so it is judged on its title only and stays open.
Only identifiers were sent; no full text was read and no PDF was fetched. Against the counted claims C01-C20: no lead
counters a claim; 12 support one (mostly C13's wording that a single score is a diagnostic, not a quality measure:
psychometrics of listening items, split leakage, judge shortcuts, scorer-as-instrument, a proper score before it is used
as a reward); 6 limit one; 15 bear on none. The limits: "Toward Incremental Music Composition with a General-Purpose
Instruction LLM" (2026-11-26; base Llama 3.1 8B passes the ABC checker on 29.37% of states, 99.37% after LoRA) agrees
with C01's premise that untrained direct writing fails checks but shows fine-tuning as an alternative to an explicit plan
language, and is the closest work for C07's preservation invariants; IteraSong (already in the register) is a close
concurrent system for C07/C09 novelty wording; Agent-as-a-Verifier uses an LLM verifier rather than C06's sound
deterministic check; a coding-agent noise study and a position paper on real-time co-performing systems limit C06/C04
effect and scope wording. Four leads need a full read: the incremental-composition paper (C01, C07), "Verification Is the
Hard Part" (C05, C08; read-back against a live DAW caught a silent wrong-units defect), Agent-as-a-Verifier (C06) and
"Program Search Optimizes the Evaluator" (C13, C14; bears on optimising against our metrics). Mnemotif was already read
on 2026-12-22. No counted claim changes on abstracts alone; the four reads are open.

**Proposed outcome addition for RP-285:** "2026-12-24 (R193): the 33 forward leads screened by abstract (32 abstracts,
1 title only): none counters a counted claim, 12 support, 6 limit, 15 bear on none; 4 full reads open (incremental ABC
editing for C01/C07, DAW-bridge verification for C05/C08, Agent-as-a-Verifier for C06, proper scores for C13/C14)."

# R195: proposed dated paragraph for RP-285 (for `research-review-audit/literature-leftovers-1222.md`, after the 2026-12-24 R193 paragraph)

Nothing below was written into the repository. Work files: `C:/GIT/MidiGenesis-tmp/research-r/R195/`
(`reads.tsv`, the four PDFs and their text extracts, `r195_fetch.py`, `r195_get.py`).

## Full reads of the four forward leads, 2026-12-24 (R195)

The four leads that R193 marked for a full read were fetched as open-access full text (HAL, Zenodo, arXiv twice; one
request per second, identifiers only) and read in full. None counters a counted claim and no paper sentence must change.
"Toward Incremental Music Composition with a General-Purpose Instruction LLM" (HAL hal-05883447v1, to appear as an
ICAART 2027 short paper) is a later version of the counted arXiv 2609.34994 by the same authors, with the same 1,750
attempts and 29.37% to 99.37% admission. It supports C01's premise (the base model's strict success is 5.73%,
Table 2) and C07's existing wording that preservation was measured offline (Sec 3.1: checks run after generation;
committing only verified states is future work). It adds two limits: the base and adapted outputs came from different
serving paths with unfixed decoding, so the comparison is not paired (Sec 3.3), and fine-tuned inpainting strict
success is 77.03%. The counted numbers (72.05%, 97.98%, 8,886 of 9,043 bars) come from the arXiv version only.
"Verification Is the Hard Part" (Zenodo 10.5281/zenodo.25394093; workshop paper, CSCW 2026) is one author's
account of one FL Studio MCP bridge: read-back against the live DAW caught one silent wrong-units defect. That is weak
support for C05's observable-facts reason. It has no bearing on C08, because no file is exported or read back, and it
is not worth counting. Agent-as-a-Verifier (arXiv 2611.34132, NeurIPS 2026 workshop) limits C06 rather than
countering it. Its verifier is an LLM protocol, not a sound check. In the loop it raised one agent's success on three
benchmarks, with one run per arm and no resampling baseline, and it both verified failing and refuted passing
candidates (Sec 4.2, App F). Checking the delivered state rather than the agent's account (30 vs 24 of 36 pools) is
indirect support for C05. "Program Search Optimizes the Evaluator" (arXiv 2612.35195) supports C13's clause that
metrics can be exploited under strong optimisation. Five published searches moved toward an improper score's optimum
and away from the truth, and changing only the reward reversed this (Sec 5-6). It could be cited beside Gao et al.
2023a at manuscript line 410 (optional). It gives four checks, including a zero-parameter probe, that match the CHART
gameability check. It tests no Pareto selection, so C14 is context only. R193's C08 and C14 "supports" are corrected
to none.

**Proposed outcome addition for RP-285:** "2026-12-24 (R195): the 4 forward leads read in full: none counters a
counted claim, no paper sentence must change; HAL hal-05883447v1 is a later version of counted arXiv 2609.34994 (to
appear ICAART 2027, short paper; not a paired base/adapted comparison, Sec 3.3), to be noted in the C01/C07 link
entries; R193's C08 and C14 'supports' corrected to none."

# R213: proposed dated paragraph for RP-285 (for the end of `research-review-audit/literature-leftovers-1222.md`, after the 2026-12-24 R195 paragraph)

Nothing below was written into the repository. Work files: `C:/GIT/MidiGenesis-tmp/research-r/R213/`
(`r213-raw*.json` with every request and answer, `r213_lookup.py`, `r213_lookup2.py`).

## Last citation-health rest, 2026-12-24 (R213)

One metadata look-up per item: Crossref, OpenAlex without a key, the arXiv abstract pages (the arXiv API answered 429
every time) and the venues' own programme pages. Only titles, author surnames and identifiers were sent; no full text
was read and no PDF was fetched. No counted claim changes and no text contradicts one.

- **Venues, 3 of 6 resolved.** Guo et al. 2020 (arXiv 2010.06230) and Dai, Zhang and Dannenberg 2020 (arXiv 2010.07518)
  are on the CSMC-MuMe 2020 programme (2020 Joint Conference on AI Music Creativity, KTH) with their own paper files,
  `boblsturm.github.io/aimusic2020/papers/CSMC__MuMe_2020_paper_47.pdf` and `..._paper_32.pdf`. The titles there differ
  from the arXiv titles ("Symbolic music generation with tension control"; "Automatic Detection of Hierarchical Structure
  and Influence of Structure on Melody, Harmony and Rhythm in Popular Music"); the authors match, and Dai's arXiv comment
  names the same proceedings. There is no DOI or index record. Peeperkorn, Kouwenhoven, Brown and Jordanous 2024 (arXiv
  2405.00492) is on the ICCC 2024 programme, Paper Presentations 5, 21 June 2024,
  `computationalcreativity.net/iccc24/papers/ICCC24_paper_70.pdf`. **Not possible:** Bouthillier et al. 2021 (arXiv
  2103.03098). The three MLSys 2021 paper-list addresses return the same script page with no list, OpenAlex holds arXiv and
  HAL only, and the arXiv comment still says "Submitted to MLSys2021". Ebrahimzadeh, Bernardes and Stober 2025 (arXiv
  2511.19342) is also not possible. The arXiv comment says the paper was accepted at the 17th CMMR, 2025. Crossref has no
  record by title or author, OpenAlex has arXiv and a ResearchGate DOI only, and no venue site was found (one guessed
  address did not resolve). IteraSong (arXiv 2611.29225) is not possible yet: arXiv says "AAAI 2027 Demonstration
  Program (accepted)", and those proceedings are not out.
- **Works with no index record, 0 of 3 resolved.** The Bernstein, Hadzilacos and Goodman book (ISBN 0-201-10715-5),
  Metastable Failures in the Wild (OSDI 2022) and the MEC 2019 translation abstract: an OpenAlex exact-title search returns
  0 works for each. Crossref's nearest hits are other works (Bernstein and Goodman's articles and their 1980 report; the
  HotOS 2021 metastable paper). So no index can give a retraction answer. The book's author page, the USENIX page and the
  MEC page stay the identifiers, as on 2026-12-22.
- **SCORE, abstract resolved.** Crossref holds the abstract on the SSRN preprint record, 10.2139/ssrn.7506741 (posted
  content, same title and five authors as Expert Systems with Applications 10.1016/j.eswa.2026.135576). The paper reduces
  overthinking in large reasoning models by step-level reinforcement learning, with judge-model step rewards and length
  penalties. It bears on no counted claim, so R193's title-only "none" stands and the lead is closed. OpenAlex marks the
  SSRN copy as open, but it was not read; the abstract is enough for this screen.
- **Optional C13 citation.** arXiv 2612.35195, "Program Search Optimizes the Evaluator: Benchmark Scores Must Be Proper
  Before They Serve as Rewards", has one author, **Xuanrui Huang**. The arXiv abstract page gives `citation_author`
  "Huang, Xuanrui" and OpenAlex W7253993553 agrees. The entry would read: Huang, X. (2026), arXiv:2612.35195, beside Gao et
  al. 2023a at manuscript line 410. It is still optional and was not added.

**Proposed outcome for RP-285:** done, with the rest listed. See the ledger line.
