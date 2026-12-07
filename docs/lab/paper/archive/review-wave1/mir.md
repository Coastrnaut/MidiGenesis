# RP-179 referee report: MIR (field id `mir`)

Simulated review (RP-179, task T006). This is not a real peer review.

## Reviewer and venue lens

I review as a senior ISMIR / TISMIR / IEEE TASLP referee in symbolic music generation and music information retrieval.
My questions: do 2024-2026 music-trained or long-form symbolic generators weaken the case for explicit upper layers;
which baselines are missing; how far objective metrics agree with listeners; whether procedural engines versus learned
models is a fair comparison; how strong the long-range structure evidence is; how thin the album-level literature is;
and whether theory-based metrics assume Western tonal music.

## Claims covered

C01, C02, C03, C13, C15, C16, C17, C18 (spec Clarifications). Read in `assertionoutline.md`, `lit/C*.json` (links),
manuscript Abstract, sec 1, 2.1, 2.4, 2.6, 5.2, 5.3, 5.6-5.8, 7, 8, 9, 10.

## Summary

The eight claims in my area are argued from the literature, not from the paper's experiments. The manuscript says so
plainly (sec 1: the reasons "are not evidence that it works"; sec 9). Successive red teams have narrowed the claims,
and most objections an MIR referee would raise are already conceded in the text. Four points remain:

1. **Dated comparators for long-range structure (C17-R1, C02).** The counter-case rests on 2018-2021 generators. The
   2025-2026 comparator for an LLM-written section plan is a learned full-song model given a form or section layout.
   New results support R1: unconditioned models still fall short of real recurrence (PhraseLDM SRS 0.161 vs 0.444;
   SFS flat SI16+ 0.041 vs 0.330; Aria returns to a theme in 33% of judgements). They also show that a layout handed to
   a learned model recovers part of the gap.
2. **Structure measures and rated quality come apart** in new symbolic listening data. In SFS the flat model was rated
   higher on overall quality (3.36) than structure-conditioned models (3.14, 3.02) despite far lower long-range
   structureness. In Aria-Structure a reliably returning method won only half its comparisons. This strengthens C13
   and the conformance caveats of C15 and C17, and the paper should cite it.
3. **Tonal scope is unstated.** Chord-tone, consonance, key-profile, scale-share and interval-motif measures assume
   12-tone equal temperament and major/minor tonality. The field's data and research base is about 86% Global North by
   dataset hours. C15's "human-referenced" bands are calibrated on MidiGenesis output.
4. **C18 is a design proposal.** No reason concerns generated music, and no album plan has been run.

## Strengths

- Candid scoping: the manuscript separates design rationale from evidence (sec 1), lists claims not made (sec 9) and
  records each claim's strongest counterevidence.
- C01 is scoped to general-purpose LLMs and concedes MusicRLVR, Text2midi and NotaGen: the comparisons a referee
  would otherwise demand.
- C13 concedes system-level metric-listener agreement and draws the right line: system ranking does not license
  per-piece judgement, which is how MidiGenesis uses its metrics.
- X6 reports metric failures (two misassigned, one velocity-invariance failure), not only passes.
- C03-R1 and C16 concede that properties held by construction make conforming metrics rule checks.

## Major objections

**mir-01 (C17-R1; missing comparison; prior: answer insufficient).** R1 is supported only by 2018-2021 generators.
Newer full-song work (all read in full) adds the following.

- Unconditioned learned models still miss long-range recurrence:
  - PhraseLDM (Ou and Wang 2025, preprint, Table 5): SRS 0.161 vs 0.444 for real songs.
  - SFS (Chen, Tan and Yang 2025, NeurIPS workshop, Table 1): flat model SI16+ 0.041 vs real 0.330.
  - Aria-Structure (Soatto et al. 2026, preprint, Table 1): the base Aria model returns to an opening theme in 33% of
    24 human judgements.
- A layout given to a learned model recovers part of the gap without an LLM plan:
  - SFS reaches SI16+ 0.111 with a given structure (WholeSong 0.086).
  - PhraseLDM length accuracy rises from 95% to 100% with a section layout.
  - Hierarchical anchored generation reaches MOS 3.02 vs 3.31 for ground truth at 2 minutes (Cao et al. 2026,
    Findings of ACL).

The prior answer (assertionoutline.md C17-R1 and its Counterargument) is right in direction. It is insufficient
because the 2024-2026 structure-conditioned comparators appear only as Museformer. *Proposed answer: defend and
update.* Add the 2025-2026 figures and state that a plan is one coordinating mechanism among structure-conditioned
learned models, not one shown to beat them.

**mir-02 (C13-R1, also C15-R3 and C17; construct validity; prior: already answered).** New symbolic listening data
show structure measures and rated quality coming apart.

- SFS: the flat model had the lowest SI16+ (0.041) and the highest rated overall quality among generated sets (3.36 vs
  3.14 and 3.02; 44 respondents, 16 songs).
- Aria-Structure: an offline return metric tracked human return judgements (Spearman 0.84 over 7 methods), yet static
  guidance returned reliably and won only about half its comparisons.
- PhraseLDM: SRS rose to 0.273 in the variant with 55% memorised samples.

The direction is conceded (C13 Counterargument; C15 MeloForm; manuscript sec 7). The symbolic listening evidence is
missing, and it bears on how X6's structure and recurrence passes are read. *Proposed answer: defend* by citing these
studies under C13-R1 or C15-R3.

**mir-03 (C01; framing; prior: already answered).** Restricting the comparator to LLMs without music training looks
to an ISMIR referee like choosing the weakest baseline. Music-trained generators are the field's reference point and
learn new controls with modest fine-tuning. MotiGen (Yang et al. 2026, preprint, Table 1) makes a prompted motif
appear in 92.3% of pieces against a 36.8% base rate, while naive prompting of an untrained control line is ignored.
The concessions in C01 and C03 cover the substance. *Proposed answer: narrow.* State that the comparator class
follows from the project's exclusion of music-trained models, not from evidence that plans beat them.

**mir-04 (C15, also C13; construct validity; prior: new).** All pitch measures in C15, and those C13 discusses,
presuppose 12-tone equal temperament, major/minor tonality and chord-labelled harmony. Only tempo (C16-R4) cites
non-Western repertoire. Mehta et al. (AIES 2026, read in full) report the field's skew: about 86% of dataset hours and
over 88% of researchers focus on the Global North, and about 51% of surveyed papers are symbolic. C15's target bands
are calibrated on MidiGenesis output. *Proposed answer: narrow* with an explicit repertoire-scope sentence in C13 and
C15.

**mir-05 (C18; framing; prior: answer insufficient).** Every C18 reason shows only that counterparts of album
properties are measurable in real collections (audio production similarity, folk and opera recurrence, small order
effects, near-verbatim duplicate screens). None concerns generated albums. RQ18 has not run, and the album layer
post-dates the pin. My keyword search (99 hits) found no generative album study. The C18 Counterargument concedes
that it "is not a supported capability" but keeps it as a claim. *Proposed answer: drop.* Move C18 to future work as
a design proposal and keep its links as background.

## Minor objections

- **mir-06 (C15-R2; method; new).** Motif-recurrence counts need a chance base rate. Common motifs appear without any
  prompt in 36.8% of pieces (MotiGen). Report motif_recurrence on unplanned output from the same engines.
- **mir-07 (C15-R3 / C17-R2; already answered, supporting evidence).** On folk corpora, most long-context gain is
  exact copying of expanded repeat signs: a copy baseline recovers 94% of it, against a 9% total gain on MAESTRO
  (Fathi 2026, preprint). Recurrence on rendered scores partly measures the representation. Cite this beside the
  upper-bound caution.
- **mir-08 (C17; already answered in sec 10).** No long-range structure measure (SI16+, SSM section recurrence) was
  computed on realised plans, including X8's 183, against a human reference. This needs no provider spend. State the
  gap in sec 8.
- **mir-09 (sec 5.8 / abstract; already answered in sec 5.8 and 7).** The abstract's key comparison (23 and 13 of 30
  vs 20) is declared metadata. Put the "key not estimated from the notes" caveat in the same sentence, or replace it
  with a key-finder estimate and its accuracy.
- **mir-10 (C16, also C18; framing; new).** The claim texts mix literature findings with implementation details
  (PATCH VELOCITY, a 0.01 BPM tolerance, a +-10% warning, MG ids). Move those to sec 3.7 or Appendix E and keep the
  literature-supported assertion.
- **mir-11 (C13-R1; supporting evidence; new).** Kumar et al. (NLP4MusA 2026): adapting an 8B LLM to ABC, perplexity
  ranked ChatMusician and SFT well and DPO worse, while FMD showed no clear trend. The authors call symbolic metrics
  possibly insufficient or incomplete. Optional indirect citation.

## Questions to the authors

1. Will key adherence be estimated from realised notes, with a stated key-finder accuracy?
2. Can X6 and X7 add outside references: a genre-matched human corpus, a random-pitch floor and a
   structure-conditioned learned generator?
3. Which of the 110 metrics presuppose 12-tone equal temperament, major/minor tonality or a 4/4 grid, and which
   genres does the system support?
4. Can SI16+ or an SSM section-recurrence score be reported on MidiGenesis and X8 output against a human reference?
5. Is C01's comparator restriction a finding or a project constraint?
6. Will RQ18 (album) run before submission? If not, why keep C18 as a claim?
7. What is the chance rate of a planned motif's interval pattern in unplanned engine output?

## Grade proposals (A-D rubric, spec Clarifications)

| Claim | Grade now | After the proposed answer | Reason |
|---|---|---|---|
| C01 | C | C | Two preprints, mechanisms not isolated, compiler advantage untested; concessions leave mainly design rationale |
| C02 | B | B | Few unreplicated studies vs one or two flat baselines; answered by narrowing; SFS fits as a caution |
| C03 | C | C | Hold-by-construction is a design property; complementarity with LLMs untested |
| C13 | D | B | Unstated tonal scope (mir-04); otherwise indirect but answered, and strengthened by new evidence |
| C15 | D | C | Tonal assumption unstated; bands calibrated on own output |
| C16 | B | B | Settable and measurable holds by construction and for learned models; text needs separating (minor) |
| C17 | C | C | R1 dated (mir-01); the plan's own benefit untested even after the update |
| C18 | D | C (if relabelled) | No generative evidence; no album plan run; better moved to future work |

## Recommendation

Major revision, with narrow changes. The paper's own claims (sec 9) are safe. The changes:

- update C17-R1 with 2025-2026 evidence;
- cite the new structure-versus-quality listening results;
- state the tonal and repertoire scope of the pitch metrics;
- state that C01's comparator restriction is a project constraint;
- move C18 to future work.

## Search record

- **Tool:** `tools/oa.py --who mir`, run from docs/lab/paper. 29 OpenAlex calls: 13 lookups (free), 12 cites
  filters, 4 keyword searches; 0 refusals. Reviewer spend **0.0052 USD** (`oa.py budget`: per_caller mir 0.0052; pass
  total 0.026 at the time of the check). Three filter calls were wasted: a cp1252 console encoding error lost their
  printed output, before I switched to `python -I -X utf8`. Two later free lookups after the budget check (W4405095107,
  W7166889606) confirmed the Missing Melodies DOI and the Anchored Cyclic venue.
- **Chase seeds (cites, newest first, 25 per page):**
  - Yang and Lerch 2018, W2898827701
  - Dai et al. 2022, W4294534055
  - WholeSong 2024, W4397028279
  - MuseCoco 2023, W4379251846
  - Frechet Music Distance 2024, W4405300913
  - Jazz Transformer 2020, W3173531154
  - Yin et al. 2022, W4283077020
  - Theme Transformer 2022, W3213549365
  - MorpheuS 2017, W2744457411
- **Keyword searches:**
  1. "large language model song structure planning symbolic music generation"
  2. "objective metrics correlation human ratings symbolic music generation"
  3. "album generation track coherence music sequencing generative" (99 hits; no generative album study)
  4. "long-term structure evaluation generated symbolic music self-similarity"
- **Read in full** (downloads and pdftotext under `out/rp179/mir/`):
  - arXiv 2510.05881, 2512.11348, 2612.00553, 2610.02837, 2609.32788, 2604.05343, 2511.07268, 2611.28765
  - AIES Missing Melodies (OJS PDF)
  - NLP4MusA 2026.5
- **Read but not listed:**
  - 2511.07268 (Lehmkuhl et al.) is already counted under C13.
  - 2611.28765 (work-level split leakage) does not bear on my claims.
- **Not read** (no candidate claims a finding from them): MU-DiT (no open-access text), Whole-Piece Training
  (2602.19816), RPPNet (2607.19776) and "Motifs, Phrases, and Beyond" (already in the C02 files).
