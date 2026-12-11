# B25: literature support for owner-only blind listening as limited evidence (O4)

Draft by a research doc-only agent, 2026-12-10. Input for research only. Nothing here is binding. O4 stays research's
to amend, and only before the packet is drawn.

Read first: `listening-plan-owner-60min-draft.md`, O4 at the end of `midi-frozen-vs-optimised-draft.md`,
`agents-1210b/b5-listening-packet-spec.md`, and `docs/lab/paper/SOURCES.md` (to avoid duplicates).

Method. Primary sources only, through arXiv HTML pages, Crossref and OpenAlex records, ISCA archive pages, ITU
landing pages and publisher pages. No PDF was downloaded or cached. Each entry states how much was read:
**full text** (the HTML text was read), **abstract only**, or **record only** (bibliographic record and title; the
claim is not used for design detail). Some publisher pages refused automated access (Project MUSE, ScienceDirect,
AES, JCMS, HAL); those entries are marked.

## Already in SOURCES.md (cited here, not counted as new)

- Lerch et al. (2025) *Survey on the Evaluation of Generative Models in Music*, doi:10.1145/3769106,
  arXiv:2506.05104. Section 3.1 read in HTML for this note (full text of that section). Relevant claims: Turing-style
  tests "conflate indistinguishability ... with aesthetic or creative success" and over-reward imitation (3.1.1);
  there are "no standardized approaches to the subjective evaluation" (3); designs, questions and scales "differ
  widely" (3.1.2); Turing-test conclusions are weak with small samples (3.1.1); only a small subset of model output
  is used in a test and may not represent it (3.1.1); recognising a style's norms needs some expertise (3.1.1). The
  section does not cover excerpt length, fatigue, loudness normalisation or rendering confounds.
- Yang and Lerch (2020), doi:10.1007/s00521-018-3849-7 (subjective evaluation is costly and hard to compare).
- Grötschla et al. (2025), doi:10.1109/icassp49660.2025.10887745 (large pairwise human preference benchmark).
- Madison and Schiölde (2017), doi:10.3389/fnins.2017.00147 (repeated listening raises liking; relevant to replays).
- Sturm and Maruri-Aguilar (2021), doi:10.5920/jcms.950 (a small expert judge panel; the page refused access here,
  so no design detail is used).

## New sources (19)

### Standards

**S1. ITU-R BS.1534-3 (10/2015).** *Method for the subjective assessment of intermediate quality level of audio
systems* (MUSHRA). ITU landing page `itu.int/rec/R-REC-BS.1534`. Record only from ITU. Design details below come
from S8's description of the standard (secondary), not from the standard's text.
- Claim here: the reference method for comparing audio systems uses trained listeners, a hidden reference and
  anchors, post-screening (drop a listener who rates the hidden reference below 90 in more than 15% of items), and
  stimuli of about 10 s, at most 12 s, "to minimize listener fatigue" (as reported by S8).
- Design: multi-stimulus, 0-100 scale, hidden reference, two low-pass anchors.
- Limitation for us: built to grade coding impairments against a known reference. It has no reference for
  "better song", so its stimulus length and screening rules transfer only loosely to music preference.

**S2. ITU-R BS.1116-3 (02/2015).** *Methods for the subjective assessment of small impairments in audio systems.*
ITU landing page `itu.int/rec/R-REC-BS.1116`. Record only. Lerch et al. 2025 (3.1.2) describe it as a double-blind,
triple-stimulus test with hidden reference.
- Claim here: the formal small-difference method depends on expert listeners and a known reference. Our F vs O pairs
  have no reference, so this standard is background only.
- Limitation: its session-length clause was not read. A search summary attributed a 15-20 minute unbroken-session
  limit to the older BS.562-3; that figure is **not verified** here and is not used.

**S3. ITU-R BS.1770-5 (11/2023).** *Algorithms to measure audio programme loudness and true-peak audio level.* ITU
landing page `itu.int/rec/R-REC-BS.1770`. Record only.
- Claim here: the standard loudness measure for programme audio is BS.1770 (K-weighted, gated; reported in LUFS),
  not plain RMS. S12 below normalises its listening items to -23 LUFS per EBU R 128, which builds on BS.1770.
- Limitation: we did not read the algorithm text. The claim used is only that a standard loudness measure exists and
  that RMS is not it.

### Small panels and honest reporting

**S4. Wester, Valentini-Botinhao and Henter (2015).** *Are we using enough listeners? No! An empirically-supported
critique of Interspeech 2014 TTS evaluations.* Interspeech 2015, 3476-3480. doi:10.21437/Interspeech.2015-689.
Abstract only (ISCA archive page).
- Claim here: in more than 60% of Interspeech 2014 TTS papers, conclusions rested on tests with fewer than 20
  listeners. A naturalness MOS test reached a stable significance level only with more than 30 listeners
  (Blizzard 2013 re-analysis). Listener count and sentence coverage changed system rankings.
- Design: literature tally plus re-analysis of Blizzard Challenge 2013 data; proposes a checklist.
- Limitation: speech synthesis, not music. Supports the direction (small panels are unstable), not a number for us.

**S5. Kirkland, Mehta, Lameris, Henter, Székely and Gustafson (2023).** *Stuck in the MOS pit: A critical analysis
of MOS test methodology in TTS evaluation.* SSW 2023, 41-47. doi:10.21437/SSW.2023-7. Abstract only.
- Claim here: most surveyed papers omit scale labels, increments and listener instructions; papers that report them
  differ; it is often unclear what listeners were asked to judge. Changing the scale increment and the instructions
  changed MOS for some systems in the authors' own tests.
- Design: survey of 2021-2022 Interspeech and SSW papers plus new listening tests.
- Limitation: speech, MOS. Relevant to us as a reporting rule: state the exact question and response options.

**S6. Chiang, Huang and Lee (2023).** *Why We Should Report the Details in Subjective Evaluation of TTS More
Rigorously.* Interspeech 2023. arXiv:2306.02044. Abstract only.
- Claim here: of 80 Interspeech 2022 papers, few report how raters were recruited and filtered, instructions,
  payment, or rater background. Running MOS on three known systems under different settings gave at least three
  different rankings.
- Design: literature survey plus MOS tests under varied settings.
- Limitation: speech; crowd raters. Supports reporting who listened, under what instructions and settings.

**S7. Deng et al. (2024).** *ComposerX: Multi-Agent Symbolic Music Composition with LLMs.* arXiv:2404.18081.
Full text of section 3.2.2 (HTML).
- Claim here: a close neighbour of MidiGenesis (LLM agents writing symbolic music) reports AB preference fractions
  (0.57 to 0.77) and a human-or-machine test, but the HTML text does not report the number of listeners, their
  expertise, the number or length of excerpts, the renderer, loudness handling, or any statistic. This is the
  reporting gap S5 and S6 describe, in our own field.
- Design: three listening tests: AB preference against single-agent baselines, Turing-style judgement, and
  prompt-match preference against other systems.
- Limitation: one paper; the absence is as read in the HTML version, not checked against any supplement.

**S8. Varadhan et al. (2024, v3 2025).** *Rethinking MUSHRA: Addressing Modern Challenges in Text-to-Speech
Evaluation.* arXiv:2411.12719. Full text (first 100k of 110k characters, HTML).
- Claims here: (a) MUSHRA ratings show reference-matching bias and judgement ambiguity; (b) at least 20 listeners
  were needed for system-rank correlations above 0.90, and more than 30 listeners and 30 utterances for above 0.95;
  (c) its summary of BS.1534 (S1). In a post-survey, 22% of 89 participants found the test difficult, and 56%
  reported rating confusion at least sometimes.
- Design: 492 listeners, about 246,000 ratings, Hindi and Tamil TTS, plus 20-listener panels for variants.
- Limitation: speech; crowd panels. The rank-stability figures are evidence that one listener gives no stable
  ranking, not a threshold we can meet.

**S9. Mantiuk, Tomaszewska and Mantiuk (2012).** *Comparison of Four Subjective Methods for Image Quality
Assessment.* Computer Graphics Forum 31(8). doi:10.1111/j.1467-8659.2012.03188.x. Abstract only.
- Claim here: of single-stimulus, double-stimulus, forced-choice pairwise and similarity methods, forced-choice
  pairwise comparison gave the smallest measurement variance and was the most time-efficient for a moderate number
  of conditions. The paper also covers confidence intervals and power analysis for such studies.
- Design: methods comparison in image quality.
- Limitation: images, not music; a panel, not one observer. Supports pairwise choice as the format for part A.

**S10. Schinkel-Bielefeld, Lotze and Nagel (2013).** *Audio quality evaluation by experienced and inexperienced
listeners.* Proc. Meetings on Acoustics 19 (ICA 2013). doi:10.1121/1.4799190. Abstract only.
- Claim here: experts and non-experts differed in absolute ratings, but rank order "only rarely changed";
  non-experts had wider confidence intervals at low quality; experts looped and switched more and listened longer.
- Design: MUSHRA, 13 experienced and 11 inexperienced listeners, 5 codecs.
- Limitation: codec quality, not musical preference. Suggests that an experienced listener can be more consistent,
  but says nothing about one listener standing for others.

### Excerpt length, order and context

**S11. Belfi, Kasdan, Rowland, Vessel, Starr and Poeppel (2018).** *Rapid timing of musical aesthetic judgments.*
J. Exp. Psychol.: General 147(10), 1531-1543. doi:10.1037/xge0000474. Abstract only.
- Claim here: liking judgments were accurate within 750 ms (classical, jazz) or 500 ms (electronica) relative to
  10 s excerpts; in 60 s excerpts rated continuously, judgments for most- and least-liked pieces differed within 3 s.
  Genre and familiarity shaped these early judgments.
- Design: gating paradigm, excerpts 250 ms to 10 s, 9-point liking scale; a continuous-rating experiment on 60 s.
- Limitation: human-composed recordings, group data. Shows a liking judgment forms fast; does not show that a 45 s
  window represents a whole generated song.

**S12. Krumhansl (2010).** *Plink: "Thin Slices" of Music.* Music Perception 27(5), 337-354.
doi:10.1525/mp.2010.27.5.337. Abstract only.
- Claim here: 300-400 ms clips of popular songs conveyed style, emotion and decade, and 400 ms clips were often
  identified. Very short slices carry a lot of surface information.
- Design: two experiments with short clips of 1960s-2000s popular songs.
- Limitation: familiar commercial recordings; identification, not quality. Background for "short excerpts carry
  surface cues", which includes timbre and SoundFont cues that the same renderer must hold constant.

**S13. Schellenberg, Corrigall, Ladinig and Huron (2012).** *Changing the tune: Listeners like music that expresses a
contrasting emotion.* Frontiers in Psychology 3, 574. doi:10.3389/fpsyg.2012.00574. Full text (PMC HTML).
- Claim here: liking for excerpts of one emotion fell as more of them were heard; a contrasting excerpt after many of
  the same kind was liked more. Liking is shaped by what came before.
- Design: about 30 s solo piano excerpts; 46 and 48 listeners; order manipulated, otherwise randomised per listener.
- Limitation: emotion contrast in human piano music. For us: sequence context moves liking, so order must be
  randomised and position recorded; with one listener and one order, context effects cannot be averaged out.

**S14. Bruine de Bruin (2005).** *Save the last dance for me: unwanted serial position effects in jury evaluations.*
Acta Psychologica 118(3), 245-260. doi:10.1016/j.actpsy.2004.08.005. Record only (abstract not retrieved; the
publisher page refused access). Claim taken from the title and from search-result summaries, to be verified
before any paper use.
- Claim here: in Eurovision Song Contest and figure-skating judging, scores rose with serial position.
- Limitation: competitions, not listening tests; not read. Background for randomising order and for reporting
  position (first vs second in a pair; early vs late in the session).

**S15. Shank, Stefanik, Stuhlsatz, Kacirek and Belfi (2023).** *AI composer bias: Listeners like music less when
they think it was composed by an AI.* J. Exp. Psychol.: Applied. doi:10.1037/xap0000447. Abstract only.
- Claim here: listeners liked music less when they believed it was AI-composed (classical excerpts, Study 3); belief
  about the source moves liking. This is why source labels must be hidden.
- Design: three studies with electronic and classical excerpts; Study 2 and 3 manipulated the stated composer.
- Limitation: human vs AI labels, not two AI builds. For us the risk is the owner guessing F or O from a cue, not an
  AI label.

### Session length and fatigue

**S16. Schatz, Egger and Masuch (2010).** *Gain from Strain? Assessing the Impact of User Fatigue on the Quality of
Subjective MOS Ratings.* PQS 2010, 47-52. doi:10.21437/pqs.2010-9. Abstract only. An extended journal version is
J. Audio Eng. Soc. 60 (2012) 63-73, *The Impact of Test Duration on User Fatigue and Reliability of Subjective
Quality Ratings* (record only).
- Claim here: after 90 minutes of active testing, the mean and standard deviation of MOS grades were not
  significantly affected by position in the session (beginning vs end), although fatigue was measured.
- Design: two QoE lab studies (web browsing, file download); questionnaire and eye-blink rate.
- Limitation: data services, not music; a panel, so a null on the mean says little about one person.

**S17. Schwarz, Lemaître, Aramaki and Kronland-Martinet (2016).** *Effects of Test Duration in Subjective Listening
Tests.* Conference paper, pp. 515-519, HAL record (OpenAlex W2625010146). Abstract only (the HAL page refused
access).
- Claim here: in a long listening test, ratings showed a small but significant upward drift toward the end; the
  authors suggest listeners grew used to the artefacts. A second test (car wind noise) showed similar effects.
- Design: sound texture synthesis ratings; second test on in-car wind noise.
- Limitation: environmental sound; session length not given in the abstract. For us: drift late in a session is
  plausible, so time stamps per trial are worth keeping.

**S18. Torcoli et al. (2023).** *ODAQ: Open Dataset of Audio Quality.* arXiv:2401.00197. Full text of the test
section (HTML).
- Claim here: a recent expert MUSHRA test used 28 expert listeners in two labs (26 after post-screening), items
  averaging 12.5 s, loudness normalised to -23 LUFS integrated (EBU R 128), three sessions of 10 trials, and "long
  breaks" between sessions, most on different days. Listeners set the playback level in training and kept it.
- Limitation: codec quality with a reference; experts. A current example of good practice for level setting,
  loudness and breaks.

### Turing-style and music-generation listening

**S19. Chu et al. (2022).** *An Empirical Study on How People Perceive AI-generated Music.* CIKM 2022, 304-314.
doi:10.1145/3511808.3557235. Abstract only.
- Claim here: proposes nine subjective criteria for AI symbolic music and collects more than 700 ratings from 100
  participants; token representation and model traits affected satisfaction. Lerch et al. (2025, 3.1.2) note one of
  its criteria overlaps with another (melodiousness vs naturalness).
- Limitation: multi-criterion ratings by a panel. Shows the usual panel scale in this field (about 100 people),
  against which one listener is plainly limited.

Also noted, not counted: **Ariza (2009)**, *The Interrogator as Critic: The Turing Test and the Evaluation of
Generative Music Systems*, Computer Music Journal 33(2), 48-70, doi:10.1162/comj.2009.33.2.48. Record only (no
abstract available; MUSE refused access). It is the classic critique of Turing-style listener tests for generative
music. Not used for any claim here beyond its existence; read it before citing in the paper.

## Gaps found

- No source read here tests **where** in a generated song an excerpt should start, or whether a 45 s window
  represents the whole song. Lerch et al. (2025) only warn that the subset may not represent the output.
- No primary study of **loudness bias in preference** (louder sounds better) was read in full. AES and HAL pages
  refused access. The case for loudness matching rests here on standard practice (S3, S18), not on an effect size.
- No source read here addresses **single-listener** studies directly. The small-panel literature (S4, S8) is about
  panels under 20 or 30, which already fail; one listener is further out.
- No source read here studies the **renderer** (GM SoundFont) as a confound for symbolic music, beyond S12's point
  that short slices carry timbre cues.

## (1) O4's choices against the literature, item by item

| O4 choice | Verdict | Basis |
|---|---|---|
| Pairwise choice (A, B, none) for part A | **Supported** | S9: forced-choice pairwise has the lowest variance and is the most time-efficient. The "none" option is an unforced variant, which webMUSHRA-style tools also allow. |
| 45 s excerpt | **Supported for a liking judgment; untested for representativeness** | S11, S12: liking and style judgments form within seconds, so 45 s is ample for a preference. It is far longer than BS.1534's 10-12 s (S1 via S8), but that limit is for impairment detection with a reference, a different task. No source shows 45 s represents a whole generated song (Lerch 3.1.1). Form, structure and ending quality are not judged. |
| Start at the first bar line at or after 30% of length | **Untested** | No source tests excerpt position. The rule is sound as a fixed, content-blind rule (it avoids choosing by ear). Risk: F and O songs differ in length and layout, so the 30% point can fall in different kinds of section in the two sides of a pair. |
| 1 s fade-out, no fade-in | **Untested (standard practice)** | No source read tests fade length. A cut start inside sounding notes can give an onset click or a clipped attack, which a listener may hear as "broken" in part B. |
| RMS matching to -23 dBFS with a -1 dBFS peak ceiling | **Partly supported** | Matching level is standard practice (S18 uses -23 LUFS per EBU R 128). But the standard measure is BS.1770 loudness (S3), not RMS. RMS ignores frequency weighting, so two excerpts with equal RMS but different bass content can differ in loudness. The louder-is-better effect itself was not read in a primary source. |
| One session, at most 60 minutes | **Partly supported; mixed** | S16: 90 minutes of testing did not shift MOS means in a panel. S17: a small upward drift late in long tests. S18 split a 30-trial expert test into three sessions with long breaks. S1 limits stimulus length to limit fatigue. 60 minutes with about 46 minutes of listening is within what S16 found safe, but S17 suggests recording time and position. |
| Counts only, no significance test | **Supported** | S4: conclusions from fewer than 20 listeners were unstable; stable significance needed more than 30. S8: rank stability needed 20-30 listeners. A sign test over one person's 20 choices would describe that person only and invite a general reading. Lerch (3.1.1) warns about misuse of null tests. Dropping the test is the honest choice. |
| Blind, random codes, seeded order, side balance, key outside the folder | **Supported** | S15: belief about source moves liking. S13, S14: order and context move ratings, so randomise and record position. The packet spec's side balance and "side A chosen" count follow from this. |
| One listener, the owner | **Limitation, not supported as general evidence** | S4, S8, S19: the field's norm is tens to about 100 listeners. S10: an experienced listener may be more consistent, and rank order is often shared, but this is not shown for musical preference. The owner also built the system and knows F and O exist, so the owner is neither naive nor independent. |
| Garbage screen with three labels | **Untested; reasonable as a sanity check** | No source; closest analogue is MUSHRA's anchors and post-screening (S1), which check that a listener uses the scale. Part B has no anchor. |

## (2) Limitation wording for the paper (single-listener evidence)

Proposed text, to use as is or shorten:

> **Owner listening (limited evidence).** One listener, the system's owner, rated blind excerpts in one session of
> at most 60 minutes: 20 paired excerpts (frozen build vs optimised preset, same brief and seed; prefer A, prefer B
> or no preference) and a 10-excerpt garbage screen (usable, weak or garbage). Each excerpt was 45 s, cut from the
> first bar line at or after 30% of the song, with a 1 s fade-out, rendered with one General MIDI SoundFont and
> RMS-matched to -23 dBFS. File names, sides and order were randomised with a recorded seed, and the key was held
> outside the listening folder until the ratings were locked by hash. We report counts only. We run no significance
> test, because a test over one person's choices describes that person and nobody else, and listening panels below
> 20-30 people already give unstable rankings (Wester et al., 2015; Varadhan et al., 2025). The listener is not
> naive: the owner designed the system and knew that two builds were compared. The excerpts do not test song form,
> endings or whole-song structure, and the render is inspection audio, not a production sound. These counts are
> never pooled with metrics and are not a primary outcome. They show whether one experienced listener heard a
> difference and whether the software produced unusable output in a small random sample. They are not evidence
> about listeners in general.

Short form for a table note:

> One listener (the owner), blind, 45 s excerpts, counts only, no inference; not evidence about other listeners.

## (3) Changes worth making to O4 before the packet is drawn (none binding)

Ordered by value for cost. Each fits in the 9-minute buffer or costs no listening time.

1. **Record a time stamp per trial** (or ask the owner to note the clock at A10 and at the start of part B). Report
   part A counts for the first and second half, descriptively only. This makes late-session drift (S17) visible at
   no listening cost.
2. **Add a short fade-in (about 10-20 ms) to every excerpt**, the same for all, to remove onset clicks from the cut.
   Otherwise a clipped first attack can read as "broken" in part B. If not changed, log any excerpt whose first
   frame is non-zero above a small threshold, and report the count.
3. **Log BS.1770 integrated loudness (LUFS) of each excerpt after RMS matching**, as a check, and report the largest
   within-pair difference. If engineering can compute it, flag pairs that differ by more than about 1 LU. Switching
   the target to LUFS is better but needs a new loudness routine; logging is enough for an honest statement.
4. **Record where the 30% start lands**: the start bar as a fraction of the song and, if the song has section
   labels, the section name, for both sides of each pair. Report how many pairs start in the same kind of section.
   This turns the untested position rule into a described one.
5. **Pre-commit the report table and the limitation wording above** (with the seed and config hashes) before
   listening, so the framing cannot drift after unblinding (S5, S6 on reporting).
6. **A one- or two-minute pause between part A and part B**, taken from the buffer, as S18's breaks suggest at small
   scale.
7. **Optional consistency check:** repeat 2 of the 20 part A pairs later in the session with sides swapped (about
   3.5 minutes from the buffer). Report self-agreement on those 2 as a description of the listener's consistency.
   Trade-off: it eats most of the buffer, and 2 repeats show little. Research may skip it.
8. **Optional anchor for part B:** add one deliberately broken excerpt (for example, random pitches and onsets from
   a fixed seed, rendered the same way) as a known "garbage" item, as MUSHRA uses a low anchor (S1). It checks that
   the listener uses the "garbage" label, and it is excluded from the counts. Trade-off: about 1 minute, and it needs
   one synthetic MIDI made without opening any run folder.
9. **State in the README that "no preference" is a valid answer**, so ties are not forced into A or B. The current
   spec already allows it; the wording should not suggest a choice is expected.

Not recommended: shortening excerpts to 10-12 s to follow BS.1534. That limit serves impairment detection against a
reference. For musical preference across arrangements, 45 s is the better trade, and it is already a fixed rule.

## Source list (new, for SOURCES.md if research adopts any)

| Id | Citation | DOI / arXiv / record | Read |
|---|---|---|---|
| S1 | ITU-R BS.1534-3 (2015) MUSHRA | itu.int/rec/R-REC-BS.1534 | record only (details via S8) |
| S2 | ITU-R BS.1116-3 (2015) | itu.int/rec/R-REC-BS.1116 | record only |
| S3 | ITU-R BS.1770-5 (2023) | itu.int/rec/R-REC-BS.1770 | record only |
| S4 | Wester, Valentini-Botinhao, Henter (2015) | doi:10.21437/Interspeech.2015-689 | abstract only |
| S5 | Kirkland et al. (2023) | doi:10.21437/SSW.2023-7 | abstract only |
| S6 | Chiang, Huang, Lee (2023) | arXiv:2306.02044 | abstract only |
| S7 | Deng et al. (2024) ComposerX | arXiv:2404.18081 | full text, sec. 3.2.2 |
| S8 | Varadhan et al. (2025) Rethinking MUSHRA | arXiv:2411.12719 | full text (about 90%) |
| S9 | Mantiuk, Tomaszewska, Mantiuk (2012) | doi:10.1111/j.1467-8659.2012.03188.x | abstract only |
| S10 | Schinkel-Bielefeld, Lotze, Nagel (2013) | doi:10.1121/1.4799190 | abstract only |
| S11 | Belfi et al. (2018) | doi:10.1037/xge0000474 | abstract only |
| S12 | Krumhansl (2010) | doi:10.1525/mp.2010.27.5.337 | abstract only |
| S13 | Schellenberg et al. (2012) | doi:10.3389/fpsyg.2012.00574 | full text |
| S14 | Bruine de Bruin (2005) | doi:10.1016/j.actpsy.2004.08.005 | record only; verify |
| S15 | Shank et al. (2023) | doi:10.1037/xap0000447 | abstract only |
| S16 | Schatz, Egger, Masuch (2010); JAES 60 (2012) 63-73 | doi:10.21437/pqs.2010-9 | abstract only; JAES record only |
| S17 | Schwarz et al. (2016) | HAL; OpenAlex W2625010146 | abstract only |
| S18 | Torcoli et al. (2023) ODAQ | arXiv:2401.00197 | full text, test section |
| S19 | Chu et al. (2022) | doi:10.1145/3511808.3557235 | abstract only |
| (noted) | Ariza (2009) | doi:10.1162/comj.2009.33.2.48 | record only; not used |
