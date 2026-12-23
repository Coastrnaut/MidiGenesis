# Literature review: LLM-driven song and album composition (lab note)

Status: research note, 2026-12-02. The setting: an LLM (large language model) plans and critiques (Claude API, local
Qwen 27B). MidiGenesis engines (its note writers) and the compiler for MGL (its text language for songs) produce the notes. Question: what evidence is there on how this setup can (a) make a strong full song and
(b) make a coherent album of 8-12 tracks? No neural music models or training are proposed. Short forms are explained in the [list at the end](#short-forms-and-terms).

Verification legend:
- **[V]** verified against the abstract, landing page or full text during this review (URLs below).
- **[P]** partly verified: the source exists and its main thesis is confirmed. The specific detail given here
  comes from secondary summaries or memory and should be checked before it is cited in specs.
- **[U]** not verified: source or claim could not be confirmed; treat as a lead only.

No music or long text is reproduced. At most one short quotation per source.

---

## 1. LLMs composing symbolic music (text, ABC, plan languages, tools)

### 1.1 ChatMusician [V]
Yuan, R. et al. (2024). *ChatMusician: Understanding and Generating Music Intrinsically with LLM.* Findings of ACL
2024. arXiv:2402.16153. https://aclanthology.org/2024.findings-acl.373 , https://arxiv.org/abs/2402.16153
- Claims: LLaMA2, trained further on ABC notation (MusicPile, ~4B tokens), treats music as a text language. ABC's
  repeat/structure syntax lets the model express form compactly. It beats GPT-3.5/GPT-4 baselines on the authors'
  generation tasks and introduces MusicTheoryBench (college-level theory). General ability (MMLU) is preserved.
- Relevance: compact text with explicit repeat structure helps an LLM keep form; theory reasoning of general LLMs
  was weak on MusicTheoryBench.
- Limitations: it is a fine-tuned model (out of our scope); the project page warns of hallucinations and advises
  against educational use; evaluation largely author-designed.

### 1.2 ComposerX [V]
Deng, Q. et al. (2024). *ComposerX: Multi-Agent Symbolic Music Composition with LLMs.* ISMIR 2024. arXiv:2404.18081.
https://arxiv.org/abs/2404.18081
- Claims: GPT-4 agents without extra training (leader, melody, harmony, instrument, reviewer, arrangement) work in a group chat
  capped at 12 rounds; revisions go melody -> harmony -> instrumentation. Listeners preferred multi-agent output
  over single-agent baselines (plain, ICL, CoT, role-play) 57-77% of the time. Multi-agent pieces were ~3x longer.
  Of its pre-selected good pieces, 32.2% were judged human, against 55.4% of human-written ones. Generation success was
  98.2% (GPT-4-Turbo) vs 73.0%
  (GPT-3.5). A piece took about 26k tokens and under USD 0.80, and only ~18% of pieces were rated musically interesting.
- Failure modes reported: shallow expressiveness, natural-language feedback not translated accurately into notes,
  out-of-range notes, misaligned voices, weak cadences/abrupt endings.
- Limitations: number of listeners not reported; no external tools (the LLM writes every note); ABC only.
- Relevance: role specialization plus a reviewer helps, but the reviewer's critique often fails to land in the notes
  - the gap MidiGenesis closes by having engines/compiler execute plans and tools measure results.

### 1.3 MuseCoco [V]
Lu, P. et al. (2023). *MuseCoco: Generating Symbolic Music from Text.* arXiv:2306.00110.
https://arxiv.org/abs/2306.00110 , https://microsoft.github.io/muzic/musecoco
- Claims: splits text-to-music into text -> explicit musical attributes (tempo, meter, key, instruments, range,
  density, etc.) -> music. The attribute layer gives controllability and ~20% higher objective control accuracy than
  baselines.
- Limitations: the attribute-to-music stage is a trained transformer (out of scope); attribute set is fixed.
- Relevance: strong support for an explicit, checkable intermediate attribute layer (MGL plays this role).

### 1.4 ByteComposer [V]
Liang, X. et al. (2024). *ByteComposer: a Human-like Melody Composition Method based on Language Model Agent.*
arXiv:2402.17785. https://arxiv.org/abs/2402.17785
- Claims: four-step agent pipeline - conception analysis, draft composition, self-evaluation and modification,
  aesthetic selection; GPT-4 and open LLMs; professional composers rated output roughly at novice-composer level;
  process is inspectable.
- Limitations: melody only; ratings by a small expert panel (details in paper); arXiv preprint.
- Relevance: "generate several drafts, then select" is an explicit stage; the agent's quality ceiling is modest
  when the LLM writes notes itself.

### 1.5 CoComposer [V]
Xing, P., Plaat, A., van Stein, N. (2025). *CoComposer: LLM Multi-agent Collaborative Music Composition.*
arXiv:2509.00132. https://arxiv.org/abs/2509.00132
- Claims: five agents (leader, melody, accompaniment, revision, review) write ABC with GPT-4o, DeepSeek-V3 or
  Gemini-2.5-Flash. The result is better than other LLM multi-agent systems on an automatic aesthetics score and more complex
  than single-agent output. MusicLM still sounds better, but CoComposer is easier to interpret and edit.
- Limitations: evaluated by an automatic audio aesthetics predictor (AudioBox-Aesthetics), not listeners; arXiv.
- Relevance: separating revision from review roles; automatic aesthetic proxies are a weak substitute for listening.

### 1.6 Can LLMs "reason" in music? [V]
Zhou, Z. et al. (2024). *Can LLMs "Reason" in Music? An Evaluation of LLMs' Capability of Music Understanding and
Generation.* ISMIR 2024. arXiv:2407.21531. https://arxiv.org/abs/2407.21531
- Claims: GPT-4, Gemma-7B, Llama2-7B and Qwen-7B were tested on theory, motif extraction, form extraction, chord-
  conditioned generation, harmonization and form/motif-conditioned generation. All perform poorly at song-level
  multi-step reasoning and fail to apply known theory to complex tasks.
- Limitations: 2024-era models; small open models; prompting only.
- Relevance: do not trust an LLM's unaided claims about what its notes do (e.g. "the motif returns in bar 17");
  measure with tools.

### 1.7 GPT as a judge in music understanding [V]
Fang, K., Wang, Z., Xia, G., Fujinaga, I. (2025). *Exploring GPT's Ability as a Judge in Music Understanding.*
arXiv:2501.13261. https://arxiv.org/abs/2501.13261
- Claims: on symbolic inputs GPT finds annotation errors at ~60-65% (beat, chord, key). That is above chance but far from
  reliable. Accuracy rises with the amount of music-concept information in the prompt.
- Limitations: three MIR tasks; preprint; model version not stated in the abstract.
- Relevance: LLM critique improves when we feed it computed facts (metrics, chord labels) rather than raw notes.

### 1.8 Symbolic music reasoning benchmarks, 2025-2026 [V for existence and headline claim]
- ABC-Eval, arXiv:2509.23350 (https://arxiv.org/abs/2509.23350): gap between theory knowledge and practical symbolic
  reasoning across seven LLMs.
- CSyMR-Bench, arXiv:2601.11556 (https://arxiv.org/abs/2601.11556): 126 compositional-reasoning questions; a
  tool-augmented agent using music21 analysis tools beats all baselines by 5-7 points absolute.
- SSMR-Bench, arXiv:2509.04059 (https://arxiv.org/abs/2509.04059): programmatically generated sheet-music questions.
- Limitations: analysis-focused, not composition; multiple-choice formats.
- Relevance: tool-augmented analysis measurably beats unaided reasoning - consistent with our MCP read/analyze tools.

### 1.9 Libretto (2026) [V, abstract/summary level]
*Libretto: Giving LLM Agents a Sense of Musical Structure.* arXiv:2606.22708 (June 2026).
https://huggingface.co/papers/2606.22708 (authors not captured in this review - check before citing).
- Claims: an LLM agent (Claude Code) writes a text grammar with one block per bar, chord labels and note starts on a whole-number grid. It
  measures the text on 29 structural axes as percentiles against a 314-song Lakh MIDI reference corpus, and revises.
  Gates count extreme axes plus genre fit and copy risk. The revision loop raised full-piece gate pass rate from
  62% to 94%; retrieval of reference concepts/examples raised it from 25% to 75%. The authors note that percentiles
  are descriptive: "high or low does not mean good or bad."
- Limitations: no listening study. Only the 6 of 16 full pieces that failed the gate were revised, and 5 of those 6
  then passed. One calibration corpus. The
  grammar omits velocity, micro-timing, percussion.
- Relevance: the closest published work to MidiGenesis (text plan + measure + revise). It supports flagging
  extreme, degenerate values rather than optimizing metrics, and revising only after a concrete detected failure.

### 1.10 WeaveMuse [V, abstract only]
Karystinaios, E. (2025). *WeaveMuse: An Open Agentic System for Multimodal Music Understanding and Generation.*
LLM4MA 2025 workshop. arXiv:2509.11183. https://arxiv.org/abs/2509.11183
- Claims: manager agent routes and sequences tools with constraint schemas and structured decoding; small models
  (<3B) do not always pick correct tools (from search summary, [P]).
- Limitations: no routing evaluation visible in the abstract; single-author workshop paper.

### 1.11 General agent findings relevant to critique loops
- Madaan, A. et al. (2023). *Self-Refine: Iterative Refinement with Self-Feedback.* NeurIPS 2023. arXiv:2303.17651.
  https://arxiv.org/abs/2303.17651 [V] - draft/critique/revise with one LLM gave ~20% absolute average gains on
  seven text tasks. Limitation: tasks where the LLM can judge its own output; no music.
- Huang, J. et al. (2024). *Large Language Models Cannot Self-Correct Reasoning Yet.* ICLR 2024. arXiv:2310.01798.
  https://arxiv.org/abs/2310.01798 [V] - without external feedback, self-correction on reasoning does not reliably
  help and can degrade answers. Limitation: reasoning benchmarks, not creative tasks.
- Combined reading: revision loops pay off when they rest on external signals (tool measurements, validators). Pure
  self-critique is unreliable, which matches ComposerX's "feedback not translated into notation" failure.

---

## 2. Song-level structure, hooks, melody

### 2.1 Margulis, repetition [P]
Margulis, E. H. (2014; online Dec 2013). *On Repeat: How Music Plays the Mind.* Oxford University Press.
https://academic.oup.com/book/9924
- Claims: repetition is a defining, cross-cultural feature of music; it shifts attention, enables participation and
  makes material feel musical; perceived repetition differs from literal repetition. The publisher's blog reports
  lab work where exact repetition made listeners more likely to tap or sing along than varied repetition [P:
  secondary source, https://blog.oup.com/2014/01/music-repetition-neuroscience/].
- Limitations: book-length synthesis, mostly Western listeners; no prescriptive repetition ratios.

### 2.2 Hooked (catchiness and recall) [V]
Burgoyne, J. A., Bountouridis, D., Van Balen, J., Honing, H. (2013). *Hooked: A Game for Discovering What Makes Music
Catchy.* ISMIR 2013, 245-250. https://archives.ismir.net/ismir2013/paper/000101.pdf
- Claims: a recognition game measured recall time per song segment; segments differ in how quickly they are
  recognized; players are poor at predicting their own recall.
Van Balen, J., Burgoyne, J. A., Bountouridis, D., Müllensiefen, D., Veltkamp, R. (2015). *Corpus Analysis Tools for
Computational Hook Discovery.* ISMIR 2015, 227-233. https://archives.ismir.net/ismir2015/paper/000148.pdf
- Claims: features that compare a fragment with a corpus ("second-order" features) say how typical or distinctive it is within that
  corpus. They explain recognition data. Audio features complement symbolic (FANTASTIC-style) features.
- Limitations: audio of commercial pop with listeners familiar with the songs; recognition of known songs is not
  the same as first-listen appeal; effect sizes modest (see paper).
- Relevance: a hook should be both repeated and distinctive relative to the rest of the song/corpus. Listeners'
  (and by extension an LLM's) intuitions about catchiness are unreliable, so measure recurrence and distinctiveness.

### 2.3 Huron, expectation statistics [P]
Huron, D. (2006). *Sweet Anticipation: Music and the Psychology of Expectation.* MIT Press.
https://mitpressbookstore.mit.edu/book/9780262582780
- Claims (book confirmed; specific statistics from memory, check chapter "Statistical Properties of Music"):
  pitch proximity (small intervals dominate melodies), step declination (descending steps more common than
  ascending), regression to the mean / post-skip reversal, and late-phrase declination. ITPRA (imagination,
  tension, prediction, reaction, appraisal) is the account of expectation-driven affect.
- Limitations: corpora mainly Western/folk; statistics describe norms, not quality.
von Hippel, P., Huron, D. (2000). *Why Do Skips Precede Reversals? The Effect of Tessitura on Melodic Structure.*
Music Perception 18(1), 59-85. https://scilit.com/publications/d61da2e28fb69e0f7a57e22fd7fd1969 [V abstract]
- Claims: skip-then-reversal patterns largely follow from staying within a tessitura, the pitch range where most of a melody lies (regression to the mean),
  across melodies from four continents.
- Relevance: a melody that knows its register (stays near a centre, returns after leaps) produces the "gap-fill" norm
  automatically. This ties directly to the register-layout finding in our MGL song trial 1.
Vos, P. G., Troost, J. M. (1989). *Ascending and descending melodic intervals: statistical findings and their
perceptual relevance.* Music Perception 6(4). [U: commonly cited for small-intervals-descend / large-intervals-
ascend asymmetry; not confirmed in this review]

### 2.4 Melody-harmony fit in popular music [P]
Temperley, D. (2007). *The melodic-harmonic "divorce" in rock.* Popular Music 26(2), 323-341. [P: citation
confirmed, content from memory] - rock melodies often depart from the underlying chord (pentatonic/modal lines
over independent harmony), so strict chord-tone fit is a classical/common-practice norm, not universal.
Temperley, D., de Clercq, T. (2013). *Statistical analysis of harmony and melody in rock music.* Journal of New
Music Research 42(3). Corpus: http://rockcorpus.midside.com (formerly theory.esm.rochester.edu/rock_corpus) [P].
- Secondary claim seen in search (unverified source): verses are denser and less aligned with harmony than choruses.
- Relevance: a melody-chord fit checker should have settings per style and know the section (stricter on downbeats and
  in choruses/cadences; tolerant in rock/modal verses). Exact strong-beat chord-tone proportions were not found in
  this review [U].

### 2.5 Section contrast
No primary source specifically quantifying optimal verse/chorus contrast was verified. The Neto et al. album work
(3.1) and the verse/chorus density note (2.4) are the closest evidence. [U for any specific contrast ratios.]

---

## 3. Album coherence and sequencing

### 3.1 Neto et al., album regularities [V]
Neto, P., Hartmann, M., Luck, G., Toiviainen, P. (2024). *The algorithmic nature of song-sequencing: statistical
regularities in music albums.* arXiv:2408.04383 (peer-reviewed version reported in Journal of New Music Research
[P]). https://arxiv.org/abs/2408.04383
- Claims: in ~50,000 albums, consecutive transitions tend to alternate up/down in valence (how positive the music sounds) and energy. Tracks with
  high valence, energy and loudness are more likely to open an album.
Neto, P., Hartmann, M., Luck, G., Toiviainen, P. (2025). *An album is a story: Feature arcs in sequences of
tracks.* PLOS ONE 20(7): e0316963. https://doi.org/10.1371/journal.pone.0316963
- Claims: 130 music professionals sequenced 5-track sets. Tempo follows an inverted U (slower opener and closer,
  faster middle). Valence, arousal and loudness follow a U shape (strong opener; closer near the set average in
  brightness and loudness, and calmer than the opener, a weak tendency).
  Key dissimilarity between consecutive tracks was mostly indistinguishable from random. Agreement was highest on
  the opener. 84% said sequencing matters, but stated beliefs did not consistently match their actual sequencing.
- Limitations: 5-track sets, jazz/classical 60-second clips, small effect sizes, audio features (MIRtoolbox /
  Spotify) not symbolic.
- Relevance: a testable default album arc; key-flow constraints are not supported as a strong norm.

### 3.2 Narrative arcs in collections [V abstract]
Ashley, D. R., Herrmann, V., Friggstad, Z., Schmidhuber, J. (2022/2023). *On Narrative Information and the
Distillation of Stories* / *On the Distillation of Stories for Transferring Narrative Arcs in Collections of
Independent Media.* NeurIPS workshops. arXiv:2211.12423. https://arxiv.org/abs/2211.12423
Herrmann, V., Ashley, D. R., Schmidhuber, J. (2024). *Automatic Album Sequencing.* ISMIR 2024 LBD.
arXiv:2411.07772. https://arxiv.org/abs/2411.07772
- Claims: a learned low-dimensional "narrative essence" per track predicts real album order better than chance.
  Albums follow a small number of prototypical arc templates. A direct transformer orderer beats random but not the
  narrative-essence method.
- Limitations: learned audio features (out of scope to train); demo paper reports no numbers.
- Relevance: supports choosing an explicit arc template (a few curves drawn by hand over features a program can compute) and
  fitting tracks to it.

### 3.3 Playlist order and transitions [P]
- Kamehkhosh, I., Bonnin, G., Jannach, D. (2020). *Effects of recommendations on the playlist creation behavior of
  users.* User Modeling and User-Adapted Interaction 30(2), 285-322. https://dblp.org/rec/journals/umuai/KamehkhoshBJ20 [V
  citation; the "one third reordered tracks" claim is secondary, P].
- ISMIR 2013 EDM-mix study found significant differences between original and shuffled transition statistics and
  questioned ordering by decreasing similarity (https://archives.ismir.net/ismir2013/paper/000210.pdf) [P: authors
  and title not captured].
- EPJ Data Science (2025) playlist coherence study: longer playlists show smoother transitions
  (https://epjds.epj.org/articles/epjdata/abs/2025/01/13688_2025_Article_531/13688_2025_Article_531.html) [P].
- Relevance: local smoothness and global arc are separate objectives; "always most similar next" is not the norm.

### 3.4 Recurring motifs across an album
No primary empirical study on cross-track motif recurrence (concept albums, leitmotif in pop albums) was found.
Margulis (2.1) and the Hooked distinctiveness results (2.2) support recurrence as a recognition aid in principle.
[U for album-level effects; treat as a design hypothesis to test.]

---

## 4. Evaluating generated music without large listening studies

### 4.1 Objective metrics and their limits [V]
Yang, L.-C., Lerch, A. (2020; online 2018). *On the evaluation of generative models in music.* Neural Computing and
Applications 32. https://doi.org/10.1007/s00521-018-3849-7 (postprint: https://musicinformatics.gatech.edu/wp-content_nondefault/uploads/2018/11/postprint.pdf)
- Claims: descriptors with musical meaning (pitch-class histograms, intervals, note lengths, IOIs) are compared between a
  generated set and a reference set via intra-/inter-set distances and KL divergence / overlap. This is repeatable and
  scalable, but subjective judgment has the last word.
Lerch, A., Arthur, C., Bryan-Kinns, N., Ford, C., Sun, Q., Vinay, A. (2025). *Survey on the Evaluation of Generative
Models in Music.* ACM Computing Surveys (accepted). arXiv:2506.05104. https://arxiv.org/abs/2506.05104
- Claims (abstract plus search summary [P]): no standard metric set; many metrics have limited or unknown perceptual
  meaning; evaluation should combine subjective/objective and consider system use (HCI).
- Relevance: our ~100 metrics are diagnostics against reference distributions, not quality scores (also Libretto
  1.9).

### 4.2 Position/order bias in pairwise judgment [V]
- Zheng, L. et al. (2023). *Judging LLM-as-a-Judge with MT-Bench and Chatbot Arena.* NeurIPS 2023 Datasets and
  Benchmarks. arXiv:2306.05685. https://arxiv.org/abs/2306.05685 - LLM judges show position, verbosity and
  self-enhancement bias; swapping order and requiring consistency mitigates position bias.
- Wang, P. et al. (2024). *Large Language Models are not Fair Evaluators.* ACL 2024. arXiv:2305.17926.
  https://arxiv.org/abs/2305.17926 - verdicts flip when order is swapped; Balanced Position Calibration (score both
  orders, aggregate), Multiple Evidence Calibration (evidence before score, sampled ensemble), and human-in-the-loop
  on high-disagreement items.
- Shi, L. et al. (2024). *Judging the Judges: A Systematic Investigation of Position Bias in Pairwise Comparative
  Assessments by LLMs.* arXiv:2406.07791. https://arxiv.org/abs/2406.07791 - position bias is systematic, not
  random; larger when candidates are close in quality [P for the last clause].
- Relevance: any LLM A/B critique of two song candidates must be run in both orders.

### 4.3 Human paired-comparison listening practice [P]
- Wickelmaier, F., Umbach, N., et al. (2009). Paired-comparison study of compressed audio, AES 126th Convention
  (https://www.mathpsy.uni-tuebingen.de/wickelmaier/pubs/WickelmaierUmbach2009AES.pdf) [P: exact title not captured]
  - balanced design: each item equally often first/second, pair order random; paired comparison avoids scale-use
  bias but is slow; analysable with Bradley-Terry-Luce models.
- ITU-R BS.1534 (MUSHRA) and BS.1116 recommend blind, randomized presentation [U: not re-checked in this review].
- Single expert listener: no primary source was found that validates a single-listener protocol. The defensible
  approach is to treat one owner's judgments as a documented, blind, order-balanced preference record with stated
  n (number of judgments). It is not general evidence [U for any published single-rater reliability figure]. Hooked (2.2) shows people
  mispredict their own recall, so self-reported "catchiness" from one listener is weak evidence.

---

## Implications for MidiGenesis

Each item is a testable strategy; "Test" names a cheap check we can run with existing engines, metrics and the
owner as the single listener. None requires a neural music model.

1. **Hierarchical plan before notes, with an explicit attribute layer.** The LLM writes form -> section attributes
   (key, tempo, density, register centre, energy) -> harmony -> motif plan in MGL. The engines write the notes.
   Sources: MuseCoco (1.3), ChatMusician (1.1), Libretto (1.9), ComposerX revision order (1.2).
   Test: compare plan-first with one-shot MGL (all in one request) on gate pass rate and theme recurrence over the same briefs.

2. **Ground every critique in tool measurements, never in the LLM's reading of raw notes.** Critique prompts receive
   computed facts (chord labels, motif occurrences, range, cadence detection) from MCP analyze tools.
   Sources: Zhou et al. (1.6), Fang et al. (1.7), CSyMR tool agent (1.8), Huang et al. (1.11).
   Test: critic accuracy on seeded defects (wrong cadence, missing chorus return) with vs without tool facts.

3. **Revise only on detected failures, with a bounded loop.** Start a revision when a metric is outside a reference
   band (degeneracy) or a structural check fails. Stop after N rounds or no improvement; keep the best candidate.
   Sources: Libretto gate loop (1.9), Self-Refine vs Huang (1.11), ComposerX 12-round cap (1.2).
   Test: per-song gate pass rate and metric change per round. Report songs that do not improve (in Libretto 1 of 6
   revised pieces still failed).

4. **Express critique as executable proposals, not prose.** Reviewer roles give MGL diffs (lists of changes) or tool calls (vary motif,
   move register, change cadence) that the compiler validates. This closes ComposerX's "feedback not translated into
   notation" gap. Sources: ComposerX failure modes (1.2), CoComposer separate revision/review roles (1.5).
   Test: fraction of critique items that produce a validated, applied change.

5. **Hook = repeated and distinctive.** Require a chorus/title motif that recurs at least in every chorus (exact or
   near-exact) and is distinctive relative to the rest of the song (corpus-relative / within-song second-order
   features). Fix the known `theme_recurrence = 0` reading for MGL songs first so this is measurable.
   Sources: Margulis (2.1), Hooked / Van Balen et al. (2.2), song trial 1 findings.
   Test: recurrence and distinctiveness scores; owner blind A/B of exact vs varied chorus repetition.

6. **Prefer exact repetition for the hook, varied repetition for verses.** Sources: Margulis lab result (2.1, [P]).
   Test: owner A/B, order-balanced (strategy 12).

7. **Register-centred melody constraints instead of explicit gap-fill rules.** Give each section a tessitura centre
   and range. Let leaps be followed by motion back toward the centre. Prefer steps, with descending steps somewhat
   more common. Sources: von Hippel and Huron (2.3), Huron (2.3, [P]).
   Test: interval histogram and post-leap reversal rate vs a reference corpus band; fixes register-layout issues.

8. **Style- and section-aware melody-chord fit.** Strict chord-tone fit on strong beats at cadences and in choruses
   for pop/classical styles; relaxed for rock/modal/blues verses. Sources: Temperley "divorce" (2.4, [P]),
   Temperley and de Clercq corpus (2.4, [P]).
   Test: fit checker thresholds per style; check that rock presets are not penalised into blandness.

9. **Generate several candidates, select by gates plus pairwise comparison.** Two to four engine/seed variants per
   section, then select. Sources: ByteComposer aesthetic selection (1.4), Libretto (1.9).
   Test: selected vs first candidate on gate pass and blind owner preference.

10. **Album arc template.** Default arc for 8-12 tracks: an opener with high energy and high valence; energy that alternates up and down
    between consecutive tracks; tempo peaking mid-album. The closer is near the set average in brightness and
    loudness and calmer than the opener (weak tendency). Make arcs explicit and selectable rather than learned.
    Sources: Neto et al. 2024 and 2025 (3.1), narrative essence (3.2).
    Test: compute per-track energy/tempo/density curves from symbolic metrics and compare to template; owner rates
    ordered vs shuffled sequence blind.

11. **Do not over-constrain key flow; constrain local transitions softly.** Key distance between neighbours showed
    no strong norm in professional sequencing. Use key/tempo smoothness only as a tie-breaker, and avoid ordering by
    decreasing similarity. Sources: Neto et al. 2025 (3.1), ISMIR 2013 EDM study (3.3, [P]).
    Test: sequencer with and without key constraint, owner preference.

12. **Album identity via shared material, measured.** Write an album bible (palette of 2-3 motifs, a harmonic signature,
    instrument palette, tempo band), and let each track reuse at least one album motif transformed. Measure cross-
    track motif recurrence. Sources: Margulis (2.1), Hooked distinctiveness (2.2); [U] no primary album-motif study.
    Test: cross-track motif matching scores; owner judgement of "same album" on blind pairs.

13. **Pairwise LLM critique in both orders.** Any LLM A/B (Claude or Qwen) between candidates runs twice with
    swapped order; disagreement = tie or escalate to the owner. Ask for evidence before verdict. Sources: Zheng et
    al., Wang et al., Shi et al. (4.2).
    Test: measure per provider how often the verdict flips on a fixed candidate set; record it in evidence.

14. **Single-listener evaluation protocol.** Blind, randomised, each pair presented in both orders across sessions,
    with a forced choice plus an optional tie. Results are modelled with Bradley-Terry and reported with n and as owner preference
    only. Sources: Wickelmaier et al. (4.3, [P]), Hooked self-prediction (2.2), Lerch et al. (4.1).
    Test: consistency rate on repeated pairs (a listener who agrees with themselves under 70% indicates noise).

15. **Treat metrics as degeneracy alarms against a reference band, not as objectives.** Report percentiles and flag
    extremes; never claim quality from metric gains alone. Sources: Yang and Lerch (4.1), Lerch et al. (4.1),
    Libretto (1.9), CoComposer's reliance on an aesthetics proxy (1.5).
    Test: confirm that optimising one metric does not lower owner preference (Goodhart check: a measure used as a target stops being a good measure).

## Unverified or open items
- Huron's specific interval statistics and Vos and Troost (1989) findings: check the book chapter / journal.
- Temperley (2007) content and any strong-beat chord-tone proportions in Temperley and de Clercq (2013).
- Author list of Libretto (arXiv:2606.22708) and full results tables.
- Exact titles/authors of the ISMIR 2013 EDM transition study and the 2009 AES paired-comparison paper.
- ITU-R BS.1534 / BS.1116 wording on randomisation (not re-fetched).
- Any published reliability figures for single-rater music preference judgments (none found).
- Any empirical study of cross-track motif recurrence on albums (none found).

## Short forms and terms

This list was added on 2026-12-22. It explains words only and adds no source.

| Term | Meaning |
|---|---|
| ABC | a way to write music as plain text |
| MCP | Model Context Protocol, the way an AI assistant calls tools |
| agent | a language model that works in steps and can call tools or other agents |
| ICL, CoT | two ways to prompt: with examples in the prompt; with reasoning written out step by step |
| MMLU | a general knowledge test for language models |
| MIR | music information retrieval, the research field that analyses music by computer |
| IOI | inter-onset interval: the time from one note start to the next |
| KL divergence | a number for how much two distributions differ |
| HCI | human-computer interaction, the study of how people use computers |
| EDM | electronic dance music |
| arousal | how calm or excited the music sounds |
| gate | the checks a song must pass |
| A/B | two versions compared as a pair; blind means the listener does not know which is which |
| Bradley-Terry | a method that turns choices between pairs into a ranking |
| degeneracy | a metric value outside the normal band, for example because one short pattern repeats without end |
| LBD, AES | late-breaking demo, a conference section for new or unfinished work; the Audio Engineering Society |
