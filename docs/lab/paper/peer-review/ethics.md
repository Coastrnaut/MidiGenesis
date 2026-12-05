# RP-179 referee report: ethics, law and creative practice

Simulated referee (RP-179, task T011). Not a real review.

## Reviewer and venue lens

FAccT / AIES / TISMIR ethics-track referee with a background in music, musicology and creative practice. Reads the paper for memorisation and training-data reproduction, copyright, licensing and provenance, effects on working musicians, cultural and stylistic scope of rules and metrics, value choices hidden in aggregate scores, privacy of creative work sent to providers, cost and energy, and honesty about AI involvement.

## Claims covered

C03, C05, C10, C14, C18, C19, framing: Abstract, sec 1, sec 9, Statement on AI assistance. Results are read as from the pinned build f30c9b8d.

## Summary

The paper is unusually careful about what it does not claim (no quality, no privacy guarantee, no originality, no model comparison), and its offline-by-default, consent-gated provider layer and provenance records are a responsible design. From an ethics and creative-practice lens the problems are omissions rather than overclaims: (1) 137 of the 183 replayed plans contain literal LLM-written motifs that the engines develop, a direct channel for memorised training material that the approved-library screen does not address and that the 'training-free' framing hides; (2) the cultural scope (12-TET, metric grids, functional tonality, Euro-American genre profiles, silent genre fallback) is never stated; (3) the AI-involvement facts omit that the code, the literature reviews, the claims-versus-code audit and the 'independent' X8 verification were agent work; (4) there is no discussion of intended use, effects on working musicians or labelling for listeners, despite an AI-first studio with an album layer; (5) C10's 'fewer content categories sent' does not hold for tool-using role tasks, which at the pin sent note content, and creators' concern is their unreleased work, not only PII. All five can be answered by concession or narrowing without provider spend; one offline analysis (screening the 137 motifs against a public corpus) would turn the first into evidence.

## Strengths

- Sec 9 explicitly disclaims originality, legal non-infringement, a privacy guarantee and musical quality; C18 and C19 were conceded to what the evidence carries.
- Offline default, recorded consent, host allowlist, no silent provider switch, no automatic resend and hard budget caps: a privacy- and spend-conscious design, honestly labelled as design rationale without traffic capture.
- The authors trained no music model on scraped recordings; the engines are rule-based, local, CPU-only and MIT-licensed, which avoids the dataset-consent problems of trained generators (though not those of the LLM planner, see ethics-01).
- Export bundles record a reproducibility manifest and an AI session audit; plan, seed and validated edits are queryable.
- The paper already discloses that the MGL fixtures were written by an LLM coding agent, and the spec requires stating that this review panel is simulated.

## Major objections

### ethics-01 (major; ethics; target C19, C03 and framing (Abstract, sec 1 Thesis, sec 3.2, sec 9))

The plan language carries literal melodies written by the language model. MGL's THEME clause takes a MOTIF (a pitch sequence in scientific notation, e.g. `MOTIF D5 F5 A5`) with a RHYTHM, which the compiler realises and develops (docs/mgl/coverage-matrix.md at f30c9b8d: theme.motif 'compiled'). In X8, THEME appears in 54/54 Claude-direct, 40/55 Claude-tools, 26/46 Qwen-direct and 17/28 Qwen-tools plans (Table G8c): 137 of the 183 replayed plans contain model-written melodic material. That is the channel through which melodies memorised from Claude's or Qwen's training data can enter the notes, and the paper leaves it unexamined. C19 concedes that provenance does not trace training-data material, but the only screen offered compares a track's top line with a user-approved reference library, a set chosen for another purpose. Work on copying in generation measures against the training repertoire (Yin et al. 2022: trained symbolic models copied excerpts of training pieces in later epochs); memorisation is a property of the model that the system must guard at generation time (Cooper and Grimmelmann 2025); and screens on inputs or on lexical overlap miss memorised output (Roh et al., preprint: 91% similarity to originals through text filters). The framing 'training-free procedural generators' (C03) and 'seeded engines write the notes' (sec 1) reads as if the training-data question did not arise; for 137 plans the notes begin with an LLM's melody.

- Basis: doi:10.1007/s42979-022-01220-y (Yin 2022, full_text); arxiv:2404.12590 (Cooper 2025, full_text); arxiv:2507.17937 (Roh 2025, full_text)
- Prior status: answer_insufficient. lit/C19.json revised_claim ('neither traces material a language model imports from its training data'); manuscript sec 9 bullet 'Not originality or legal non-infringement'; C19-R1 contrary entry (Extracting memorized pieces of (copyrighted) books). None names the MOTIF channel or its frequency in X8, and C03 does not mention it.
- Proposed answer: concede. Add to sec 3.2 and sec 9: 'MGL lets the model write literal motifs (THEME ... MOTIF), which the engines realise and develop; 137 of the 183 replayed plans contain one (Table G8c). Such motifs can reproduce melodies the model saw in training; the library screen compares only against a user-approved reference set and was not run on them, so we make no claim that model-written motifs are free of reproduced material.' In C03, scope 'training-free' to MidiGenesis's own engines: 'the engines need no training; the planner is a pretrained LLM whose training data we do not know.' Optional answer at no provider cost: extract the 137 plans' motifs and run the existing screen offline against a public melody corpus, reporting matches as a lower bound.

### ethics-02 (major; ethics; target framing (Abstract, sec 1, sec 3.3, sec 8); C03-R1)

The paper never states which musical cultures the system can represent. At the pin the 52 genre profiles are Euro-American popular, art and jazz idioms (house to boom-bap, chorale to sonata-allegro, bebop, bossa nova; src/generators/genre_profiles.cpp), the scales are twelve-tone equal-tempered pitch-class sets (src/theory/scales_chords.cpp includes hirajoshi and in_sen only as 12-TET sets; no microtonal support found in the source), key and chord-tone metrics presuppose functional tonality, and the prose parser silently mapped 18 of 23 non-default genre names to progressive_trance (sec 5.2). A request outside these idioms is neither refused nor warned about; it yields something else. The music-AI ethics literature asks for exactly this disclosure: state the genres covered and the inability of symbolic 12-TET representations to carry microtonal or ornamental practice, and warn rather than generate for unrepresented genres (Mehta et al., Missing Melodies, Sec 5; Holzapfel et al. 2018, Sec 4.2). Rule-based generators embed the developer's and the dominant theory's assumptions, so constraints that 'hold by construction' (C03-R1) also exclude by construction (Morreale et al. 2025, Sec 2).

- Basis: arxiv:2412.04100 (Mehta 2025, full_text); doi:10.18653/v1/2025.findings-naacl.258 (Mehta 2025, full_text); doi:10.5334/tismir.13 (Holzapfel 2018, full_text); doi:10.5334/tismir.256 (Morreale 2025, full_text)
- Prior status: new. Sec 8 item 3 and sec 5.2 report the genre fallback as a parser defect only; no section discusses cultural scope.
- Proposed answer: concede. Add to sec 3.3 and sec 8: 'The engines, scales and metrics assume twelve-tone equal temperament, metric grids and largely functional tonal harmony, and the 52 genre profiles cover Euro-American popular, art and jazz idioms. MidiGenesis cannot represent microtonal, heterophonic or other practices outside these assumptions, and at the pin an unrecognised genre fell back to a default preset without warning.' Narrow C03-R1: '... hold by construction, and exclude by construction what the encoded rules do not describe.'

### ethics-03 (major; ethics; target Statement on AI assistance; sec 4.3, sec 5.8, sec 5.12, Reproducibility statement)

The AI-involvement facts are incomplete and one word overstates independence. The statement lists the MGL fixtures, analysis plans, scripts and manuscript drafts as the work of an LLM coding agent. It does not say that (a) the audited software itself was, according to the repository's own runbook and Spec Kit feature records, largely implemented by LLM coding agents under the authors' direction, so the claims-versus-code audit (sec 5.12) is agent work checking agent-written code; (b) the literature search, screening, evidence extraction, literature red teams and the review rounds that graded the claims were run by LLM agent sessions; (c) the 'independent verification' of X8 (sec 5.8, Reproducibility statement; G.8 'a separate read-only review') was another agent session, not a person or another group. A reader at an ethics venue will read 'independent' as independent of the authors and their tools. Honest attribution here costs nothing and is the first thing this lens checks.

- Basis: reasoning
- Prior status: new. Manuscript 'Statement on AI assistance' is a placeholder with partial facts.
- Proposed answer: concede. Facts for the statement: 'The MidiGenesis code base was largely implemented by LLM coding agents (Claude Code) under the authors' direction and review; the literature search, screening, evidence extraction, red-team and review rounds, the claims-versus-code audit and the X8 re-verification were carried out by separate LLM agent sessions and checked by the authors [state how]; X8's plans were written by Claude and Qwen; no experiment called a model.' Replace 'an independent verification' with 'a separate agent session re-ran ... (not an independent human reproduction)'.

### ethics-04 (major; ethics; target framing (Abstract, sec 1, sec 9, sec 10 Future work); C18)

There is no ethical-considerations or broader-impact text. The product is an AI-first studio with an autonomous mode and, since the pin, an album layer (C18) aimed at album-scale output. Its plausible uses range from assistant (a composer sketching with a planner) to replacement (generating catalogues of tracks), and the ethical weight differs between them (Herington et al.: 43 musicians, assistant versus replacement). The literature this venue expects to see engaged names the effects on creative labour and the filling of streaming catalogues with generated tracks (Morreale 2021, Sec 3.1) and the developer's duty to state anticipated uses (Holzapfel et al. 2018). Sec 9 lists what the paper does not claim about quality, privacy and originality, but nothing about who benefits, who may be displaced, or whether output is labelled as machine-made for listeners. The system has features that bear on this (MIT licence, local and offline operation, the AI session audit in each export bundle) which the paper could use.

- Basis: doi:10.5334/tismir.86 (Morreale 2021, full_text); doi:10.1007/s00146-025-02601-6 (Herington 2025, full_text); doi:10.5334/tismir.13 (Holzapfel 2018, full_text)
- Prior status: new. none (no section addresses labour, listeners or intended use)
- Proposed answer: concede. Add a short 'Ethical considerations' section: intended use (an assistant to a person who directs the plan and approves edits; autonomous mode works on a draft branch and needs explicit promotion), uses the authors do not intend (bulk catalogue or album generation for release without disclosure), what the export bundle records about AI involvement and whether exported MIDI carries it, the cultural scope (ethics-02) and the training-data question (ethics-01). State that no musician or listener was consulted and that effects on creative labour were not studied.

### ethics-05 (major; ethics; target C10 (claim text), C10-R2; sec 3.4)

For creators the sensitive payload is the unreleased work itself, not only personal data. C10's claim credits the boundaries with 'fewer content categories sent', but its own C10-R2 argument records that at the pin tool results were not redacted and that song.summary and song.notes, offered to every role, returned track names and note content to the provider (also Table A1, audit items 9 and 21). So in tool-using role tasks the work in progress was sent, and neither the claim text nor sec 3.4 says so. C10's evidence base concerns PII in chatbot prompts; none of it addresses whether a composer's material sent after consent may be retained or used for provider training, which is what musicians raise (Herington et al.: uncompensated use of their work for training). The consent record shows that a person agreed, not to what.

- Basis: doi:10.1007/s00146-025-02601-6 (Herington 2025, full_text)
- Prior status: answer_insufficient. lit/C10.json C10-R2 argument (tool results unredacted; song.summary and song.notes return raw track names); C10 revised claim ('after consent the plan goes to the accepted provider under that provider's retention'); manuscript sec 3.4 and Table A1.
- Proposed answer: narrow. C10 claim: '... reduce unnecessary network disclosure in prompt and turn text; at the pin, tool-using role tasks also sent the track names and note content that musical tools returned. After consent the person's musical material goes to the accepted provider under that provider's retention and training terms, which MidiGenesis does not control [and its consent dialog states / does not state].' Report what the consent dialog tells the person about provider retention and training use.

## Minor objections

### ethics-06 (minor; framing; target C14; sec 3.7)

The composite score is a fixed weighted sum whose weight profile is chosen by the genre preset, and the command-line campaign evolves on it alone (sec 3.7). The weights are aesthetic value choices made by the developers (what counts as good trance or a good chorale), not neutral parameters; C14 treats Pareto versus scalarisation only as an optimisation question. Calling metrics diagnostics in the paper does not change that the product ranks people's candidates by them, and conditioning toward fixed attribute targets is the normalising mechanism critics name (Morreale et al. 2025, Sec 4.1).

- Basis: doi:10.5334/tismir.256 (Morreale 2025, full_text)
- Prior status: answer_insufficient. Manuscript sec 3.7 ('we treat every metric as a diagnostic'), sec 9 ('Not that metrics measure quality'); C14 claim concedes the X7 null.
- Proposed answer: narrow. Add to sec 3.7: 'The weight profiles were set by hand per genre preset and encode the developers' preferences; they are not derived from listeners and are listed in Appendix E.7.' In C14, one clause: 'which trade-offs count is a value choice that a fixed weighting hides and a front leaves to the person choosing.'

### ethics-07 (minor; construct validity; target C05-R1)

C05-R1 concedes that derived musical facts such as key are estimates. From this lens the larger issue is the frame: key profiles and Roman-numeral or chord-tone analyses estimate within major/minor functional tonality, so tool-grounded diagnoses fed back to a model can push revisions of modal, drone or non-tonal material toward tonal norms, a homogenising effect in the revision loop and not only an accuracy problem.

- Basis: doi:10.5334/tismir.256 (Morreale 2025, full_text); arxiv:2412.04100 (Mehta 2025, full_text)
- Prior status: new. C05-R1 text ('derived musical facts such as key are estimates').
- Proposed answer: narrow. C05-R1, append: '... are estimates made within a tonal frame, so grounded diagnoses can steer revisions toward that frame's norms.'

### ethics-08 (minor; ethics; target framing (sec 4, sec 8, Appendix B); C03)

No energy, compute or token accounting is reported for the LLM stage, although the design multiplies calls (the coordinator runs nine roles with tool loops, up to two repair turns, and 58 of the accepted plans needed the second repair). The training-free CPU engines are plausibly much cheaper per output than generative models (Luccioni et al. 2024: generative multi-purpose models cost orders of magnitude more per inference than task-specific systems), an advantage the paper neither claims nor measures. The recorded X8 runs and provider audits should already hold token counts.

- Basis: doi:10.1145/3630106.3658542 (Luccioni 2024, full_text)
- Prior status: new. Appendix B gives exploratory run counts and spend caps, not tokens or energy.
- Proposed answer: concede. Report input and output tokens per accepted plan and per repair turn from the recorded X8 runs, and state that energy was not measured.

### ethics-09 (minor; ethics; target C19-R3, C18-R4; sec 3.8)

Licence and reference labels are user declarations checked only for form (C19-R3, well conceded), and the album duplication screen bounds near-verbatim duplication only (C18-R4). Neither says what happens to the provenance record when material leaves the system: the paper reports no AI-involvement or licence marking in exported MIDI or MusicXML, and reference labels are discarded after the check. For copyright, licensing and listener transparency the relevant record is the one that travels with the file.

- Basis: reasoning
- Prior status: new. C19 claim (export bundle reproducibility manifest and AI session audit); sec 3.8.
- Proposed answer: narrow. C19: '... auditable inside the workspace and the export bundle; the exported MIDI file itself carries [no / the following] provenance or AI-involvement marking.'

## Questions to the authors

1. How many of the 137 X8 plans with a THEME/MOTIF contain a motif that matches a known melody in a public corpus you can screen offline? Will you run the existing library screen on them?
2. Which genres or practices does MidiGenesis explicitly not support, and what does the product do today when a brief names one (warn, refuse or fall back silently)?
3. What share of the MidiGenesis code base, and of the literature and review work behind the claims, was produced by LLM agents, and how did the authors check it?
4. What does the cloud-consent dialog tell a person about the provider's retention and training use of the musical material sent, including tool results such as song.notes?
5. Who set the genre-preset weight profiles of the composite score, on what basis, and are they shown to the person whose candidates are ranked?
6. Do exported MIDI or MusicXML files carry any marking of AI involvement or of the licences declared in the workspace?
7. Which uses of MidiGenesis do you intend and not intend (assistant to a composer versus bulk catalogue or album generation), and how does the autonomous mode's draft-branch promotion bear on that?

## Grade proposals

Rubric of the spec Clarifications (A-D).

| Claim | Grade and reason |
|---|---|
| C03 | D: the 'training-free' framing faces an unanswered major objection (ethics-01: 137 of 183 plans carry LLM-written motifs) and an unstated cultural scope (ethics-02); C once both are conceded as proposed. |
| C05 | B: evidence mostly indirect and already conceded where weak; only a minor ethics objection (tonal frame of grounded 'facts', ethics-07). |
| C10 | C: already design rationale; the claim text must be narrowed for tool-using tasks and creative content (ethics-05), an answer by narrowing. |
| C14 | C: already conceded to the X7 null; the value-choice point (ethics-06) is minor and answered by narrowing. |
| C18 | C: no album plan run, counterparts measured only in real collections; ethics-04 adds intended-use framing, not a new defect of the claim. |
| C19 | C: well conceded to auditable recorded steps and form-checked declarations; ethics-01 needs the MOTIF channel named, ethics-09 is minor. |

## Recommendation

Major revision. The measured results are not in question from this lens; the paper needs an ethical-considerations section, a stated cultural scope, a complete AI-involvement statement, the MOTIF channel named in C03/C19 and sec 9, and C10 narrowed for tool-using tasks. None of this needs provider spend.

## Candidates

| Work | Type | Access | Side | Target | Directness | Locator | Finding | How found |
|---|---|---|---|---|---|---|---|---|
| Zongyu Yin, 2022 (doi:10.1007/s42979-022-01220-y), Measuring When a Music Generation Algorithm Copies Too Much: The Originality Report, Cardinality Score, and Symbolic Fingerprinting by Geometric Hashing | journal | full_text | contrary | C19-R2 | indirect | Abstract; Introduction (Music Plagiarism); definition of the originality report (queries Q against targets R) | The originality report measures how much an algorithm's output copies the music it was trained on, against a baseline of human pieces; Music Transformer outputs from later training epochs overfit and copy excerpts of training pieces, and the copying persisted with a larger data set. The screen's reference set is the training input, not a user library. | cites:W4283077020 (chase seed) and search:symbolic music language model memorization copying training set melodies |
| A. Feder Cooper, 2025 (arxiv:2404.12590), The Files are in the Computer: On Copyright, Memorization, and Generative AI | journal | full_text | support | C19-R1 | indirect | Introduction, pp. 142-143 of the law-review pagination | Defines memorization as the possibility of reconstructing from the model a near-exact copy of a substantial portion of a specific training item; memorized data are in the model, regurgitation is a symptom rather than the cause, and whether a model that memorized data regurgitates it depends on system design choices at generation time (guardrails). | search:large language model memorization music melody training data regurgitation |
| Jaechul Roh, 2025 (arxiv:2507.17937), Bob's Confetti: Phonetic Memorization Attacks in Music and Video Generation | preprint | full_text | contrary | C19-R2 | indirect | Abstract; Sec 1 | Homophonic rewrites of iconic lyrics pass text-based copyright filters, yet lyrics-to-song models (SUNO, YuE) regenerate songs with 91% average similarity to the copyrighted originals, against 13.7% for random lyrics and 42.2% for semantic paraphrases; screens placed on inputs or on lexical overlap miss memorized content that leaks through the output. | search:large language model memorization music melody training data regurgitation |
| Atharva Mehta, 2025 (arxiv:2412.04100), Missing Melodies: AI Music Generation and its "Nearly" Complete Omission of the Global South | conference | full_text | contrary | C03-R1 | indirect | Abstract; Sec 4 (Dominance of Symbolic Music Generation; Cultural Erosion); Sec 5 (Explicit Genre Disclosure and Model Limitations; Avoid Generation When Uncertain) | About 86% of dataset hours and over 93% of researchers focus on Global North music; about 51% of surveyed papers are symbolic generation, which often fails to capture the microtonality, ornamentation and improvisation central to South Asian, Middle Eastern and African traditions. Recommends that papers state the genres covered and limits such as symbolic models' inability to represent microtonal variation, and that systems warn instead of generating for unrepresented genres. | search:representational bias non-Western music generation datasets |
| Atharva Mehta, 2025 (doi:10.18653/v1/2025.findings-naacl.258), Music for All: Representational Bias and Cross-Cultural Adaptability of Music Generation Models | conference | full_text | contrary | C03-R1 | indirect | Abstract; Sec 1; Sec 2.2 | Only 5.7% of the total hours of 152 surveyed music datasets come from non-Western genres; models tend to rely on Western tonal and rhythmic structures when asked for Indian or Middle Eastern music; adapters improved Mustango on Hindustani classical by 8% and MusicGen on Turkish makam by 4% in Elo, and not every model adapted to every genre. | search:representational bias non-Western music generation datasets |
| Andre Holzapfel, 2018 (doi:10.5334/tismir.13), Ethical Dimensions of Music Information Retrieval Technology | journal | full_text | contrary | C03-R1 | indirect | Sec 3 (Examples 1 and 2); Sec 4.2 (tentative guidelines) | MIR technology is not value-neutral; generated material added to a repertoire can offend its community and deprive musicians of income; most MIR tools assume common time signatures. Guideline: cultural biases must be made explicit, and when a tool cannot be adapted and is constrained to specific conditions this must be clearly stated, with its planned environment documented. | search:reviewer-chosen chase seed (free lookup doi:10.5334/tismir.13), chased with cites:W2890376498 |
| Fabio Morreale, 2025 (doi:10.5334/tismir.256), Reductive, Exclusionary, Normalising: The Limits of Generative AI Music | journal | full_text | contrary | C03-R1 | indirect | Sec 2.1-2.3 (rule-based reduction); Sec 4.1 (conditioning as normalisation); Sec 4.3 (cascading modules) | Rule-based generators embed the developer's and the dominant theory's assumptions through the choice of parameters, grammatisation (MIDI reduces music to a few discrete parameters) and an exclusionary MIR toolbox, giving a lessened ontology; conditioning toward preferred attributes acts as normalisation that can homogenise output; cascaded modules form a chain of signification that drifts from the musical goal. | cites:W2890376498 |
| Fabio Morreale, 2021 (doi:10.5334/tismir.86), Where Does the Buck Stop? Ethical and Political Issues with AI in Music Creation | journal | full_text | contrary | framing | indirect | Abstract; Sec 3.1 (Increased Surplus Population); Sec 4 | Identifies two issues of commercial AI music: a growing artistic surplus population and a falling cost of creative labour (streaming platforms placed 'fake artists' in playlists, taking attention and royalties), and the exploitation of existing music and listener data; asks MIR developers to take responsibility for end uses. | search:reviewer-chosen chase seed (free lookup doi:10.5334/tismir.86), chased with cites:W3186356774 |
| Jonathan Herington, 2025 (doi:10.1007/s00146-025-02601-6), Musicians' ethical concerns about AI: an interview study | journal | full_text | contrary | framing | indirect | Abstract; findings theme 1 (job opportunities) and theme 2 (exploitation of work); Sec 8 (limitations) | In 43 interviews (January-August 2023) musicians voiced tensions between fear of fewer jobs and gains in independence and productivity, between fear of uncompensated use of their work for training and open exchange, and between inequity and wider access; the ethical weight differs between using AI as an assistant and as a replacement. Qualitative and not representative. | search:musicians composers attitudes generative AI survey livelihood |
| Alexandra Sasha Luccioni, 2024 (doi:10.1145/3630106.3658542), Power Hungry Processing: Watts Driving the Cost of AI Deployment? | conference | full_text | support | framing | indirect | Abstract; Sec 1; Sec 3 (1,000 inferences per model and data set) | Measured per 1,000 inferences, multi-purpose generative architectures are orders of magnitude more expensive in energy and carbon than task-specific systems for the same tasks, even controlling for parameter count; the authors ask that the utility of general models be weighed against that cost. | search:reviewer-chosen free lookup doi:10.1145/3630106.3658542 |

## Search record

All OpenAlex calls went through `tools/oa.py --who ethics` (log: `peer-review/oa-calls.jsonl`). Spend for `ethics`:
0.0048 USD of the 0.10 USD reviewer cap (pass total 0.027 USD at the end of this review; daily remaining 0.1824 USD).
No refusals.

- Free lookups (8): Yin et al. 2022 (W4283077020), Holzapfel et al. 2018 (W2890376498), Morreale 2021 (W3186356774),
  Sound Check (W4415230193), AI-tribution (W7221449633), Luccioni et al. 2024, Morreale et al. 2025 (W4413998965),
  Fathi 2026 (W7220388238).
- Citation chases, newest first, 25 per page (8 logged calls, 0.0008 USD): W4283077020 (Yin et al., the C19-R2/C18-R4
  similarity-screen link), W3186356774 (Morreale 2021) and W2890376498 (Holzapfel et al. 2018). Five of the eight
  calls were wasted: under `python -I` the tool's own JSON print to the console failed on non-cp1252 characters in titles
  (UnicodeEncodeError) after the call was billed; rerunning with `python -I -X utf8` fixed it. Note for the lead and the
  other referees: run `tools/oa.py` with `-X utf8` on Windows.
- Keyword searches (4 of 12 allowed, 0.004 USD): "large language model memorization music melody training data
  regurgitation"; "representational bias non-Western music generation datasets"; "musicians composers attitudes
  generative AI survey livelihood"; "symbolic music language model memorization copying training set melodies".
- Full text read (downloads in `out/rp179/ethics/`, read with `pdftotext -layout`): Yin et al. 2022; Cooper and
  Grimmelmann (arXiv); Roh et al. (arXiv v4); Mehta et al. Missing Melodies (arXiv v3); Mehta et al. Music for All
  (ACL Anthology); Holzapfel et al. 2018 and Morreale 2021 (TISMIR proofs); Morreale et al. 2025 (TISMIR); Herington
  et al. (Springer OA); Luccioni et al. (arXiv v3). Fathi 2026 and Pram and Morreale 2025 were read in part and dropped
  as off-target (in-context copying in trained models; platform rhetoric).
- Not read: AI-tribution (Barnett et al., AIES 2026) and the AIES version of record of Missing Melodies: the AAAI OJS
  download returned a bot-check page, which was not bypassed. AI-tribution is not listed as a candidate.
- Repository facts checked at the pin (read-only, `git show f30c9b8d:...`): MGL `theme.motif` is compiled
  (docs/mgl/coverage-matrix.md); genre profile names (src/generators/genre_profiles.cpp); scale tables
  (src/theory/scales_chords.cpp); `song.notes` returns pitch, timing and velocity per note
  (src/orchestration/song_tools.cpp). X8 THEME counts are from manuscript Table G8c.
