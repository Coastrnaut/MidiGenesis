# MG-307 Music co-creation research: musician agency, iterative generation and audition

Round 3 research note. Access date for every source: 2026-11-30. Validate with
`python -I scripts/round3_research_check.py --feature MG-307` (CTest `research.round3_mg307`).

## Scope and non-goals

Scope: primary empirical studies of people making music with generative AI, read for what they report about agency
and control, iterative generation and curation, audition and comparison, and ownership; each finding is turned into
a MidiGenesis design implication owned by Round 3 features (AI composer workspace MG-447..MG-466, candidate
comparison and audition MG-497..MG-511, provenance MG-467..MG-481).

Non-goals: no systematic literature review; no claim that these results transfer to MidiGenesis users; no
participant study of our own (owner decision); no artist imitation or copying of example songs in any "by example"
implication.

## Sources

| ID | Study | Venue | Verification |
|---|---|---|---|
| S326 | Huang, Koops, Newton-Rex, Dinculescu, Cai: AI Song Contest: Human-AI Co-Creation in Songwriting | ISMIR 2020 | full text (arXiv/ar5iv) |
| S327 | Louie, Coenen, Huang, Terry, Cai: Novice-AI Music Co-Creation via AI-Steering Tools for Deep Generative Models | CHI 2020 | abstract |
| S328 | Suh, Youngblom, Terry, Cai: AI as Social Glue | CHI 2021 | abstract |
| S329 | Frid, Gomes, Jin: Music Creation by Example | CHI 2020 | abstract |
| S330 | Newman, Morris, Lee: Human-AI Music Creation (perceptions and experiences of music creators) | ISMIR 2023 | abstract |
| S331 | Bougueng Tchemeube, Ens, Plut, Pasquier, Safi, Grabit, Rolland: Evaluating Human-AI Interaction for MMM-C | IJCAI 2023 | full text (arXiv HTML) |
| S332 | Louie, Engel, Huang: Expressive Communication | IUI 2022 | full text (arXiv preprint; published version not read) |

## Method

Each study was verified on 2026-11-30 through the DOI record (Crossref or OpenAlex abstract), the publisher or
proceedings page, and an open full text where one was readable as text (arXiv, ar5iv). ACM full texts and the
Zenodo PDF were not readable, so four studies are summarized at abstract level and their rows claim nothing beyond
the abstract. All content is paraphrased. Primary means the paper reports its own study data; surveys and position
papers were excluded. Details seen only in search-engine snippets are labelled unverified.

## Studies

| Source | Study | Method | Sample | Verification | Key findings | Limits | Design implications | Features |
|---|---|---|---|---|---|---|---|---|
| S326 | AI Song Contest 2020 | Post-contest survey of teams with inductive thematic analysis | 13 teams, 61 participants (team size 2-15, median 4) | full text | Teams split songs into parts handled by separate models and recombined them; they generated many samples, discarded most and edited the rest; steering was hard, so they used workarounds such as fine-tuning and priming | One self-selected contest, technically skilled teams, self-report, 2020-era models, no measured outcomes | Generate per track and section with recombination; support bulk candidates with fast audition and ranking; allow editing candidates before acceptance | MG-457, MG-497, MG-500, MG-456 |
| S327 | Cococo steering tools for novices | Needfinding study, then a summative user study of steering tools against a baseline | Summative N=21 (abstract); needfinding sample not stated in verified text | abstract | Novices were overwhelmed by output volume and frustrated by non-determinism; voice restriction, example-based and semantic sliders and multiple alternatives raised trust, control, comprehension, ownership and self-efficacy | Abstract level only; study design details unverified; novices; one chorale-style model | Scoped generation by track, voice and bar; a bounded, seeded set of alternatives side by side; semantic adjustment controls | MG-453, MG-457, MG-443 |
| S328 | AI as social glue | Qualitative lab study of pairs composing a short phrase with and without AI | 30 participants in 15 pairs (abstract) | abstract | AI helped set common ground, acted as a safety net that encouraged risk-taking, helped groups move past stalls and shifted collaborators' roles; it could also impede or alter social creativity | Abstract level; pairs only; short lab task; participant backgrounds unverified | Treat AI output as discardable drafts: draft branches, retained rejected candidates and approval before changes to accepted music | MG-369, MG-509, MG-454 |
| S329 | Music creation by example | Iterative design with studies at several design stages | 104 video creators across studies (abstract); per-study breakdown unverified | abstract | An example-driven regenerate-and-mix interface suited creators without audio-editing skills and gave insight into mixed-initiative creative interfaces | Abstract level; population is video creators needing background music, not composers | Let users condition on their own material (an existing section of the current song) and regenerate components partially; never imitate artists or copied songs | MG-453, MG-505 |
| S330 | Perceptions of music creators | Exploratory case studies with thematic analysis | not stated in verified text (six cases appears only in search snippets, unverified) | abstract | Reactions to AI music tools are polarized; the authors identify opportunities and challenges from creators' perspective and argue for a middle path of productive and ethical collaboration | Abstract level; small qualitative sample; roles and interview basis unverified | Let musicians choose per role and task what to delegate; show provenance on every AI contribution | MG-479, MG-471, MG-475 |
| S331 | MMM-C evaluation in a DAW | Mixed-methods field study over 4-5 weeks with SUS, adapted CSI, TAM and open questions | 18 composers (8 hobbyist, 10 professional) completed at least one task; CSI answered by 13 | full text | Usability was rated acceptable but ease of control was low while desire for more control was high; repeated regeneration, non-determinism and surprise were recurring themes; participants felt they kept authorship | Minimal one-parameter interface; single recruitment pool of vendor beta testers; modified CSI; inconclusive acceptance results; one DAW | Expose musically meaningful constraints (range, density, rhythm, harmony, tracks, bars) instead of one creativity knob; keep a persistent candidate history so re-rolls are cheap | MG-457, MG-363, MG-497 |
| S332 | Expressive communication | Within-subjects composer study (think-aloud, questionnaires, interviews) plus crowdsourced pairwise listener study | 26 composers (largely non-musicians); 20 crowd listeners rating 51 pairs | full text | Chunk-wise steering gave composers more ownership, control and efficacy than picking from random samples, and listeners judged steered pieces better at conveying the target; a stronger model helped independently | Mostly non-musicians; short solo piano; picture-card goals; preprint read, published text may differ | Section-by-section generation with choice and continuation; blind A/B audition kept separate from symbolic metrics | MG-375, MG-500, MG-502 |

## Synthesis

| Theme | Studies | Decision | Features |
|---|---|---|---|
| Agency and control through scoped steering | S327, S331, S332, S326 | Every AI request carries an explicit scope (tracks, bars, roles) and musical constraints; locks always apply; no single opaque creativity control | MG-453, MG-457, MG-443 |
| Iterative generation and curation | S326, S331, S327 | Generation produces a bounded, seeded set of candidates stored durably; re-generation is cheap and history is kept | MG-363, MG-457, MG-497 |
| Audition and comparison | S332, S326, S331 | Fast A/B audition of candidates, optionally blind, with symbolic metrics shown separately from listening | MG-500, MG-502, MG-501 |
| Ownership, delegation and provenance | S330, S328, S331 | Users choose what to delegate per role; every change shows its source; AI output stays a draft until approved | MG-471, MG-479, MG-454 |
| Editing rather than accept-or-reject | S326, S329, S332 | Candidates can be edited, partially accepted or used as the basis for a revision request | MG-456, MG-505, MG-508 |

## Limitations

- Seven studies, not a systematic review; four were verified at abstract level only.
- Populations differ from MidiGenesis's intended users (contest teams, novices, pairs, video creators, beta-testing
  composers, non-musicians); transfer is a hypothesis.
- Models in these studies are neural generators; MidiGenesis uses native algorithms and general-purpose language
  model providers, so results about model quality do not transfer.
- Search-snippet details are labelled unverified and are not used for decisions.

## Evidence status

No statement in this note is observed MidiGenesis user evidence. The findings come from other teams' studies of
other tools and people; the implications are design hypotheses that Round 3 features will test with automated
checks and an optional owner walkthrough, reported separately.
