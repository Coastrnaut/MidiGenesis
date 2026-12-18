# MG-140 Research source register

Access date for every entry: 2026-11-30. Machine-readable source of truth: [register/](register/header.json), one JSON file per source
(`register/sources/S<id>.json`) and per feature (`register/feature-map/MG-<id>.json`); read it with
`sreg::loadRegister()` in `tools/repo_check/helpers/source_register.h`. Validate with `mg_repo_check research-register`
(CTest `governance.research_register`) and `mg_repo_check source-register` (CTest
`governance.source_register_duplicates`). Merge main right before taking new S-ids. Initial survey and
implementation contracts: [round2-musical-intelligence.md](round2-musical-intelligence.md).

## Method and honesty statement

- Four parallel verification passes by category (theory/cognition; rhythm/MIR/evaluation; algorithmic
  composition; official specifications/legal) on 2026-11-30. Each source was confirmed by live
  retrieval of a DOI/Crossref/Semantic Scholar/library record, publisher or official page, repository page
  or full text. The recorded verification level bounds what is claimed: bibliographic-only entries carry no
  content claims beyond scope; second-hand content is marked as such.
- Claims are paraphrased in our own words; no PDFs, copyrighted text, code or corpora are committed.
  Several publisher sites returned HTTP 403 to automated fetches, hence Crossref/Semantic Scholar fallback.
- Candidates that could not be verified are excluded and listed at the end; nothing was invented.
- Published findings are kept separate from proposed MidiGenesis decisions ("Decision" lines are our design
  proposals, to be tested; they are not claims made by the sources).
- Living documents (Anthropic, MCP, LM Studio, Microsoft, Qt) must be re-verified at the implementing feature.

## Totals

136 verified sources; 139 features mapped to sources and
26 with an explicit "No external source needed" rationale (165/165);
15 excluded candidates.

## Downstream findings that change plans

- **MCP (MG-182/MG-184):** current revision 2026-07-28 has no `initialize` handshake (per-request `_meta`
  protocol version, mandatory `server/discover`, error -32022); 2025-11-25 and earlier are "legacy". Plan a
  dual-era stdio server and fetch the legacy pages before implementing the fallback (S075).
- **Claude API (MG-168):** current `anthropic-version` 2026-10-21 rejects `temperature`, `top_p`, `top_k`;
  `Authorization: Bearer` is primary and `x-api-key` a legacy fallback; the reference page and overview page
  disagree on whether the version header is required - pin and contract-test it (S065, S066).
- **Structured outputs (MG-173):** schema subset excludes numeric/length bounds, `oneOf`, recursion; enforce
  those in core post-validation (S068).
- **Licences:** IDyOM (GPL-3.0), jSymbolic (GPLv3), FMP notebooks (CC BY-NC-SA), mgeval (no licence), OEIS
  (CC BY-SA) must not be copied or bundled; reimplement from published definitions.
- **Opposing evidence:** expectation and tension are style/culture dependent (S006, S018) and not purely
  harmonic (S009); objective metrics do not establish quality (S032, S041, S042, S063); Turing-style tests are
  not valid quality measures (S034).
- **Owner actions:** obtain the MIDI Association RP-001/GM1 documents (not downloaded), approve any MusicXML XSD
  vendoring.

## Sources by category


### Music theory (7)

**S001** Johann Joseph Fux; trans. and ed. Alfred Mann with John Edmunds (1965). *The Study of Counterpoint: From Johann Joseph Fux's Gradus ad Parnassum*. W. W. Norton (Norton Library N277), ISBN 978-0-393-00277-5; original Latin 1725. No DOI; <https://wwnorton.co.uk/books/9780393002775-the-study-of-counterpoint>. Accessed 2026-11-30; verification: bibliographic record (Publisher listing wwnorton.co.uk; WorldCat OCLC 494781).

- Claim (whole work (species chapters not inspected)): Graded species pedagogy: cantus firmus plus added voices, each species with its own consonance, motion and dissonance rules.
- Limitations / opposing findings: Prescriptive pedagogy for one historical vocal style, not a perceptual model; partial translation.
- Provenance / licence: 1725 original public domain; Mann translation copyrighted - rules encoded in own words only.
- Decision: Species counterpoint (1st-5th) as an explicit toggleable rule set with rule IDs so critics can cite violated rules; fixtures with planted parallel fifths/octaves, unprepared dissonance, voice crossing.
- Informs: MG-204, MG-210, MG-216, MG-229, MG-230, MG-261

**S007** Fred Lerdahl; Carol L. Krumhansl (2007). *Modeling Tonal Tension*. Music Perception 24(4):329-366. DOI 10.1525/mp.2007.24.4.329; <https://doi.org/10.1525/mp.2007.24.4.329>. Accessed 2026-11-30; verification: abstract (Crossref API record api.crossref.org/works/10.1525/mp.2007.24.4.329).

- Claim (abstract): Tonal tension modelled from prolongational structure, pitch-space distance, surface dissonance and melodic attraction, compared with listener tension ratings.
- Limitations / opposing findings: Western tonal music; prolongational input needs analyst judgment; non-harmonic factors also drive tension (S009).
- Provenance / licence: Copyrighted article; citation and own-words paraphrase only.
- Decision: Tonal tension proxy (pitch-space distance + surface dissonance + attraction, phrase-level hierarchy) labelled 'tonal tension proxy', not emotion; test rise on dominant before PAC and fall on tonic.
- Informs: MG-216, MG-227, MG-228, MG-245, MG-262

**S008** Fred Lerdahl (2001). *Tonal Pitch Space*. Oxford University Press, ISBN 978-0-19-505834-5. DOI 10.1093/acprof:oso/9780195178296.001.0001; <https://doi.org/10.1093/acprof:oso/9780195178296.001.0001>. Accessed 2026-11-30; verification: bibliographic record (Crossref bibliographic query (book DOI and chapters 'Diatonic Space' pp. 41-88, 'Paths in Pitch Space' pp. 89-141)).

- Claim (chapters 'Diatonic Space' (pp. 41-88), 'Paths in Pitch Space' (pp. 89-141)): Quantitative basic-space model giving distances between pitches, chords and keys relative to a tonic; basis of the later tension model.
- Limitations / opposing findings: Western tonal; distances theory-derived, partially validated; formula pages not checked.
- Provenance / licence: Copyrighted book; bibliographic citation and own-words paraphrase only.
- Decision: Chord/region distance function as harmonic-distance core for tension proxy and modulation planner; fixture values for I-V, I-IV, I-ii hand-computed from the model.
- Informs: MG-152, MG-188, MG-206, MG-227, MG-228, MG-260, MG-262

**S010** Dorien Herremans; Elaine Chew (2016). *Tension ribbons: Quantifying and visualising tonal tension*. Proc. TENOR 2016, Cambridge UK, vol. 2, pp. 8-18. No DOI; <https://dorienherremans.com/content/tension-ribbons-quantifying-and-visualising-tonal-tension>. Accessed 2026-11-30; verification: abstract (Author page fetched; abstract via QMRO/CORE search listings).

- Claim (abstract (PDF fetch failed; section numbers unconfirmed)): Three spiral-array tension measures: cloud diameter, cloud momentum and tensile strain, visualised as ribbons over the score.
- Limitations / opposing findings: Few illustrative examples, no listener validation seen; pitch-only.
- Provenance / licence: Copyrighted conference paper; no code licence found; independent implementation only.
- Decision: Cloud diameter, momentum and tensile strain as three separate tonal descriptors with separate curves; chromatic vs diatonic fixtures.
- Informs: MG-216, MG-245, MG-260, MG-262, MG-276

**S012** Elaine Chew (2014). *Mathematical and Computational Modeling of Tonality: Theory and Applications*. Springer (Int. Series in Operations Research & Management Science). DOI 10.1007/978-1-4614-9475-1; <https://doi.org/10.1007/978-1-4614-9475-1>. Accessed 2026-11-30; verification: bibliographic record (Crossref API record api.crossref.org/works/10.1007/978-1-4614-9475-1 and chapter records).

- Claim (chapters 'The Spiral Array' (pp. 41-60), 'Determining Key Boundaries' (pp. 95-107)): Spiral array places pitches, chords and keys in one 3-D space; applied to key finding and key-boundary segmentation.
- Limitations / opposing findings: Western tonal; weights need tuning (sensitivity chapter pp. 193-222).
- Provenance / licence: Copyrighted book; bibliographic citation and own-words paraphrase only.
- Decision: Spiral-array embedding (centre of effect) for key finding and modulation segmentation beside key profiles; modulating C->G fixture compared with profile correlation.
- Informs: MG-228, MG-258, MG-260, MG-262

**S014** Dmitri Tymoczko (2006). *The Geometry of Musical Chords*. Science 313(5783):72-74. DOI 10.1126/science.1126287; <https://doi.org/10.1126/science.1126287>. Accessed 2026-11-30; verification: abstract (Crossref API record api.crossref.org/works/10.1126/science.1126287).

- Claim (abstract): Chords are points in orbifolds and voice leadings are line segments; efficient voice leading between similar chords relates to near-symmetry.
- Limitations / opposing findings: Theoretical geometry, not a perceptual study.
- Provenance / licence: Copyrighted article; citation and own-words paraphrase only.
- Decision: Voice-leading size as minimal-displacement assignment (permutation/octave invariant) as main optimisation term; brute-force small-chord oracle.
- Informs: MG-188, MG-206, MG-226, MG-227, MG-261

**S017** William E. Caplin (1998). *Classical Form: A Theory of Formal Functions for the Instrumental Music of Haydn, Mozart, and Beethoven*. Oxford University Press, ISBN 0-19-510480-3. DOI 10.1093/oso/9780195104806.001.0001; <https://doi.org/10.1093/oso/9780195104806.001.0001>. Accessed 2026-11-30; verification: bibliographic record (Crossref API record api.crossref.org/works/10.1093/oso/9780195104806.001.0001 and chapter records).

- Claim (chapters 'Sentence' (pp. 35-48), 'Period' (pp. 49-58)): Formal functions (beginning, middle, end); sentence (presentation, continuation, cadential) and period (antecedent, consequent) theme types defined by harmony and cadence.
- Limitations / opposing findings: Limited to Haydn, Mozart, Beethoven; other styles are extrapolation.
- Provenance / licence: Copyrighted book; bibliographic citation and own-words paraphrase only. Terms used as concepts with own definitions.
- Decision: Phrase architecture templates scoped 'classical-style': 8-bar sentence 2+2+4 with cadence, 8-bar period 4+4 HC then PAC; test cadence at bar 8 and basic-idea repetition.
- Informs: MG-153, MG-214, MG-224, MG-227, MG-244, MG-251, MG-266, MG-267


### Music cognition and expectation (10)

**S002** David Huron (2001). *Tone and Voice: A Derivation of the Rules of Voice-Leading from Perceptual Principles*. Music Perception 19(1):1-64. DOI 10.1525/mp.2001.19.1.1; <https://doi.org/10.1525/mp.2001.19.1.1>. Accessed 2026-11-30; verification: abstract (Crossref API record api.crossref.org/works/10.1525/mp.2001.19.1.1).

- Claim (abstract): Most traditional Western voice-leading rules follow from a small set of perceptual principles treated as axioms; auxiliary principles distinguish polyphony, homophony and close harmony.
- Limitations / opposing findings: Western practice and mostly Western-listener evidence; auxiliary principles are stylistic options.
- Provenance / licence: Copyrighted article; citation and own-words paraphrase only.
- Decision: Voice-leading cost terms derived from perceptual principles (pitch proximity, no crossing/shared parts, part independence) with texture style switches; unit test each term on chord-pair fixtures.
- Informs: MG-208, MG-210, MG-216, MG-226, MG-229, MG-234, MG-261

**S003** David Huron (2006). *Sweet Anticipation: Music and the Psychology of Expectation*. MIT Press (Bradford), Cambridge MA. DOI 10.7551/mitpress/6575.001.0001; <https://doi.org/10.7551/mitpress/6575.001.0001>. Accessed 2026-11-30; verification: bibliographic record (TAMU library record listing the DOI; MIT Press bookstore listing; Empirical Musicology Review 2007 review).

- Claim (publisher description and review summary): ITPRA theory: expectation-related feelings arise from imagination, tension, prediction, reaction and appraisal responses exploited by cadence, syncopation, meter and climax.
- Limitations / opposing findings: Broad, partly speculative; mostly Western examples; no calibrated emotion measure.
- Provenance / licence: Copyrighted book; bibliographic citation and own-words paraphrase only.
- Decision: Expectation/surprise curves are reported as predictability proxies, never as felt emotion; ITPRA terms only as descriptive tags in critic text.
- Informs: MG-205, MG-216, MG-224, MG-225, MG-245

**S004** Eugene Narmour (1990). *The Analysis and Cognition of Basic Melodic Structures: The Implication-Realization Model*. University of Chicago Press, ISBN 978-0-226-56845-4. No DOI; <https://librarycatalog.ecu.edu/catalog/443136>. Accessed 2026-11-30; verification: bibliographic record (ECU catalog record; content confirmed via full-text review: M. S. Royal, Music Theory Online 1.6 (1995)).

- Claim (per Royal review paras [8]-[17], [28]-[30]): Unclosed melodic intervals imply continuations classified by interval size and registral direction (process, duplication, reversal); closure suppresses implication.
- Limitations / opposing findings: Reviewer notes weak Gestalt grounding of reversal, ignored tempo, learned schemas may dominate; see S005, S006.
- Provenance / licence: Copyrighted book; bibliographic citation and own-words paraphrase only. MTO review paraphrased only.
- Decision: I-R descriptors (registral direction, intervallic difference, registral return, proximity, closure) as interval features; full set for analysis display, reduced model (S005) as default scorer.
- Informs: MG-189, MG-205, MG-216, MG-224, MG-225, MG-259

**S005** E. Glenn Schellenberg (1997). *Simplifying the Implication-Realization Model of Melodic Expectancy*. Music Perception 14(3):295-318. DOI 10.2307/40285723; <https://doi.org/10.2307/40285723>. Accessed 2026-11-30; verification: abstract (Crossref API record api.crossref.org/works/10.2307/40285723).

- Claim (abstract): A reduced I-R model with fewer predictors fits listener expectancy ratings better, and a two-factor version (pitch proximity, pitch reversal) loses no predictive power.
- Limitations / opposing findings: Fitted to Western listener datasets; fixed rules cannot model enculturation (S006, S018).
- Provenance / licence: Copyrighted article; citation and own-words paraphrase only.
- Decision: Two-factor proximity+reversal model as deterministic baseline melodic-expectation scorer behind an interface replaceable by a corpus model; compare both on shared fixtures.
- Informs: MG-189, MG-205, MG-225, MG-259

**S006** Marcus T. Pearce (2018). *Statistical learning and probabilistic prediction in music cognition: mechanisms of stylistic enculturation*. Annals of the New York Academy of Sciences 1423(1):378-395. DOI 10.1111/nyas.13654; <https://doi.org/10.1111/nyas.13654>. Accessed 2026-11-30; verification: full text (https://pmc.ncbi.nlm.nih.gov/articles/PMC6849749/).

- Claim (sections 'IDyOM', 'Statistical learning in musical enculturation', 'Conclusions'): Listeners acquire style regularities by statistical learning and predict probabilistically; IDyOM simulates expectation, segmentation and cross-cultural differences.
- Limitations / opposing findings: Correlational evidence; IDyOM handles symbolic monophony; boundary detection often weaker than rule models; expectation is style/culture dependent.
- Provenance / licence: Article CC BY 4.0. IDyOM software GPL-3.0 (github.com/mtpearce/idyom) - no linking or porting; clean-room reimplementation of the published method only.
- Decision: Optional clean-room variable-order n-gram melodic model trained only on user/project-owned material; report information content as corpus-relative predictability naming the corpus; test that one melody scores differently under two corpora.
- Informs: MG-204, MG-205, MG-216, MG-225, MG-258, MG-259

**S009** Morwaread M. Farbood (2012). *A Parametric, Temporal Model of Musical Tension*. Music Perception 29(4):387-428. DOI 10.1525/mp.2012.29.4.387; <https://doi.org/10.1525/mp.2012.29.4.387>. Accessed 2026-11-30; verification: abstract (Crossref API record api.crossref.org/works/10.1525/mp.2012.29.4.387).

- Claim (abstract): Harmony, pitch height, expectation, dynamics, tempo and syncopation all contribute to perceived tension; a trend-salience model with a moving window fits continuous ratings well.
- Limitations / opposing findings: Opposing finding to harmony-only tension; limited stimuli; free parameters.
- Provenance / licence: Copyrighted article; citation and own-words paraphrase only.
- Decision: Keep tonal tension separate from a composite narrative-energy curve (dynamics, register, density, tempo); never present tonal-only curve as overall tension; fixture with dynamics change under constant harmony.
- Informs: MG-213, MG-216, MG-244, MG-245, MG-262

**S015** Carol L. Krumhansl (1990). *Cognitive Foundations of Musical Pitch*. Oxford University Press (Oxford Psychology Series 17). DOI 10.1093/acprof:oso/9780195148367.001.0001; <https://doi.org/10.1093/acprof:oso/9780195148367.001.0001>. Accessed 2026-11-30; verification: bibliographic record (Crossref API record api.crossref.org/works/10.1093/acprof:oso/9780195148367.001.0001 and chapter records).

- Claim (chapters 'Quantifying tonal hierarchies and key distances' (pp. 16-49), 'A key-finding algorithm based on tonal hierarchies' (pp. 77-110)): Probe-tone ratings yield tonal-hierarchy key profiles used in a correlation-based key-finding algorithm.
- Limitations / opposing findings: Western listeners and contexts; the book itself treats non-Western/atonal hierarchies separately (pp. 240-270).
- Provenance / licence: Copyrighted book; bibliographic citation and own-words paraphrase only. Published profile numbers cited, not claimed culture-free.
- Decision: Krumhansl-Schmuckler key finding (24 rotated profiles) as baseline key descriptor reporting correlation as confidence; scale/cadence/modulation fixtures.
- Informs: MG-152, MG-228, MG-258, MG-260

**S016** David Temperley (2001). *The Cognition of Basic Musical Structures*. MIT Press, ISBN 0-262-20134-8. No DOI; <https://penguinrandomhouse.com/books/659042/the-cognition-of-basic-musical-structures-by-david-temperley>. Accessed 2026-11-30; verification: publisher page (Distributor listing fetched; reviews indexed in Crossref (10.1525/mp.2005.23.2.189)).

- Claim (publisher description; key chapter (number unconfirmed)): Preference-rule systems infer meter, phrase, streams, spelling, harmony and key; key chapter refines Krumhansl-Schmuckler and handles modulation.
- Limitations / opposing findings: Hand-set weights; tuned on common-practice music.
- Provenance / licence: Copyrighted book; bibliographic citation and own-words paraphrase only. Melisma software licence not checked - not reusable by assumption.
- Decision: Analyzers as weighted preference-rule scoring with named weights so the theorist role can explain choices; spelling/key regression fixtures.
- Informs: MG-204, MG-228, MG-258, MG-260, MG-261

**S018** Carol L. Krumhansl; Pekka Toivanen; Tuomas Eerola; Petri Toiviainen; Topi Jarvinen; Jukka Louhivuori (2000). *Cross-cultural music cognition: cognitive methodology applied to North Sami yoiks*. Cognition 76(1):13-58. DOI 10.1016/S0010-0277(00)00068-8; <https://doi.org/10.1016/S0010-0277(00)00068-8>. Accessed 2026-11-30; verification: abstract (Europe PMC record PMID 10822042).

- Claim (abstract): Listener groups with different enculturation differed in melodic continuation judgments for yoiks; corpus-trained models reproduced corpus-specific tone statistics.
- Limitations / opposing findings: Small corpus (18 yoiks); opposing evidence against culture-free expectation weights.
- Provenance / licence: Copyrighted article; citation and own-words paraphrase only.
- Decision: Expectation and key-profile weights are style parameters with Western common practice only as named default; critic attaches a style-assumption note; pentatonic profile test changes rankings.
- Informs: MG-152, MG-204, MG-215, MG-216, MG-225, MG-250, MG-258

**S120** Paul von Hippel; David Huron (2000). *Why Do Skips Precede Reversals? The Effect of Tessitura on Melodic Structure*. Music Perception 18(1):59-85. DOI 10.2307/40285901; <https://doi.org/10.2307/40285901>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.2307/40285901).

- Claim (Crossref record; article text not read): Bibliographic record and title only: the article asks why melodic skips are followed by reversals and attributes the pattern to tessitura (register constraints), i.e. a statistical regression effect rather than a melodic gap-fill principle; standard attribution.
- Limitations / opposing findings: Bibliographic record only; the regression-to-the-mean reading is stated from the title and its standard citation, not from the text; Western melodies; it does not say what listeners prefer.
- Provenance / licence: University of California Press copyright; cited, not reproduced.
- Decision: MG-290 treats post-skip reversal and gap-fill counts as confounded with register: a random pitch order inside a fixed range is a competing explanation for high interval.gap_fill and melody.leap_recovery values, so the backlog requires a register-matched null before either is read as melodic shaping.
- Informs: MG-290


### Rhythm, groove and expressive performance (9)

**S019** H. Christopher Longuet-Higgins; Christopher S. Lee (1984). *The Rhythmic Interpretation of Monophonic Music*. Music Perception 1(4):424-441. DOI 10.2307/40285271; <https://doi.org/10.2307/40285271>. Accessed 2026-11-30; verification: bibliographic record (Semantic Scholar record; Scilit record).

- Claim (primary text not read; secondary summaries (Fitch & Rosenfeld 2007)): Origin of the LHL syncopation measure: metrical-hierarchy weights, syncopation when a rest/tie falls on a stronger position than the preceding onset (as summarised by later literature).
- Limitations / opposing findings: Monophonic, needs declared meter, duple-oriented weights; validation questioned in later literature.
- Provenance / licence: Copyrighted article; citation and own-words paraphrase only.
- Decision: LHL syncopation as reference rhythmic-complexity descriptor per voice against declared meter; all-on-beat = 0 fixture and hand-computed off-beat fixture.
- Informs: MG-190, MG-207, MG-231, MG-263, MG-275

**S020** Maria A. G. Witek; Eric F. Clarke; Mikkel Wallentin; Morten L. Kringelbach; Peter Vuust (2014). *Syncopation, Body-Movement and Pleasure in Groove Music*. PLOS ONE 9(4):e94446. DOI 10.1371/journal.pone.0094446; <https://doi.org/10.1371/journal.pone.0094446>. Accessed 2026-11-30; verification: full text (https://journals.plos.org/plosone/article?id=10.1371/journal.pone.0094446).

- Claim (Abstract; Results 'Predictor Contributions'; Discussion para 1): Ratings of wanting to move and pleasure for 50 funk drum breaks follow an inverted U over syncopation, medium syncopation highest.
- Limitations / opposing findings: Self-report only, single genre, uncontrolled playback, 66 participants.
- Provenance / licence: CC BY 4.0 text.
- Decision: Syncopation target is a genre-conditioned band with middle optimum, never maximised; fixtures low/medium/high scored highest at medium under groove profile.
- Informs: MG-207, MG-215, MG-216, MG-232, MG-250, MG-273, MG-274

**S021** Godfried T. Toussaint (2005). *The Euclidean Algorithm Generates Traditional Musical Rhythms*. Proc. BRIDGES 2005 Renaissance Banff, pp. 47-56. No DOI; <https://archive.bridgesmathart.org/2005/bridges2005-47.html>. Accessed 2026-11-30; verification: abstract (https://archive.bridgesmathart.org/2005/bridges2005-47.html).

- Claim (abstract): Euclid's algorithm structure distributes k onsets as evenly as possible over n pulses and reproduces many traditional timelines.
- Limitations / opposing findings: Evenness is not stylistic fit; rotations distinct; not a perceptual study.
- Provenance / licence: No licence stated - treat text as copyrighted; algorithm is published (2005).
- Decision: E(k,n,rotation) primitive; tests onset count k, gaps differ by at most 1, reviewed small-case strings (e.g. E(3,8) tresillo up to rotation).
- Informs: MG-187, MG-190, MG-209, MG-231, MG-232, MG-233, MG-236, MG-237, MG-243

**S022** F. Gomez; A. Melvin; D. Rappaport; G. T. Toussaint (2005). *Mathematical Measures of Syncopation*. Proc. BRIDGES 2005, pp. 73-84. No DOI; <https://archive.bridgesmathart.org/2005/bridges2005-73.html>. Accessed 2026-11-30; verification: abstract (https://archive.bridgesmathart.org/2005/bridges2005-73.html).

- Claim (abstract): Proposes the weighted note-to-beat distance syncopation measure and compares it with other measures on rhythms from several traditions.
- Limitations / opposing findings: Corpus comparison without listeners; single-voice timelines.
- Provenance / licence: No licence stated - copyrighted; formula implemented independently.
- Decision: Catalog carries LHL and WNBD and reports both plus their rank correlation; calibration chooses per genre.
- Informs: MG-263, MG-273, MG-275, MG-287

**S023** W. Tecumseh Fitch; Andrew J. Rosenfeld (2007). *Perception and Production of Syncopated Rhythms*. Music Perception 25(1):43-58. DOI 10.1525/mp.2007.25.1.43; <https://doi.org/10.1525/mp.2007.25.1.43>. Accessed 2026-11-30; verification: abstract (Crossref API record api.crossref.org/works/10.1525/mp.2007.25.1.43).

- Claim (abstract): Highly syncopated rhythms often caused listeners to reset the felt pulse and were reproduced and remembered worse.
- Limitations / opposing findings: Lab tapping tasks, small rhythm set, no groove/pleasure ratings.
- Provenance / licence: Copyrighted article; citation and own-words paraphrase only.
- Decision: Critic flags patterns implying pulse reset; localiser tests whether a shifted downbeat explains onsets better; fixture re-interpreted at lower score.
- Informs: MG-207, MG-216, MG-263, MG-272

**S024** Guy Madison (2006). *Experiencing Groove Induced by Music: Consistency and Phenomenology*. Music Perception 24(2):201-208. DOI 10.1525/mp.2006.24.2.201; <https://doi.org/10.1525/mp.2006.24.2.201>. Accessed 2026-11-30; verification: bibliographic record (Semantic Scholar record; abstract via search snippets).

- Claim (abstract (search snippet)): Defines groove as the urge to move and reports considerable inter-listener agreement over 64 recordings.
- Limitations / opposing findings: Audio recordings; agreement does not identify causal features.
- Provenance / licence: Copyrighted article; citation and own-words paraphrase only.
- Decision: Listening-test groove items use this operational wording and report per-item rater agreement.
- Informs: MG-264, MG-284, MG-285

**S025** Petr Janata; Stefan T. Tomic; Jason M. Haberman (2012). *Sensorimotor coupling in music and the psychology of the groove*. Journal of Experimental Psychology: General 141(1):54-75. DOI 10.1037/a0024208; <https://doi.org/10.1037/a0024208>. Accessed 2026-11-30; verification: abstract (Crossref API record api.crossref.org/works/10.1037/a0024208; https://zenodo.org/record/997607).

- Claim (abstract): Groove is broadly understood as a pleasurable drive to move, rated reliably, and associated with easier sensorimotor coupling.
- Limitations / opposing findings: Young adult sample, commercial excerpts, correlational.
- Provenance / licence: APA copyright; Zenodo author copy CC BY-NC 4.0.
- Decision: Cross-track groove descriptor measures shared-pulse coherence (inter-track onset alignment), not raw density.
- Informs: MG-208, MG-232, MG-234, MG-264, MG-285

**S026** Anders Friberg; Roberto Bresin; Johan Sundberg (2006). *Overview of the KTH rule system for musical performance*. Advances in Cognitive Psychology 2(2-3):145-161. DOI 10.2478/v10053-008-0052-x; <https://doi.org/10.2478/v10053-008-0052-x>. Accessed 2026-11-30; verification: abstract (Semantic Scholar record; DOAJ listing).

- Claim (abstract): A set of combinable performance rules (phrasing, micro-timing, grooves, articulation, tension, ensemble timing, noise) renders a score expressively; limitations discussed.
- Limitations / opposing findings: Mainly Western-tuned; rule combination heuristic.
- Provenance / licence: Open access CC BY-NC-ND; Director Musices software licence not checked - rules implemented from descriptions, no code.
- Decision: Expression as stack of independently weighted deterministic rules with quantity parameter; all quantities 0 must be byte-identical identity.
- Informs: MG-212, MG-248, MG-268

**S027** Neil P. McAngus Todd (1992). *The dynamics of dynamics: A model of musical expression*. Journal of the Acoustical Society of America 91(6):3540-3550. DOI 10.1121/1.402843; <https://doi.org/10.1121/1.402843>. Accessed 2026-11-30; verification: bibliographic record (Semantic Scholar record; abstract summaries via search).

- Claim (abstract (secondary summaries)): Phrase-level dynamics modelled as crescendo-decrescendo arches tied to phrase structure and coupled to tempo.
- Limitations / opposing findings: Coupling may be style-specific; later work found the model incomplete.
- Provenance / licence: Copyright Acoustical Society of America.
- Decision: Phrase-arch velocity/tempo curve with switchable coupling (off by default for non-classical profiles); 4-bar phrase peak and boundary-return fixture.
- Informs: MG-212, MG-248, MG-268


### MIR, self-similarity and symbolic feature sets (9)

**S013** Christopher Harte; Mark Sandler; Martin Gasser (2006). *Detecting harmonic change in musical audio*. Proc. 1st ACM Workshop on Audio and Music Computing Multimedia (AMCMM '06), pp. 21-26. DOI 10.1145/1178723.1178727; <https://doi.org/10.1145/1178723.1178727>. Accessed 2026-11-30; verification: bibliographic record (Crossref API record api.crossref.org/works/10.1145/1178723.1178727; content via search snippets).

- Claim (not confirmed beyond abstract-level descriptions): Chroma projected to a 6-D tonal centroid; distance between neighbouring centroids gives a harmonic change function whose peaks mark chord changes.
- Limitations / opposing findings: Audio method; symbolic use is our adaptation; later work reports improvements.
- Provenance / licence: Copyrighted article; citation and own-words paraphrase only.
- Decision: Per-beat 6-D tonal centroid from MIDI pitch-class weights and harmonic-change curve, labelled 'adapted from an audio method'; block-chord fixture with known change points.
- Informs: MG-258, MG-260, MG-262, MG-266

**S028** Jonathan Foote (2000). *Automatic audio segmentation using a measure of audio novelty*. Proc. IEEE ICME 2000, New York, pp. 452-455. DOI 10.1109/ICME.2000.869637; <https://doi.org/10.1109/ICME.2000.869637>. Accessed 2026-11-30; verification: bibliographic record (FMP bibtex record (audiolabs-erlangen.de); doi.org resolves (HTTP 302) to IEEE Xplore document 869637).

- Claim (method as described in FMP notebook C4S4 / FMP book section 4.4.1): Boundaries appear as checkerboard blocks in a self-similarity matrix; correlating a tapered checkerboard kernel along the diagonal gives a novelty curve.
- Limitations / opposing findings: Audio-oriented; feature- and kernel-size dependent; detects but does not label repeats.
- Provenance / licence: IEEE copyright.
- Decision: Symbolic bar-feature SSM with checkerboard novelty, kernel sizes in bars, O(B^2) capped; AABA fixture peaks at section changes.
- Informs: MG-214, MG-266, MG-269, MG-276

**S029** Meinard Muller (2021). *Fundamentals of Music Processing: Using Python and Jupyter Notebooks (2nd ed.)*. Springer, ISBN 978-3-030-69807-2. DOI 10.1007/978-3-030-69808-9; <https://doi.org/10.1007/978-3-030-69808-9>. Accessed 2026-11-30; verification: publisher page (https://www.audiolabs-erlangen.de/fau/professor/mueller/bookFMP ; FMP licence page C0).

- Claim (section 4.4.1 (via notebook C4S4)): Textbook and notebooks covering representations, structure analysis (self-similarity, novelty), tempo and beat.
- Limitations / opposing findings: Audio-centric; symbolic adaptation required.
- Provenance / licence: Book copyright Springer; FMP notebooks CC BY-NC-SA 4.0 - no text/figures copied; libfmp reported MIT; reimplement in C++.
- Decision: Algorithm reference for SSM, novelty and recurrence; no FMP text or figures in repository.
- Informs: MG-266, MG-269, MG-275

**S030** Hao-Wen Dong; Ke Chen; Julian McAuley; Taylor Berg-Kirkpatrick (2020). *MusPy: A Toolkit for Symbolic Music Generation*. Proc. 21st ISMIR 2020 (arXiv:2008.01951). DOI 10.48550/arXiv.2008.01951; <https://doi.org/10.48550/arXiv.2008.01951>. Accessed 2026-11-30; verification: abstract (https://arxiv.org/abs/2008.01951 ; https://github.com/salu133445/muspy ; metrics documentation).

- Claim (abstract; metrics documentation page): Open-source library whose metrics include pitch range, pitch-class entropy, scale consistency, polyphony, empty-beat rate, drum-pattern and groove consistency.
- Limitations / opposing findings: Groove consistency assumes constant meter, undefined for <2 bars; metrics not perceptually validated.
- Provenance / licence: Software MIT; reimplemented in C++ with attribution, no code copied.
- Decision: Compatible C++ definitions with explicit NaN/single-bar handling; repeated-bar groove consistency 1.0 fixture.
- Informs: MG-192, MG-257, MG-258, MG-263, MG-265, MG-275

**S031** Cory McKay; Julie E. Cumming; Ichiro Fujinaga (2018). *jSymbolic 2.2: Extracting Features from Symbolic Music for use in Musicological and MIR Research*. Proc. 19th ISMIR 2018, Paris. No DOI; <https://ismir2018.ismir.net/doc/pdfs/26_Paper.pdf>. Accessed 2026-11-30; verification: abstract (Search results quoting abstract; https://jmir.sourceforge.net/jSymbolic.html ; SourceForge project licence).

- Claim (abstract): Extractor with 246 unique features across pitch, melody/intervals, chords, rhythm, instrumentation, texture and dynamics.
- Limitations / opposing findings: Descriptive, many correlated features.
- Provenance / licence: jMIR/jSymbolic GPLv3 - not linked or copied; reimplement from published definitions only.
- Decision: Feature list used as coverage checklist for the descriptor catalog; correlated-feature audit before weighting.
- Informs: MG-257, MG-258, MG-259, MG-263, MG-265, MG-275


**S1261** Colin Raffel (2016). *Learning-Based Methods for Comparing Sequences, with Applications to Audio-to-MIDI Alignment and Matching*. PhD thesis, Columbia University. Dataset: the Lakh MIDI Dataset v0.1; <https://colinraffel.com/projects/lmd/>. Accessed 2026-12-18; verification: project page read 2026-12-18.

- Claim (project page): LMD-full has 176,581 MIDI files, deduplicated by MD5 and named by checksum. LMD-matched is a subset of 45,129 files matched to Million Song Dataset entries, with match confidence in match_scores.json. LMD-aligned is the same files aligned to MSD preview audio.
- Limitations / opposing findings: A few thousand files are likely corrupt. Deduplication is by MD5 only, so near-duplicate transcriptions remain. Matching is "intentionally somewhat invariant to differences in instrumentation", so harmonically similar songs can be mismatched (the page's example is house transcriptions matched to remixes). The files are transcriptions of mostly copyrighted songs by unknown transcribers, and no musical quality label exists: "written by a person" does not mean "good".
- Provenance / licence: CC-BY 4.0 (dataset). Downloaded to MidiGenesis-tmp/lakh under the owner's approval and the CLAUDE.md amendment 31796961f. Statistics only: no MIDI file, excerpt or note sequence enters any repository, the product or the paper. Attribution: cite Raffel 2016 and the MSD (S1262).
- Decision: Per-genre metric distributions (MG-3705) and one-sided human-range terms (MG-3706), on LMD-matched only, with near-duplicates and corrupt files removed and an artist-level split. Never a quality target without the MG-3707 gate and agreement with the owner's picks.
- Informs: MG-3704, MG-3705, MG-3706, MG-3707

**S1262** Thierry Bertin-Mahieux; Daniel P. W. Ellis; Brian Whitman; Paul Lamere (2011). *The Million Song Dataset*. Proc. 12th ISMIR 2011, pp. 591-596. <http://millionsongdataset.com/>. Accessed 2026-12-18; verification: citation as given on the Lakh project page (S1261). The MSD site itself refused connections on 2026-12-18 and was not read.

- Claim (via S1261): The metadata and track identifiers that LMD-matched files are matched to; it supplies artist and track identity for the artist-level split and the join to genre labels.
- Limitations / opposing findings: The MSD site was not reachable for verification. The Last.fm tag companion dataset was not verified and is not used until it is read.
- Provenance / licence: Citation only. Identifiers and metadata are used for joins; no audio is used.
- Decision: The join key for genre labels (S1263, S1264) and for the artist split. The track list (unique_tracks.txt: track id, song id, artist, title) was downloaded with the owner's approval and supplies the artist key.
- Informs: MG-3705

**S1263** Hendrik Schreiber (2015). *Improving Genre Annotations for the Million Song Dataset*. Proc. 16th ISMIR 2015, Malaga, pp. 241-247. Dataset: tagtraum genre annotations CD1/CD2/CD2C; <https://www.tagtraum.com/msd_genre_datasets.html>. Accessed 2026-12-18; verification: dataset page read 2026-12-18.

- Claim (dataset page): CD1 has 133,676 labels, built from BGD, LFMGD and Top-MAGD with the same labels as Top-MAGD. CD2 has 280,831 labels and adds Metal and Punk (International = World; Vocal removed); some of its labels are ambiguous. CD2C has 191,401 labels: CD2 without the ambiguous annotations.
- Limitations / opposing findings: The labels are coarse genres, not styles. Funk is not a label and falls under a broader class (to be read from the label file, not assumed); Industrial is not a label either (Metal or Electronic). The CD2C label list was not read from the page itself.
- Provenance / licence: "Research only, strictly non-commercial." Used only inside research statistics. It never ships with the product or enters the repository; only the derived counts and per-genre metric summaries are recorded.
- Decision: Primary genre source for MG-3705: CD2C, with a single, unambiguous label per MSD track. The per-genre n is reported, and a genre with fewer than 200 matched files after filtering gets no profile.
- Informs: MG-3705, MG-3706

**S1264** Last.fm dataset, the official song tags and song similarity collection for the Million Song Dataset (S1262); <http://millionsongdataset.com/lastfm/>. Cite the MSD publication (S1262) and name this web resource. Accessed 2026-12-18; verification: page read over plain HTTP on 2026-12-18 by the research lead (it was first relayed by engineering, then re-read independently; the HTTPS and mirror attempts had failed).

- Claim (dataset page): 943,347 MSD tracks matched to Last.fm; 505,216 tracks with at least one tag; 522,366 unique tags; 8,598,630 track-tag pairs. Built from the Last.fm API track methods getTopTags and getSimilar. The downloaded lastfm_tags.db has tables tags, tids and tid_tag(tid, tag, val), with val from 0 to 100 and a track's strongest tag at 100 (read from the file).
- Limitations / opposing findings: The page warns that matching errors exist between MSD songs and tracks, and that Last.fm data was matched using songs, so it is likely affected; a partial list of untrusted song-track pairs is linked. Social tags are noisy, popularity-biased and unevenly covered. A tag says what listeners called a track, not its style.
- Provenance / licence: "Research only, strictly non-commercial." The page also says Last.fm has the right to advertise and refer to any work derived from the dataset. Downloaded to MidiGenesis-tmp/lakh/lastfm under the owner's approval ("yes, download all three"). Research statistics only; nothing enters a repository or the product.
- Decision: The funk and industrial tag rule of research-lakh.md 2.5 (val >= 50 relative to the track's strongest tag, top 3 tags, at least 3 tags, conflicts excluded), reported as a separate tier. Observed: funk 78 and industrial 44 Lakh tracks, so they are descriptive only. The untrusted-pairs list is to be applied as an exclusion if downloaded.
- Informs: MG-3705, MG-3706

### Evaluation of generative music and human studies (20)

**S032** Li-Chia Yang; Alexander Lerch (2020). *On the evaluation of generative models in music*. Neural Computing and Applications 32:4773-4784. DOI 10.1007/s00521-018-3849-7; <https://doi.org/10.1007/s00521-018-3849-7>. Accessed 2026-11-30; verification: abstract (Semantic Scholar record; Georgia Tech lab summary).

- Claim (abstract / author summary): Absolute feature statistics plus intra-set and inter-set distance distributions compared by KL divergence and overlapped area.
- Limitations / opposing findings: Authors state it does not measure creativity or aesthetic quality and does not replace listening.
- Provenance / licence: Springer copyright; mgeval reference code has no licence file - not copied.
- Decision: Generator-vs-reference comparisons report intra/inter-set distributions with overlap and KL, labelled 'similarity to reference' never 'quality'; identical-set overlap ~1 fixture.
- Informs: MG-141, MG-192, MG-253, MG-275, MG-276, MG-286

**S033** Alexander Lerch; Claire Arthur; Nick Bryan-Kinns; Corey Ford; Qianyi Sun; Ashvala Vinay (2025). *Survey on the Evaluation of Generative Models in Music*. ACM Computing Surveys 58 (pp. 1-36). DOI 10.1145/3769106; <https://doi.org/10.1145/3769106>. Accessed 2026-11-30; verification: abstract (Semantic Scholar record; https://arxiv.org/abs/2506.05104).

- Claim (abstract): Interdisciplinary review of evaluation targets (output vs use), methods and metrics, weighing subjective/objective and qualitative/quantitative approaches.
- Limitations / opposing findings: Survey; does not quantify metric-human agreement.
- Provenance / licence: Open access CC BY (per Semantic Scholar).
- Decision: Every reported number declares target (output vs use), method type and metric limits; checklist for MG-145 protocol.
- Informs: MG-141, MG-145, MG-192, MG-287, MG-290, MG-291

**S034** Christopher Ariza (2009). *The Interrogator as Critic: The Turing Test and the Evaluation of Generative Music Systems*. Computer Music Journal 33(2):48-70. DOI 10.1162/comj.2009.33.2.48; <https://doi.org/10.1162/comj.2009.33.2.48>. Accessed 2026-11-30; verification: bibliographic record (Semantic Scholar record; Project MUSE first-page excerpt via search).

- Claim (opening excerpt): Human-or-machine listener surveys are not valid Turing tests and are often uncritically accepted as success evidence.
- Limitations / opposing findings: Conceptual critique; full text not read.
- Provenance / licence: MIT Press copyright.
- Decision: Blind protocol does not use human-vs-machine discrimination as quality; rated attributes and paired preference instead.
- Informs: MG-145, MG-284, MG-285

**S035** Anna Jordanous (2012). *A Standardised Procedure for Evaluating Creative Systems: Computational Creativity Evaluation Based on What it is to be Creative*. Cognitive Computation 4(3):246-279. DOI 10.1007/s12559-012-9156-1; <https://doi.org/10.1007/s12559-012-9156-1>. Accessed 2026-11-30; verification: abstract (Semantic Scholar record; Springer abstract via search).

- Claim (abstract): SPECS: define creativity for the system, derive standards, then test against them; demonstrated on improvisation systems.
- Limitations / opposing findings: Domain-specific, partly subjective definitions.
- Provenance / licence: Springer copyright.
- Decision: Human studies pre-register their criteria per genre/task before data collection.
- Informs: MG-145, MG-216, MG-285

**S036** Kat Agres; Jamie Forth; Geraint A. Wiggins (2016). *Evaluation of Musical Creativity and Musical Metacreation Systems*. ACM Computers in Entertainment 14(3), article 3. DOI 10.1145/2967506; <https://doi.org/10.1145/2967506>. Accessed 2026-11-30; verification: abstract (Semantic Scholar record).

- Claim (abstract): Creativity claims are rarely tested objectively; recommends evaluation via audience perception/cognition/affect and internal evaluation mechanisms.
- Limitations / opposing findings: Position/review paper; no single validated metric.
- Provenance / licence: ACM copyright.
- Decision: Critic is an internal feedback mechanism whose scores are validated against listener data, never self-certified.
- Informs: MG-216, MG-219, MG-283, MG-287

**S037** ITU-R (2015). *Recommendation ITU-R BS.1534-3: Method for the subjective assessment of intermediate quality level of audio systems (MUSHRA)*. ITU Radiocommunication Sector, BS Series. No DOI; <https://www.itu.int/rec/R-REC-BS.1534>. Accessed 2026-11-30; verification: official page (https://www.itu.int/rec/R-REC-BS.1534).

- Claim (recommendation page version table): Official in-force method for subjective assessment of intermediate audio quality (versions 2001-2015).
- Limitations / opposing findings: Reference-based codec/system quality method; method details not read; not a composition-quality method.
- Provenance / licence: ITU copyright; cite, do not reproduce.
- Decision: MUSHRA-style design only for render comparisons with a reference; composition uses reference-free ratings and paired comparison.
- Informs: MG-145, MG-269, MG-284, MG-294

**S038** ITU-R (2015). *Recommendation ITU-R BS.1116-3: Methods for the subjective assessment of small impairments in audio systems*. ITU-R BS Series. No DOI; <https://www.itu.int/rec/R-REC-BS.1116>. Accessed 2026-11-30; verification: official page (https://www.itu.int/rec/R-REC-BS.1116).

- Claim (recommendation page): Official in-force method for detecting small audio impairments.
- Limitations / opposing findings: Small-impairment method, not musical preference.
- Provenance / licence: ITU copyright.
- Decision: Used only for audio-path render/regression differences, never for composition evaluation.
- Informs: MG-269, MG-284, MG-294

**S039** Ralph Allan Bradley; Milton E. Terry (1952). *Rank Analysis of Incomplete Block Designs: I. The Method of Paired Comparisons*. Biometrika 39(3/4):324-345. DOI 10.2307/2334029; <https://doi.org/10.2307/2334029>. Accessed 2026-11-30; verification: bibliographic record (Scilit and bibliographic records via search (JSTOR 2334029)).

- Claim (bibliographic record (model statement is the standard form)): Origin of the Bradley-Terry paired-comparison model with latent item worths.
- Limitations / opposing findings: Assumes independent comparisons, one latent scale, no ties/rater effects without extensions.
- Provenance / licence: Biometrika Trust/OUP copyright; model is mathematics.
- Decision: Paired preferences fitted with deterministic MM Bradley-Terry with confidence intervals; synthetic known-worth recovery fixture.
- Informs: MG-274, MG-283, MG-285, MG-286

**S040** Andrew F. Hayes; Klaus Krippendorff (2007). *Answering the Call for a Standard Reliability Measure for Coding Data*. Communication Methods and Measures 1(1):77-89. DOI 10.1080/19312450709336664; <https://doi.org/10.1080/19312450709336664>. Accessed 2026-11-30; verification: abstract (Semantic Scholar record; abstract fragments via search).

- Claim (abstract): Proposes Krippendorff's alpha as standard inter-coder reliability for any number of raters, missing data and measurement levels.
- Limitations / opposing findings: Acceptability thresholds not confirmed in this source - not cited to it.
- Provenance / licence: Taylor & Francis copyright.
- Decision: Human studies report Krippendorff's alpha with level matched to scale; perfect-agreement alpha=1 fixture.
- Informs: MG-284, MG-285, MG-287

**S041** Zongyu Yin; Federico Reuben; Susan Stepney; Tom Collins (2023). *Deep learning's shallow gains: a comparative evaluation of algorithms for automatic music generation*. Machine Learning 112:1785-1822. DOI 10.1007/s10994-023-06309-w; <https://doi.org/10.1007/s10994-023-06309-w>. Accessed 2026-11-30; verification: abstract (Semantic Scholar record).

- Claim (abstract): In blind ratings by 50 knowledgeable listeners the best deep model was equivalent to a non-deep Markov method and all systems were rated below human music.
- Limitations / opposing findings: Classical idioms only, 50 participants, short excerpts.
- Provenance / licence: Open access CC BY.
- Decision: Benchmarks include simple non-neural baselines and human-composed controls and use equivalence testing; six rating dimensions as starting questionnaire.
- Informs: MG-141, MG-284, MG-285, MG-286, MG-291

**S042** Lucas Theis; Aaron van den Oord; Matthias Bethge (2015). *A note on the evaluation of generative models*. arXiv:1511.01844 (stat.ML). DOI 10.48550/arXiv.1511.01844; <https://doi.org/10.48550/arXiv.1511.01844>. Accessed 2026-11-30; verification: abstract (https://arxiv.org/abs/1511.01844).

- Claim (abstract): Log-likelihood, Parzen estimates and perceived sample quality are largely independent; evaluate on the intended application.
- Limitations / opposing findings: Image examples; transfer to music inferred.
- Provenance / licence: arXiv non-exclusive licence.
- Decision: No single objective metric serves as quality proxy in the release gate unless MG-287 shows listener correlation; otherwise diagnostic only.
- Informs: MG-273, MG-287, MG-291

**S063** Bob L. Sturm; Oded Ben-Tal; Una Monaghan; Nick Collins; Dorien Herremans; Elaine Chew; Gaetan Hadjeres; Emmanuel Deruty; Francois Pachet (2019). *Machine learning research that matters for music creation: A case study*. Journal of New Music Research 48(1):36-55. DOI 10.1080/09298215.2018.1515233; <https://doi.org/10.1080/09298215.2018.1515233>. Accessed 2026-11-30; verification: abstract (Kingston University repository record; author page).

- Claim (abstract): Generation research is judged by metrics or listening tests rather than practitioner usefulness; practitioner collaboration and a concert yielded lessons.
- Limitations / opposing findings: Opposing view: technical novelty and benchmarks do not show creative usefulness.
- Provenance / licence: Taylor & Francis copyright.
- Decision: Discovery-lab and diversity results reported as candidates for audition, never quality claims; diversity/constraint metrics separate from any musical-value statement.
- Informs: MG-219, MG-253, MG-255, MG-279, MG-281, MG-290


**S110** Hyndman, R. J.; Fan, Y. (1996). *Sample Quantiles in Statistical Packages*. The American Statistician 50(4):361-365. DOI 10.1080/00031305.1996.10473566; <https://doi.org/10.1080/00031305.1996.10473566>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.1080/00031305.1996.10473566).

- Claim (title/scope; text not read): statistical packages use several sample quantile definitions; definition 7 interpolates linearly between order statistics at position (n - 1)p.
- Limitations / opposing findings: Only the Crossref record was verified; the formula is the standard statement of definition 7, cross-checked against Python `statistics.quantiles(method="inclusive")` by the MG-273 oracle. Statistics method paper; says nothing about musical targets.
- Provenance / licence: ASA / Taylor & Francis article; cited, not reproduced.
- Decision: MG-273 calibration bands use definition-7 quantiles of calibration-split values of original synthetic reference pieces; descriptive bands, never quality targets.
- Informs: MG-273


**S114** Frank Wilcoxon (1945). *Individual Comparisons by Ranking Methods*. Biometrics Bulletin 1(6):80-83. DOI 10.2307/3001968; <https://doi.org/10.2307/3001968>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.2307/3001968).

- Claim (Crossref record; article text not read): Introduces rank tests for paired and unpaired comparisons; standard attribution of the signed-rank test on paired differences (ranks of absolute differences summed by sign).
- Limitations / opposing findings: Only the bibliographic record was verified; the test is used in its standard textbook form (zeros dropped, mid-ranks, exact permutation distribution) and checked against an independent brute-force oracle. Says nothing about music or listeners.
- Provenance / licence: Biometrics Bulletin (International Biometric Society / JSTOR); cited, not reproduced; own implementation.
- Decision: MG-285 implements the preregistered signed-rank test with an exact two-sided p from the tied-rank permutation distribution; MG-286 reuses it for paired metric differences.
- Informs: MG-285, MG-286

**S115** B. Efron (1979). *Bootstrap Methods: Another Look at the Jackknife*. The Annals of Statistics 7(1):1-26. DOI 10.1214/aos/1176344552; <https://doi.org/10.1214/aos/1176344552>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.1214/aos/1176344552).

- Claim (Crossref record; article text not read): Introduces the bootstrap: estimating the sampling distribution of a statistic by resampling the observed data with replacement; standard attribution.
- Limitations / opposing findings: Bibliographic record only; the percentile interval used here is a common simple variant with known coverage limits for small samples and skewed statistics; no claim of exact coverage is made.
- Provenance / licence: Institute of Mathematical Statistics article; cited, not reproduced; own implementation.
- Decision: MG-285 reports percentile bootstrap intervals of the rank-biserial effect (pairs resampled, 10 000 resamples, preregistered seed); MG-286 and MG-287 reuse the same resampling for metric differences and correlations.
- Informs: MG-285, MG-286, MG-287

**S116** Dave S. Kerby (2014). *The Simple Difference Formula: An Approach to Teaching Nonparametric Correlation*. Comprehensive Psychology 3, article 11.IT.3.1. DOI 10.2466/11.IT.3.1; <https://doi.org/10.2466/11.IT.3.1>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.2466/11.IT.3.1).

- Claim (Crossref record; article text not read): Presents the simple difference formula for rank-biserial correlation (proportion of favourable minus unfavourable evidence), including the matched-pairs form r = (W+ - W-) / (W+ + W-).
- Limitations / opposing findings: Bibliographic record only; the matched-pairs formula is stated from standard usage and verified on hand-computed cases; it is an effect size on ranks, not a measure of musical quality.
- Provenance / licence: SAGE / Comprehensive Psychology article; cited, not reproduced.
- Decision: MG-285 reports the preregistered matched-pairs rank-biserial effect size with this formula (0 when there is no non-zero difference); MG-286 reuses it for metric differences.
- Informs: MG-285, MG-286

**S117** C. Spearman (1904). *The Proof and Measurement of Association between Two Things*. The American Journal of Psychology 15(1):72-101. DOI 10.2307/1412159; <https://doi.org/10.2307/1412159>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.2307/1412159).

- Claim (Crossref record; article text not read): Introduces correlation of ranks as a measure of association; standard attribution of the rank correlation coefficient (rho).
- Limitations / opposing findings: Bibliographic record only; rho is computed in its standard modern form (Pearson correlation of mid-ranks) and checked by an independent oracle; says nothing about music or listeners.
- Provenance / licence: JSTOR / University of Illinois Press; cited, not reproduced; own implementation.
- Decision: MG-287 reports Spearman rho between metric values and rater-combined ratings (blocked until owner-run ratings exist; synthetic verification only).
- Informs: MG-287

**S118** M. G. Kendall (1938). *A New Measure of Rank Correlation*. Biometrika 30(1-2):81-93. DOI 10.1093/biomet/30.1-2.81; <https://doi.org/10.1093/biomet/30.1-2.81>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.1093/biomet/30.1-2.81).

- Claim (Crossref record; article text not read): Introduces the tau rank correlation based on concordant and discordant pairs; standard attribution.
- Limitations / opposing findings: Bibliographic record only; the tie-corrected tau-b form used here is a later standard extension stated from common usage and checked by an independent pair-counting oracle.
- Provenance / licence: Biometrika / Oxford University Press; cited, not reproduced; own implementation.
- Decision: MG-287 reports Kendall tau-b next to Spearman rho for metric-versus-human correlation and uses pairwise rank agreement for the rank-stability check.
- Informs: MG-287

**S119** Lee J. Cronbach; Paul E. Meehl (1955). *Construct validity in psychological tests*. Psychological Bulletin 52(4):281-302. DOI 10.1037/h0040957; <https://doi.org/10.1037/h0040957>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.1037/h0040957).

- Claim (Crossref record; article text not read): Develops construct validity: a measure is supported by the network of predicted relations it satisfies, including group differences predicted in advance; standard attribution.
- Limitations / opposing findings: Bibliographic record only; used as general methodological framing for known-groups and invariance checks stated before the run; the checks here use constructed music fixtures and cannot establish validity with respect to listeners.
- Provenance / licence: American Psychological Association copyright; cited, not reproduced.
- Decision: MG-287 states expectations (invariance, direction under a seeded degradation) before running, reports failures, and keeps human-correlation validity blocked until owner-run ratings exist.
- Informs: MG-287

### Algorithmic, constrained and evolutionary composition (20)

**S011** Dorien Herremans; Elaine Chew (2019). *MorpheuS: generating structured music with constrained patterns and tension*. IEEE Transactions on Affective Computing 10(4):510-523 (early access 2017). DOI 10.1109/TAFFC.2017.2737984; <https://doi.org/10.1109/TAFFC.2017.2737984>. Accessed 2026-11-30; verification: full text (https://ar5iv.labs.arxiv.org/html/1812.04832 (arXiv version)).

- Claim (sections 3-6 (model, patterns, optimisation, VNS), 7.3, 8): Variable neighbourhood search assigns pitches to a template rhythm to match a target spiral-array tension profile while detected repeated patterns are hard constraints.
- Limitations / opposing findings: Section 7.3: drift toward template, weak playability, expert criticism of development and cadences; no formal listening test.
- Provenance / licence: Copyrighted IEEE article; arXiv non-exclusive licence; no code licence stated - independent implementation only.
- Decision: Generation mode 'target tension curve + repetition constraints': repeats hard, curve fit soft in local search, plus template-similarity penalty; test declared repeats kept and curve within tolerance.
- Informs: MG-228, MG-244, MG-245, MG-262, MG-266, MG-267, MG-280

**S043** Jose David Fernandez; Francisco Vico (2013). *AI Methods in Algorithmic Composition: A Comprehensive Survey*. Journal of Artificial Intelligence Research 48:513-582. DOI 10.1613/jair.3908; <https://doi.org/10.1613/jair.3908>. Accessed 2026-11-30; verification: abstract (Crossref API record api.crossref.org/works/10.1613/jair.3908; JAIR abstract page).

- Claim (abstract): Surveys algorithmic composition organised by AI method families: grammars, probabilistic, neural, rule-based, constraint, evolutionary.
- Limitations / opposing findings: No empirical comparison; coverage ends 2013.
- Provenance / licence: JAIR/author copyright.
- Decision: Each generator declares one primary method family in metadata; catalog test asserts every generator has a family tag.
- Informs: MG-187, MG-203, MG-252, MG-254, MG-255

**S044** Dorien Herremans; Ching-Hua Chuan; Elaine Chew (2017). *A Functional Taxonomy of Music Generation Systems*. ACM Computing Surveys 50(5), article 69. DOI 10.1145/3108242; <https://doi.org/10.1145/3108242>. Accessed 2026-11-30; verification: abstract (Crossref API record api.crossref.org/works/10.1145/3108242; https://arxiv.org/abs/1812.04186).

- Claim (abstract): Classifies generation systems by musical function served rather than technique.
- Limitations / opposing findings: Taxonomic, no evaluation.
- Provenance / licence: ACM copyright; arXiv preprint licence.
- Decision: Tool schema carries a 'function' field separate from method family; planner selects tools by function tag.
- Informs: MG-183, MG-187, MG-203, MG-252, MG-254, MG-255

**S045** Francois Pachet; Pierre Roy (2011). *Markov constraints: steerable generation of Markov sequences*. Constraints 16(2):148-172. DOI 10.1007/s10601-010-9101-4; <https://doi.org/10.1007/s10601-010-9101-4>. Accessed 2026-11-30; verification: abstract (Crossref API record api.crossref.org/works/10.1007/s10601-010-9101-4; Semantic Scholar record).

- Claim (abstract): Treats Markov generation as constraint satisfaction with Markov constraints and propagators so user constraints steer output at extra cost.
- Limitations / opposing findings: Search cost grows with constraints.
- Provenance / licence: OA copy CC BY-NC per Semantic Scholar.
- Decision: Context only; constraint-steered Markov generation is not implemented.
- Informs: MG-187, MG-222, MG-241, MG-299

**S046** Alexandre Papadopoulos; Pierre Roy; Francois Pachet (2014). *Avoiding Plagiarism in Markov Sequence Generation*. Proc. AAAI 2014, 28(1):2731-2737. DOI 10.1609/aaai.v28i1.9126; <https://doi.org/10.1609/aaai.v28i1.9126>. Accessed 2026-11-30; verification: abstract (mlanthology record with abstract; ojs.aaai.org search hit).

- Claim (abstract): A MaxOrder global constraint caps the length of chunks copied from the corpus, enforced via an automaton with arc consistency.
- Limitations / opposing findings: Controls literal copying only, not transposed/rhythmic similarity.
- Provenance / licence: AAAI copyright.
- Decision: Originality check measures longest common substring on interval and rhythm sequences against reference material with configurable threshold; planted copy detected at threshold+1.
- Informs: MG-165, MG-222, MG-241, MG-270

**S047** Torsten Anders; Eduardo R. Miranda (2011). *Constraint programming systems for modeling music theories and composition*. ACM Computing Surveys 43(4), article 30. DOI 10.1145/1978802.1978809; <https://doi.org/10.1145/1978802.1978809>. Accessed 2026-11-30; verification: bibliographic record (Crossref API record api.crossref.org/works/10.1145/1978802.1978809).

- Claim (bibliographic only): Survey of constraint programming systems for music theory and composition (scope from title/venue only).
- Limitations / opposing findings: Content not read; closed access.
- Provenance / licence: ACM copyright.
- Decision: Background for constrained search; specific constraint categories must be confirmed with library access before citing content.
- Informs: MG-222, MG-280

**S048** Kemal Ebcioglu (1988). *An Expert System for Harmonizing Four-Part Chorales*. Computer Music Journal 12(3):43-51. DOI 10.2307/3680335; <https://doi.org/10.2307/3680335>. Accessed 2026-11-30; verification: bibliographic record (Crossref bibliographic query).

- Claim (bibliographic; method via secondary sources): CHORAL rule-based chorale harmoniser using generate-and-test with backtracking (method per secondary abstracts).
- Limitations / opposing findings: Rule counts differ between sources; style-specific.
- Provenance / licence: MIT Press copyright; rules not copied.
- Decision: Voice-leading checks as hard constraints with backtracking; fixed-progression regression with no parallel perfect intervals and voices in range.
- Informs: MG-222, MG-226, MG-246, MG-280

**S049** John A. Biles (1994). *GenJam: A Genetic Algorithm for Generating Jazz Solos*. Proc. ICMC 1994, pp. 131-137. No DOI; <https://quod.lib.umich.edu/i/icmc/bbp2372.1994.033>. Accessed 2026-11-30; verification: abstract (Search results for the Michigan ICMC archive record; hosted full-text snippet).

- Claim (abstract/introduction (snippet)): Hierarchical populations of melodic ideas mapped through chord-implied scales, with human mentor feedback as fitness.
- Limitations / opposing findings: Interactive fitness bottleneck noted in later literature.
- Provenance / licence: ICMA/author copyright.
- Decision: Default fitness from deterministic critic scores; optional human ratings cached by genome hash; fixed seed+critic reproduces population history.
- Informs: MG-193, MG-277, MG-278, MG-281, MG-282

**S050** Eduardo Reck Miranda; John Al Biles (eds.) (2007). *Evolutionary Computer Music*. Springer London, ISBN 978-1-84628-599-8. DOI 10.1007/978-1-84628-600-1; <https://doi.org/10.1007/978-1-84628-600-1>. Accessed 2026-11-30; verification: bibliographic record (Crossref API record api.crossref.org/works/10.1007/978-1-84628-600-1).

- Claim (bibliographic only): Edited volume on evolutionary computation in music (scope only).
- Limitations / opposing findings: Content not read.
- Provenance / licence: Springer copyright.
- Decision: Background for mutation/crossover/fitness design; no numeric parameters taken from it.
- Informs: MG-193, MG-277, MG-278, MG-279, MG-282

**S051** Gerhard Nierhaus (2009). *Algorithmic Composition: Paradigms of Automated Music Generation*. Springer Vienna, ISBN 978-3-211-75539-6. DOI 10.1007/978-3-211-75540-2; <https://doi.org/10.1007/978-3-211-75540-2>. Accessed 2026-11-30; verification: bibliographic record (Crossref API record api.crossref.org/works/10.1007/978-3-211-75540-2).

- Claim (bibliographic only): Monograph on algorithmic composition paradigms (scope only).
- Limitations / opposing findings: Content not read.
- Provenance / licence: Springer copyright.
- Decision: Background reference for generator catalog taxonomy alongside S043.
- Informs: MG-187, MG-252, MG-255

**S058** Richard Cohn (1992). *Transpositional Combination of Beat-Class Sets in Steve Reich's Phase-Shifting Music*. Perspectives of New Music 30(2):146-177. DOI 10.2307/3090631; <https://doi.org/10.2307/3090631>. Accessed 2026-11-30; verification: bibliographic record (Crossref bibliographic query).

- Claim (bibliographic; content second-hand): Analyses beat-class sets formed by canonic lines in phase-shifting works (per secondary description).
- Limitations / opposing findings: Specific repertoire; must not reproduce those patterns.
- Provenance / licence: Copyrighted; no copied works.
- Decision: Phase tool represents patterns as beat-class sets mod n and reports union/intersection per offset; offset n == offset 0 test; original seed patterns only.
- Informs: MG-236, MG-237, MG-243, MG-244

**S059** Steve Reich (2002). *Writings on Music, 1965-2000 (contains 'Music as a Gradual Process', 1968)*. Oxford University Press, ISBN 0-19-511171-0. No DOI; <https://academic.oup.com/book/27047>. Accessed 2026-11-30; verification: bibliographic record (Library catalogue records via search; Oxford Academic chapter pages).

- Claim (bibliographic only): Collection containing the 1968 essay on audible gradual process (scope only).
- Limitations / opposing findings: Editor not confirmed from fetched record.
- Provenance / licence: Copyrighted book; bibliographic citation and own-words paraphrase only.
- Decision: Phase/additive processes are audible and deterministic with parameters shown in UI and stored in project.
- Informs: MG-243, MG-244

**S062** Francisco Braga; Gilberto Bernardes; Roger B. Dannenberg; Nuno Correia (2025). *Algorithmic Composition Using Narrative Structure and Tension*. Proc. IJCAI-25, AI Arts & Creativity track, pp. 10045-10053. DOI 10.24963/ijcai.2025/1116; <https://doi.org/10.24963/ijcai.2025/1116>. Accessed 2026-11-30; verification: abstract (https://www.ijcai.org/proceedings/2025/1116 ; Crossref API record api.crossref.org/works/10.24963/ijcai.2025/1116).

- Claim (abstract): Leitmotifs for characters, grammars for harmony and evolutionary search fitting tension to a narrative arc; small listener study reported good alignment.
- Limitations / opposing findings: Small evaluation; folk-tale material; tension model details unverified.
- Provenance / licence: IJCAI copyright; no code licence confirmed.
- Decision: Narrative energy as user-editable per-section target curve scored by distance in critic-guided evolution; motifs bound to named roles; monotone-target correlation test.
- Informs: MG-153, MG-214, MG-223, MG-244, MG-245, MG-281, MG-441

**S101** Leonhard Euler (1741). *Solutio problematis ad geometriam situs pertinentis*. Commentarii academiae scientiarum Petropolitanae 8:128-140 (presented 1736); Euler Archive E53. No DOI; <https://scholarlycommons.pacific.edu/euler-works/53/>. Accessed 2026-11-30; verification: official page (Euler Archive record https://scholarlycommons.pacific.edu/euler-works/53/ (title, original source citation Commentarii vol. 8 pp. 128-140, published 1741)).

- Claim (Euler Archive bibliographic record; the Latin text was not read): Euler's solution of the Königsberg bridges problem, the origin of the degree condition for traversing every edge exactly once (per title and standard attribution).
- Limitations / opposing findings: Record-level verification only; the full characterisation (connected graph with all degrees even has a closed traversal) is completed by Hierholzer (S102), stated from standard usage.
- Provenance / licence: 1741 original public domain; archive page cited, nothing reproduced.
- Decision: MG-240: Eulerian traversal fails with graph.not_eulerian on odd degrees; the Königsberg multigraph is a test fixture.
- Informs: MG-240

**S111** Deb, K.; Pratap, A.; Agarwal, S.; Meyarivan, T. (2002). *A fast and elitist multiobjective genetic algorithm: NSGA-II*. IEEE Transactions on Evolutionary Computation 6(2):182-197. DOI 10.1109/4235.996017; <https://doi.org/10.1109/4235.996017>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.1109/4235.996017).

- Claim (title/scope; text not read): fast non-dominated sorting into Pareto fronts and a crowding distance preferring less crowded solutions within a front.
- Limitations / opposing findings: Only the Crossref record was verified; standard definitions used and checked by an independent brute-force oracle (MG-274). Optimisation method; says nothing about musical preference.
- Provenance / licence: IEEE article; cited, not reproduced; own implementation.
- Decision: MG-274 ranks candidates by non-dominated fronts with crowding distance as tie-breaker; weights order only within a front; unknown objectives incomparable by default.
- Informs: MG-274


**S102** Carl Hierholzer; Chr. Wiener (1873). *Ueber die Möglichkeit, einen Linienzug ohne Wiederholung und ohne Unterbrechung zu umfahren*. Mathematische Annalen 6(1):30-32. DOI 10.1007/BF01442866; <https://doi.org/10.1007/BF01442866>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.1007/BF01442866).

- Claim (Crossref record; article text not read): On the possibility of traversing a line system without repetition or interruption: the constructive proof underlying Hierholzer's algorithm for Eulerian circuits (per title and standard attribution).
- Limitations / opposing findings: Bibliographic record only; the stack-based algorithm used is the standard textbook form, not taken from the paper.
- Provenance / licence: Springer; 1873 work; nothing reproduced.
- Decision: MG-240 eulerianCircuit (Hierholzer, insertion-ordered edges) and gc_eulerian_phrase over K5.
- Informs: MG-240

**S103** E. W. Dijkstra (1959). *A note on two problems in connexion with graphs*. Numerische Mathematik 1(1):269-271. DOI 10.1007/BF01386390; <https://doi.org/10.1007/BF01386390>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.1007/BF01386390).

- Claim (Crossref record; article text not read): Shortest paths and minimum spanning trees in graphs with non-negative edge lengths (Dijkstra's algorithm), per standard attribution.
- Limitations / opposing findings: Bibliographic record only; the O(n^2) form with a smaller-predecessor tie-break is an MG-240 choice.
- Provenance / licence: Springer copyright; algorithm implemented independently.
- Decision: MG-240 shortestPath and gc_path_motif; tested against brute-force path enumeration.
- Informs: MG-240

**S104** R. C. Prim (1957). *Shortest Connection Networks And Some Generalizations*. Bell System Technical Journal 36(6):1389-1401. DOI 10.1002/j.1538-7305.1957.tb01515.x; <https://doi.org/10.1002/j.1538-7305.1957.tb01515.x>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.1002/j.1538-7305.1957.tb01515.x).

- Claim (Crossref record; article text not read): Grows a minimum connection network (spanning tree) by repeatedly adding the nearest vertex (Prim's algorithm), per standard attribution.
- Limitations / opposing findings: Bibliographic record only.
- Provenance / licence: Wiley/AT&T copyright; algorithm implemented independently.
- Decision: MG-240 primOrder and gc_spanning_tree_form (bar order = Prim addition order).
- Informs: MG-240

**S105** Joseph B. Kruskal (1956). *On the shortest spanning subtree of a graph and the traveling salesman problem*. Proceedings of the American Mathematical Society 7(1):48-50. DOI 10.1090/S0002-9939-1956-0078686-7; <https://doi.org/10.1090/S0002-9939-1956-0078686-7>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.1090/S0002-9939-1956-0078686-7).

- Claim (Crossref record; article text not read): Minimum spanning tree by adding edges in order of length while avoiding cycles (Kruskal's algorithm), per standard attribution.
- Limitations / opposing findings: Bibliographic record only; used as an independent test oracle, not in the generator.
- Provenance / licence: AMS copyright; algorithm implemented independently in the test.
- Decision: MG-240 tests: Kruskal weight equals the weight of the tree grown in Prim order.
- Informs: MG-240

**S108** T. L. Booth; R. A. Thompson (1973). *Applying Probability Measures to Abstract Languages*. IEEE Transactions on Computers C-22(5):442-450. DOI 10.1109/T-C.1973.223746; <https://doi.org/10.1109/T-C.1973.223746>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.1109/T-C.1973.223746).

- Claim (Crossref record; article text not read): Probability measures on languages generated by grammars with weighted (probabilistic) productions, per title and standard attribution of probabilistic context-free grammars.
- Limitations / opposing findings: Bibliographic record only; the MG-241 grammar is an original five-rule grammar with a finite language, so consistency questions treated in the literature do not arise.
- Provenance / licence: IEEE copyright; nothing reproduced.
- Decision: MG-241 sp_weighted_grammar; tests check language membership and exact string probabilities within 0.02.
- Informs: MG-241


### Stochastic and mathematical generation (24)

**S052** Iannis Xenakis (1992). *Formalized Music: Thought and Mathematics in Composition (revised edition)*. Pendragon Press, ISBN 0-945193-24-6. No DOI; <https://is.jamu.cz/publication/9354?lang=en>. Accessed 2026-11-30; verification: bibliographic record (Library catalogue records via search).

- Claim (bibliographic only): Historical basis for probability-distribution-driven composition (scope only).
- Limitations / opposing findings: Inconsistent ISBNs between printings; content not read here.
- Provenance / licence: Copyrighted book; bibliographic citation and own-words paraphrase only.
- Decision: Cited as historical basis of stochastic phrase parameters; implementation uses own seeded distributions.
- Informs: MG-238, MG-241

**S053** Przemyslaw Prusinkiewicz (1986). *Score generation with L-systems*. Proc. ICMC 1986, The Hague, pp. 455-457. No DOI; <https://www.algorithmicbotany.org/papers/score.icmc86.html>. Accessed 2026-11-30; verification: abstract (https://www.algorithmicbotany.org/papers/score.icmc86.html).

- Claim (abstract): Scores generated by interpreting L-system strings musically, paralleling turtle graphics.
- Limitations / opposing findings: Exponential string growth; quality depends on mapping.
- Provenance / licence: Author copyright; no code.
- Decision: L-system generator with iteration and max-length caps and declared symbol mapping; expanded length matches analytic count; byte-identical output.
- Informs: MG-187, MG-240, MG-244

**S054** Dave Burraston; Ernest Edmonds (2005). *Cellular automata in generative electronic music and sonic art: a historical and technical review*. Digital Creativity 16(3):165-185. DOI 10.1080/14626260500370882; <https://doi.org/10.1080/14626260500370882>. Accessed 2026-11-30; verification: bibliographic record (Crossref API record api.crossref.org/works/10.1080/14626260500370882; UTS repository record).

- Claim (abstract/keywords): Reviews uses of cellular automata in electronic music: structure, MIDI sequencing and synthesis.
- Limitations / opposing findings: Review only; closed access.
- Provenance / licence: Taylor & Francis copyright.
- Decision: CA generator with explicit mapping modes (cell->pitch/step/velocity) as separate unit-tested pure functions.
- Informs: MG-187, MG-239, MG-255

**S055** Richard F. Voss; John Clarke (1975). *'1/f noise' in music and speech*. Nature 258(5533):317-318. DOI 10.1038/258317a0; <https://doi.org/10.1038/258317a0>. Accessed 2026-11-30; verification: bibliographic record (Crossref API record api.crossref.org/works/10.1038/258317a0; Semantic Scholar (green OA eScholarship)).

- Claim (bibliographic; content via secondary summaries): Loudness and pitch fluctuations in music show approximately 1/f spectra.
- Limitations / opposing findings: Pleasingness claims belong to a 1978 paper not verified here; generality questioned.
- Provenance / licence: Nature copyright.
- Decision: Seeded 1/f noise source beside white/brown for phrase parameters; spectral slope tested within a tolerance band; no 'sounds better' claim.
- Informs: MG-238, MG-241, MG-242

**S056** Stephen Wolfram (1983). *Statistical mechanics of cellular automata*. Reviews of Modern Physics 55(3):601-644. DOI 10.1103/RevModPhys.55.601; <https://doi.org/10.1103/RevModPhys.55.601>. Accessed 2026-11-30; verification: bibliographic record (Crossref API record api.crossref.org/works/10.1103/RevModPhys.55.601).

- Claim (bibliographic only): Standard reference for elementary cellular automata (scope only; rule-numbering detail not confirmed from the page).
- Limitations / opposing findings: Content not read.
- Provenance / licence: APS copyright; rule numbering is a mathematical convention.
- Decision: Elementary rules 0-255; golden first-N generations of rules 30, 90, 110 from a single cell with fixed boundaries computed and reviewed independently.
- Informs: MG-238, MG-239

**S057** John E. Pearson (1993). *Complex Patterns in a Simple System*. Science 261(5118):189-192. DOI 10.1126/science.261.5118.189; <https://doi.org/10.1126/science.261.5118.189>. Accessed 2026-11-30; verification: abstract (Crossref API record api.crossref.org/works/10.1126/science.261.5118.189; arXiv patt-sol/9304003).

- Claim (abstract): Gray-Scott reaction-diffusion simulation yields many irregular spatiotemporal patterns depending on parameters.
- Limitations / opposing findings: Parameter-sensitive; floating-point determinism risk.
- Provenance / licence: AAAS copyright; equations not copyrightable.
- Decision: Fixed grid/timestep explicit Euler in double precision, fixed evaluation order, quantised before musical mapping; test quantised hash after K steps.
- Informs: MG-238, MG-239, MG-242

**S088** O. E. Rössler (1976). *An equation for continuous chaos*. Physics Letters A 57(5):397-398. DOI 10.1016/0375-9601(76)90101-8; <https://doi.org/10.1016/0375-9601(76)90101-8>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.1016/0375-9601(76)90101-8).

- Claim (Crossref record (title, author, volume, issue, pages); article text not read): Introduces a three-variable continuous flow with a single nonlinearity that shows chaotic behaviour (the Rössler system), per title and the standard attribution of the equations.
- Limitations / opposing findings: Only the bibliographic record was verified; the parameter values a = b = 0.2, c = 5.7 used by MG-238 are the values common in later literature and were not confirmed from the article text.
- Provenance / licence: Elsevier copyright; equations are mathematics, implemented independently; nothing reproduced.
- Decision: MG-238 integrates the Rössler flow with fixed-step RK4 (dt 0.02) and maps x to a scale line and z spikes to accents; checked against a dt/10 reference integration.
- Informs: MG-238

**S089** René Thomas (1999). *Deterministic chaos seen in terms of feedback circuits: analysis, synthesis, "labyrinth chaos"*. International Journal of Bifurcation and Chaos 9(10):1889-1905. DOI 10.1142/S0218127499001383; <https://doi.org/10.1142/S0218127499001383>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.1142/S0218127499001383).

- Claim (Crossref record; article text not read): Analyses chaos through feedback circuits and presents cyclically symmetric systems ('labyrinth chaos'); the flow dx/dt = sin y - b x (and cyclic permutations) is attributed to this line of work.
- Limitations / opposing findings: Bibliographic record only; the damping value b = 0.208186 is a commonly used chaotic value, not confirmed from the article.
- Provenance / licence: World Scientific copyright; equations implemented independently.
- Decision: MG-238 uses the cyclic symmetry as an exact test (permuted initial state gives the permuted orbit) and maps the dominant coordinate to one of three register thirds.
- Informs: MG-238

**S090** Kensuke Ikeda (1979). *Multiple-valued stationary state and its instability of the transmitted light by a ring cavity system*. Optics Communications 30(2):257-261. DOI 10.1016/0030-4018(79)90090-7; <https://doi.org/10.1016/0030-4018(79)90090-7>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.1016/0030-4018(79)90090-7).

- Claim (Crossref record; article text not read): Origin of the ring-cavity model from which the Ikeda map is derived (instability of transmitted light in a ring cavity), per title.
- Limitations / opposing findings: Bibliographic record only; the planar map with parameter u used in MG-238 is the later simplified form (S091).
- Provenance / licence: Elsevier copyright; nothing reproduced.
- Decision: Cited as the origin of the Ikeda map in MG-238; the implemented form follows S091.
- Informs: MG-238

**S091** S. M. Hammel; C. K. R. T. Jones; J. V. Moloney (1985). *Global dynamical behavior of the optical field in a ring cavity*. Journal of the Optical Society of America B 2(4):552. DOI 10.1364/JOSAB.2.000552; <https://doi.org/10.1364/JOSAB.2.000552>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.1364/JOSAB.2.000552).

- Claim (Crossref record; article text not read): Studies the global dynamics of the ring-cavity optical field map; the planar map x' = 1 + u (x cos t - y sin t), y' = u (x sin t + y cos t), t = 0.4 - 6 / (1 + x^2 + y^2) is commonly attributed to this paper.
- Limitations / opposing findings: Bibliographic record only; the attribution of the exact constants (0.4, 6) follows common secondary usage and was not confirmed from the text.
- Provenance / licence: Optica (OSA) copyright; equations implemented independently.
- Decision: MG-238 iterates this map with u = 0.9; tests check a complex-number formulation and the constant Jacobian determinant u^2.
- Informs: MG-238

**S092** Robert M. May (1976). *Simple mathematical models with very complicated dynamics*. Nature 261(5560):459-467. DOI 10.1038/261459a0; <https://doi.org/10.1038/261459a0>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.1038/261459a0).

- Claim (Crossref record; article text not read): Review arguing that simple one-dimensional nonlinear difference equations can show very complicated dynamics (scope from title and venue).
- Limitations / opposing findings: Bibliographic record only; no specific statement about the tent map is claimed from the article. The exact rational tent-map orbit used by MG-238 is elementary and proved in the feature research notes.
- Provenance / licence: Nature copyright; nothing reproduced.
- Decision: Background for one-dimensional maps in MG-238 (tent map on exact rationals).
- Informs: MG-238

**S093** M. Høgh Jensen; Per Bak; Tomas Bohr (1983). *Complete Devil's Staircase, Fractal Dimension, and Universality of Mode-Locking Structure in the Circle Map*. Physical Review Letters 50(21):1637-1639. DOI 10.1103/PhysRevLett.50.1637; <https://doi.org/10.1103/PhysRevLett.50.1637>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.1103/PhysRevLett.50.1637).

- Claim (Crossref record; article text not read): Mode locking in the circle map forms a complete devil's staircase at the critical coupling (per title).
- Limitations / opposing findings: Bibliographic record only; MG-238 uses K = 0.95 < 1 (below critical), so only the general mode-locking idea is relied on, plus elementary monotonicity of the lift for K < 1.
- Provenance / licence: APS copyright; equations implemented independently.
- Decision: MG-238 places onsets where the circle-map lift passes an integer; tests check rigid rotation for K = 0, monotonicity and a period-2 lock.
- Informs: MG-238

**S094** Boris V. Chirikov (1979). *A universal instability of many-dimensional oscillator systems*. Physics Reports 52(5):263-379. DOI 10.1016/0370-1573(79)90023-1; <https://doi.org/10.1016/0370-1573(79)90023-1>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.1016/0370-1573(79)90023-1).

- Claim (Crossref record; article text not read): Review of instability in oscillator systems; the standard map p' = p + K sin theta, theta' = theta + p' is attributed to this work.
- Limitations / opposing findings: Bibliographic record only; the map definition follows standard usage.
- Provenance / licence: Elsevier copyright; equations implemented independently.
- Decision: MG-238 iterates the standard map on the torus; tests check the K = 0 shear and area preservation (Jacobian determinant 1).
- Informs: MG-238

**S095** P. Gray; S. K. Scott (1984). *Autocatalytic reactions in the isothermal, continuous stirred tank reactor*. Chemical Engineering Science 39(6):1087-1097. DOI 10.1016/0009-2509(84)87017-7; <https://doi.org/10.1016/0009-2509(84)87017-7>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.1016/0009-2509(84)87017-7).

- Claim (Crossref record (title, authors, volume, issue, pages); article text not read; the reaction scheme is named in the full title of the record): Studies autocatalytic kinetics in a continuous stirred tank reactor; the cubic autocatalysis A + 2B -> 3B with decay B -> C underlies the reaction terms u v^2, feed F (1 - u) and loss (F + k) v of the Gray-Scott model (attribution per standard usage).
- Limitations / opposing findings: Bibliographic record only; the spatial reaction-diffusion patterns are from later work (S057); MG-239 uses an integer fixed-point ring 'inspired' by these terms and does not claim to reproduce published patterns.
- Provenance / licence: Elsevier copyright; equations are mathematics, implemented independently; nothing reproduced.
- Decision: MG-239 ra_gray_scott_rhythm: fixed-point ring (S = 4096) with these reaction terms, reseeded when it dies out; tested by hand-computed steps and a real-arithmetic reference.
- Informs: MG-239

**S096** J. M. Greenberg; S. P. Hastings (1978). *Spatial Patterns for Discrete Models of Diffusion in Excitable Media*. SIAM Journal on Applied Mathematics 34(3):515-523. DOI 10.1137/0134040; <https://doi.org/10.1137/0134040>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.1137/0134040).

- Claim (Crossref record; article text not read): Discrete (cellular) models of excitable media with resting, excited and refractory states (the Greenberg-Hastings model), per title and standard attribution.
- Limitations / opposing findings: Bibliographic record only; the number of refractory states (three) and the threshold-1 nearest-neighbour rule on a ring are MG-239 choices.
- Provenance / licence: SIAM copyright; rule implemented independently.
- Decision: MG-239 ra_excitable_ring: excitable medium on a ring of scale pitches with a pacemaker; tested by the closed-form first wave.
- Informs: MG-239

**S097** Tommaso Toffoli; Norman Margolus (1990). *Invertible cellular automata: A review*. Physica D: Nonlinear Phenomena 45(1-3):229-253. DOI 10.1016/0167-2789(90)90185-R; <https://doi.org/10.1016/0167-2789(90)90185-R>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.1016/0167-2789(90)90185-R).

- Claim (Crossref record; article text not read): Review of invertible (reversible) cellular automata; the second-order construction x(t+1) = f(x(t)) XOR x(t-1), attributed to Fredkin, makes any rule invertible (attribution per standard usage).
- Limitations / opposing findings: Bibliographic record only; the second-order construction is stated from standard usage, not confirmed from the text.
- Provenance / licence: Elsevier copyright; nothing reproduced.
- Decision: MG-239 ra_reversible_palindrome: forward half, exact backward retrograde; tests check exact recovery over 40 generations for rules 30, 90, 110, 150.
- Informs: MG-239

**S098** Maury Bramson; David Griffeath (1989). *Flux and Fixation in Cyclic Particle Systems*. The Annals of Probability 17(1):26-45. DOI 10.1214/aop/1176991492; <https://doi.org/10.1214/aop/1176991492>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.1214/aop/1176991492).

- Claim (Crossref record; article text not read): Cyclic particle systems in which a site of type s is overtaken by a neighbour of type s + 1 (mod n) can show flux or fixation depending on the number of types, per title and standard attribution.
- Limitations / opposing findings: Bibliographic record only; the paper concerns stochastic systems on infinite lattices; MG-239 uses the deterministic synchronous ring variant and makes no flux/fixation claim.
- Provenance / licence: Institute of Mathematical Statistics copyright; rule implemented independently.
- Decision: MG-239 ra_cyclic_waves: deterministic cyclic CA on the bar ring; fixation is allowed and stated as silent bars.
- Informs: MG-239

**S099** Robert Fisch; Janko Gravner; David Griffeath (1991). *Threshold-range scaling of excitable cellular automata*. Statistics and Computing 1(1):23-39. DOI 10.1007/BF01890834; <https://doi.org/10.1007/BF01890834>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.1007/BF01890834).

- Claim (Crossref record; article text not read): Studies excitable and cyclic cellular automata parameterised by threshold and neighbourhood range, per title.
- Limitations / opposing findings: Bibliographic record only; MG-239 uses only threshold 1 and range 1 on a one-dimensional ring.
- Provenance / licence: Springer copyright; nothing reproduced.
- Decision: Background for the cyclic and excitable rules in MG-239.
- Informs: MG-239

**S100** Renato E. Mirollo; Steven H. Strogatz (1990). *Synchronization of Pulse-Coupled Biological Oscillators*. SIAM Journal on Applied Mathematics 50(6):1645-1662. DOI 10.1137/0150098; <https://doi.org/10.1137/0150098>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.1137/0150098).

- Claim (Crossref record; article text not read): Pulse-coupled oscillators that fire and kick each other can synchronise (per title); absorption of oscillators pushed past threshold is the standard mechanism attributed to this model.
- Limitations / opposing findings: Bibliographic record only; the synchronisation theorem assumes a concave state function, whereas MG-239 uses linear integer phases, so no synchronisation guarantee is claimed.
- Provenance / licence: SIAM copyright; model implemented independently.
- Decision: MG-239 ra_coupled_cells: three integer oscillators with additive pulses and absorption; tested by hand-computed firing steps.
- Informs: MG-239

**S106** S. Goldstein (1951). *On diffusion by discontinuous movements, and on the telegraph equation*. The Quarterly Journal of Mechanics and Applied Mathematics 4(2):129-156. DOI 10.1093/qjmam/4.2.129; <https://doi.org/10.1093/qjmam/4.2.129>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.1093/qjmam/4.2.129).

- Claim (Crossref record; article text not read): Diffusion by discontinuous movements with persistence of direction (a correlated random walk) and its connection to the telegraph equation, per title and standard attribution.
- Limitations / opposing findings: Bibliographic record only; MG-241 uses a discrete persistent walk on scale steps (keep direction with probability 3/4) with reflecting boundaries.
- Provenance / licence: Oxford University Press copyright; model implemented independently.
- Decision: MG-241 sp_correlated_walk; tests check single steps and a persistence rate of 3/4 within 0.02 over 20000 steps.
- Informs: MG-241

**S107** Walter L. Smith (1958). *Renewal Theory and its Ramifications*. Journal of the Royal Statistical Society Series B 20(2):243-284. DOI 10.1111/j.2517-6161.1958.tb00294.x; <https://doi.org/10.1111/j.2517-6161.1958.tb00294.x>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.1111/j.2517-6161.1958.tb00294.x).

- Claim (Crossref record; article text not read): Survey of renewal theory: processes of events separated by independent, identically distributed intervals (scope from title and venue).
- Limitations / opposing findings: Bibliographic record only; MG-241 uses a discrete renewal process with three original interval distributions on 1-4 half beats.
- Provenance / licence: Royal Statistical Society / Oxford University Press copyright; nothing reproduced.
- Decision: MG-241 sp_renewal_rhythm; tests check interval support and declared weights within 0.02.
- Informs: MG-241

**S109** Shun-Zheng Yu (2010). *Hidden semi-Markov models*. Artificial Intelligence 174(2):215-243. DOI 10.1016/j.artint.2009.11.011; <https://doi.org/10.1016/j.artint.2009.11.011>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.1016/j.artint.2009.11.011).

- Claim (Crossref record; article text not read): Review of hidden semi-Markov models, in which each state has an explicit duration distribution (scope from title and venue).
- Limitations / opposing findings: Bibliographic record only; MG-241 uses only the idea of state-dependent explicit durations, with no hidden states, inference or learning.
- Provenance / licence: Elsevier copyright; nothing reproduced.
- Decision: MG-241 sp_duration_conditioned: chord tones 2-4 half beats (weights 3, 1, 2), non-chord tones one half beat by step.
- Informs: MG-241

**S112** Harvey Fletcher (1964). *Normal Vibration Frequencies of a Stiff Piano String*. The Journal of the Acoustical Society of America 36(1):203-209. DOI 10.1121/1.1918933; <https://doi.org/10.1121/1.1918933>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.1121/1.1918933).

- Claim (Crossref record; article text not read): Partial frequencies of a stiff string deviate upward from the harmonic series; standard attribution of f_n = n f0 sqrt(1 + B n^2) with inharmonicity coefficient B.
- Limitations / opposing findings: Bibliographic record only; MG-242 uses the formula as an idealisation with three original B values, not measured from any instrument.
- Provenance / licence: Acoustical Society of America copyright; formula implemented independently, nothing reproduced.
- Decision: MG-242 sa_inharmonic_partials; tests check B = 0 equals the harmonic series and stiff partials against an independent recomputation.
- Informs: MG-242

**S113** Neville H. Fletcher; Thomas D. Rossing (1998). *The Physics of Musical Instruments (2nd edition)*. Springer New York, ISBN 978-0-387-21603-4 (electronic). DOI 10.1007/978-0-387-21603-4; <https://doi.org/10.1007/978-0-387-21603-4>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.1007/978-0-387-21603-4).

- Claim (Crossref record; book text not read): Textbook treatment of vibrating strings (normal modes sin(n pi x / L), harmonic series) and of beats between close tones; standard attribution.
- Limitations / opposing findings: Bibliographic record only; MG-242 uses idealised fixed-fixed string modes, a 1/n amplitude envelope for ranking and the beat envelope of two equal-amplitude sinusoids; no instrument or perceptual claim.
- Provenance / licence: Springer copyright; nothing reproduced.
- Decision: MG-242 sa_partial_ranking, sa_modal_contour, sa_beat_accents; tests check equal-temperament constants, mode shapes and beat frequency against independent formulas.
- Informs: MG-242


### Orchestration and texture (2)

**S060** Stephen McAdams; Meghan Goodchild; Kit Soden (2022). *A Taxonomy of Orchestral Grouping Effects Derived from Principles of Auditory Perception*. Music Theory Online 28(3). DOI 10.30535/mto.28.3.6; <https://doi.org/10.30535/mto.28.3.6>. Accessed 2026-11-30; verification: full text (https://mtosmt.org/issues/mto.22.28.3/mto.22.28.3.mcadams.html).

- Claim (section 'Taxonomy of Orchestral Grouping Effects (TOGE)'): Orchestration effects grouped as concurrent (blend vs heterogeneity), sequential (stream integration/segregation, stratification) and segmental (timbral contrasts, antiphony, boundaries).
- Limitations / opposing findings: Western orchestral practice; MIDI only approximates timbre/register effects.
- Provenance / licence: Copyright Society for Music Theory; paraphrase only.
- Decision: Orchestrator labels each texture assignment blend/stratify/contrast; tests: stratify gives non-overlapping registers, contrast changes family at boundaries.
- Informs: MG-154, MG-191, MG-211, MG-213, MG-235, MG-246, MG-247, MG-249, MG-251

**S061** David Huron (1989). *Voice Denumerability in Polyphonic Music of Homogeneous Timbres*. Music Perception 6(4):361-382. DOI 10.2307/40285438; <https://doi.org/10.2307/40285438>. Accessed 2026-11-30; verification: bibliographic record (Semantic Scholar record; secondary report Frontiers in Psychology 2021 (10.3389/fpsyg.2021.608684)).

- Claim (secondary report): Voice-counting errors rise sharply above three concurrent homogeneous voices (as reported by a later peer-reviewed study).
- Limitations / opposing findings: Homogeneous timbre only; figures second-hand.
- Provenance / licence: UC Press copyright.
- Decision: Texture checker warns (soft) above 3 same-family independent lines; 3 vs 4-voice fixtures.
- Informs: MG-211, MG-235, MG-246, MG-247, MG-265


### Provider API documentation (living documents) (13)

**S065** Anthropic (living document). *Messages API reference: Create a Message*. Claude Platform Docs (platform.claude.com). No DOI; <https://platform.claude.com/docs/en/api/messages>. Accessed 2026-11-30; verification: official page (https://platform.claude.com/docs/en/api/messages (first 100k characters read)).

- Claim ('Create a Message' > Headers; Body parameters): Body requires model, messages and max_tokens with optional system, tools, tool_choice, stream, stop_sequences, output_config, thinking, metadata and others.
- Limitations / opposing findings: Living document; page marks anthropic-version optional, conflicting with the overview page (S066); response schema not reached in portion read.
- Provenance / licence: Anthropic documentation, proprietary; reference only, not copied.
- Decision: Request DTO from required trio plus allowlisted optional fields; serializer contract test rejects unknown fields; re-verify at MG-168.
- Informs: MG-143, MG-167, MG-168, MG-173, MG-174

**S066** Anthropic (living document (current version 2026-10-21)). *API overview and API versions*. Claude Platform Docs. No DOI; <https://platform.claude.com/docs/en/api/overview>. Accessed 2026-11-30; verification: official page (https://platform.claude.com/docs/en/api/overview ; https://platform.claude.com/docs/en/api/versioning).

- Claim (Overview > Authentication, Response headers; Versioning > Version history): POST https://api.anthropic.com/v1/messages with anthropic-version (e.g. 2026-10-21) and JSON content type; Authorization Bearer primary with x-api-key legacy fallback; version 2026-10-21 rejects temperature/top_p/top_k; new enum variants may appear within a version.
- Limitations / opposing findings: Versions change; workspace headers may be needed; Bedrock differs.
- Provenance / licence: Anthropic documentation, proprietary; reference only, not copied.
- Decision: Pin the version string in one constant with an outgoing-header contract test; one auth header; log request-id redacting keys; tolerate unknown enum values; re-verify at MG-168/MG-298.
- Informs: MG-143, MG-167, MG-168, MG-169, MG-180, MG-181, MG-298

**S067** Anthropic (living document). *Handling stop reasons*. Claude Platform Docs. No DOI; <https://platform.claude.com/docs/en/build-with-claude/handling-stop-reasons>. Accessed 2026-11-30; verification: official page (https://platform.claude.com/docs/en/build-with-claude/handling-stop-reasons).

- Claim (stop_reason value list): stop_reason values end_turn, max_tokens, stop_sequence, tool_use, pause_turn, refusal and model_context_window_exceeded; refusal carries stop_details.
- Limitations / opposing findings: New values may be added within a version.
- Provenance / licence: Anthropic documentation, proprietary; reference only, not copied.
- Decision: Enum of seven values plus Unknown; truncation outcomes never auto-applied; refusal surfaced; golden-response test per value.
- Informs: MG-168, MG-173, MG-177, MG-181

**S068** Anthropic (living document). *Structured outputs*. Claude Platform Docs. No DOI; <https://platform.claude.com/docs/en/build-with-claude/structured-outputs>. Accessed 2026-11-30; verification: official page (https://platform.claude.com/docs/en/build-with-claude/structured-outputs (first 100k of 113k characters)).

- Claim ('How it works'; 'JSON Schema limitations'): JSON outputs via output_config.format json_schema; supported subset includes types, enum/const, anyOf/allOf, $ref/$defs, required, additionalProperties false; unsupported include recursion, oneOf, not, numeric and length bounds, returning 400.
- Limitations / opposing findings: Model-specific support; schema cached up to 24h; syntactic validity is not semantic correctness.
- Provenance / licence: Anthropic documentation, proprietary; reference only, not copied.
- Decision: Local schema linter rejects unsupported keywords before sending; numeric/length bounds enforced in core post-validation; no user content in schema enums; one test per rejected keyword.
- Informs: MG-163, MG-168, MG-173, MG-174, MG-179, MG-271

**S069** Anthropic (living document). *Tool use overview; Strict tool use*. Claude Platform Docs. No DOI; <https://platform.claude.com/docs/en/agents-and-tools/tool-use/strict-tool-use>. Accessed 2026-11-30; verification: official page (https://platform.claude.com/docs/en/agents-and-tools/tool-use/overview ; https://platform.claude.com/docs/en/agents-and-tools/tool-use/strict-tool-use).

- Claim ('How tool use works'; Strict > 'How it works', 'Availability'): Tools have name, description, input_schema; tool_use blocks answered by tool_result blocks; strict true guarantees schema-conformant input; tool_choice supports disable_parallel_tool_use.
- Limitations / opposing findings: Same schema subset as S068; tool definitions cost tokens.
- Provenance / licence: Anthropic documentation, proprietary; reference only, not copied.
- Decision: All tools emitted strict with additionalProperties false and still validated in core; parallel tool use disabled initially; recorded tool_use->tool_result->end_turn round-trip fixture.
- Informs: MG-168, MG-174, MG-183, MG-199, MG-218, MG-298

**S070** Anthropic (living document). *Streaming messages*. Claude Platform Docs. No DOI; <https://platform.claude.com/docs/en/build-with-claude/streaming>. Accessed 2026-11-30; verification: official page (https://platform.claude.com/docs/en/build-with-claude/streaming).

- Claim ('Event types'; 'Content block delta types'; 'Error recovery'): stream true yields SSE events message_start, content_block_start/delta/stop, message_delta, message_stop, ping and error; in-stream overloaded_error corresponds to 529.
- Limitations / opposing findings: New event types may be added.
- Provenance / licence: Anthropic documentation, proprietary; reference only, not copied.
- Decision: SSE parser ignores unknown events, accumulates input_json deltas parsed at block stop, treats error events as failure without applying partial output; cancellation aborts socket; fuzz + recorded-stream fixtures.
- Informs: MG-168, MG-175, MG-177, MG-371

**S071** Anthropic (living document). *Errors; Rate limits*. Claude Platform Docs. No DOI; <https://platform.claude.com/docs/en/api/errors>. Accessed 2026-11-30; verification: official page (https://platform.claude.com/docs/en/api/errors ; https://platform.claude.com/docs/en/api/rate-limits).

- Claim (Errors > HTTP errors, Retries; Rate limits > spend cap, Response headers): HTTP errors 400-529 with typed error bodies and request_id; retry-after on 429; spend-cap 429 without retry-after; anthropic-ratelimit-* headers; usage includes input/output/cache token counts.
- Limitations / opposing findings: Tier limits change; do not hard-code limits.
- Provenance / licence: Anthropic documentation, proprietary; reference only, not copied.
- Decision: Retry policy: 429 only with retry-after (capped), never on spend-limit code; 529/500 bounded jittered backoff honouring x-should-retry; no 4xx retry; budget from actual usage; table-driven tests.
- Informs: MG-168, MG-176, MG-177, MG-180, MG-220, MG-298

**S072** Anthropic (living document). *API and data retention*. Claude Platform Docs. No DOI; <https://platform.claude.com/docs/en/manage-claude/api-and-data-retention>. Accessed 2026-11-30; verification: official page (https://platform.claude.com/docs/en/manage-claude/api-and-data-retention).

- Claim ('How Anthropic approaches data retention'; 'Model-specific data retention requirements'; 'Retention regardless of arrangement'): Retained data not used for training without permission; content not retained by default except listed covered models with 30-day retention; structured-output schemas cached up to 24h; flagged content may be kept up to 2 years; ZDR by arrangement.
- Limitations / opposing findings: Policy may change; consumer vs commercial differ; linked privacy articles not fetched.
- Provenance / licence: Anthropic documentation, proprietary; reference only, not copied.
- Decision: Consent dialog and privacy page restate these facts in own words with access date, warn for covered models, re-verified each release.
- Informs: MG-144, MG-171, MG-173, MG-179, MG-292

**S074** Anthropic (living document). *Pricing*. Claude Platform Docs. No DOI; <https://platform.claude.com/docs/en/about-claude/pricing>. Accessed 2026-11-30; verification: official page (https://platform.claude.com/docs/en/about-claude/pricing).

- Claim ('Model pricing'; 'Tool use pricing'): API billed per million tokens with separate input, cache write/hit and output rates; tool definitions add input tokens; rates vary by model.
- Limitations / opposing findings: Prices change; not recorded.
- Provenance / licence: Anthropic documentation, proprietary; reference only, not copied.
- Decision: No shipped price constants: user-editable rate table defaulting to unknown, combined with actual usage tokens, labelled estimate.
- Informs: MG-172, MG-176, MG-220, MG-292

**S078** LM Studio (Element Labs) (living document). *LM Studio OpenAI Compatibility Endpoints; Structured Output*. lmstudio.ai/docs. No DOI; <https://lmstudio.ai/docs/developer/openai-compat>. Accessed 2026-11-30; verification: official page (https://lmstudio.ai/docs/developer/openai-compat ; https://lmstudio.ai/docs/developer/openai-compat/structured-output).

- Claim ('Supported endpoints'; Structured Output page): Endpoints include GET /v1/models and POST /v1/chat/completions; examples use http://localhost:1234/v1; response_format json_schema supported with model-dependent reliability.
- Limitations / opposing findings: Port shown in examples only; strict semantics undocumented; small models may fail structured output.
- Provenance / licence: LM Studio documentation, proprietary.
- Decision: Editable default endpoint http://127.0.0.1:1234/v1 restricted to loopback; always validate content in core; probe /v1/models; never label local output as Claude; smoke tests opt-in.
- Informs: MG-139, MG-167, MG-170, MG-178, MG-181, MG-298


**S124** Anthropic (living document). *Connect Claude Code to tools via MCP*. Claude Code Docs (code.claude.com). No DOI; <https://code.claude.com/docs/en/mcp>. Accessed 2026-11-30; verification: official page (https://code.claude.com/docs/en/mcp (full page read in two parts)).

- Claim ('Installing MCP servers'; 'MCP installation scopes'; 'Environment variable expansion in .mcp.json'; 'MCP output limits and warnings'; troubleshooting table): claude mcp add [options] <name> -- <command> [args...] with --transport stdio and --scope local (default), project (.mcp.json, approval prompt) or user; .mcp.json mcpServers entries without type are stdio and expand ${VAR}; tool full names mcp__<server>__<tool> (over 128 characters left out; plugin names replace characters outside A-Z a-z 0-9 _ - with _); output warning above 10,000 tokens, MAX_MCP_OUTPUT_TOKENS, text results over 50,000 characters saved to a file; on Windows stdin is closed and the process tree ended 300 ms later.
- Limitations / opposing findings: Living document; the dot-to-underscore replacement for directly registered servers is not stated on the page and was observed with Claude Code 2.1.312 (owner session 2026-11-30).
- Provenance / licence: Anthropic documentation, proprietary; reference only, not copied.
- Decision: midigenesis_mcp --print-config prints the claude mcp add command and a .mcp.json document with absolute, quoted paths; allow-lists use underscored host names; tools page their output and refuse results over 256 KiB.
- Informs: MG-198, MG-201

**S125** Model Context Protocol project (living document). *Connect to local MCP servers (Claude Desktop)*. modelcontextprotocol.io. No DOI; <https://modelcontextprotocol.io/docs/develop/connect-local-servers>. Accessed 2026-11-30; verification: official page (https://modelcontextprotocol.io/docs/develop/connect-local-servers).

- Claim ('Installing the Filesystem Server' steps 1-4; Troubleshooting ('Getting logs from Claude Desktop', '${APPDATA} in paths on Windows')): Claude Desktop: Settings > Developer > Edit Config opens %APPDATA%\Claude\claude_desktop_config.json on Windows; mcpServers entries with command, args and optional env; absolute paths with doubled backslashes; fully restart Desktop after saving; logs mcp.log and mcp-server-SERVERNAME.log (server stderr) in %APPDATA%\Claude\logs.
- Limitations / opposing findings: Tutorial page using another server as example; no Claude Desktop handshake with MidiGenesis was observed, so Desktop support stays documented only.
- Provenance / licence: MCP documentation (Apache-2.0 / CC-BY-4.0 per repository); reference only, not copied.
- Decision: --print-config claude-desktop prints a complete claude_desktop_config.json document with absolute paths and the restart and log notes; Desktop rows of the compatibility matrix are labelled documented only.
- Informs: MG-198, MG-201

**S152** Ableton AG (living document (Live 12)). *Live 12 Reference Manual, section 5.2 MIDI Files*. ableton.com. No DOI; <https://www.ableton.com/en/live-manual/12/managing-files-and-sets/>. Accessed 2026-11-30; verification: official page (https://www.ableton.com/en/live-manual/12/managing-files-and-sets/ (first 100k characters read)).

- Claim (5.2 MIDI Files; 5.2.1 Exporting MIDI Files): MIDI files are imported from the browser or with Create > Import MIDI File; in the Arrangement View they land at the insert marker, in the Session View in the selected clip slot; imported data becomes part of the Set without a reference to the file; clips export with File > Export MIDI Clip.
- Limitations / opposing findings: The page read does not state how multi-track files, file tempo or time signature are handled; no Live behaviour beyond the quoted procedure is claimed.
- Provenance / licence: Ableton documentation; paraphrased, not copied.
- Decision: The MG-295 DAW import checklist uses this procedure and makes multi-track, tempo and meter handling explicit human observations; the real import stays pending human validation.
- Informs: MG-295


### Protocols (2)

**S075** Model Context Protocol project (2026 (revision 2026-07-28)). *Model Context Protocol Specification, revision 2026-07-28*. modelcontextprotocol.io. No DOI; <https://modelcontextprotocol.io/specification/2026-07-28>. Accessed 2026-11-30; verification: official page (/specification/latest; /2026-07-28/basic/lifecycle; /basic/transports; /basic/transports/stdio; /server/tools).

- Claim (Versioning; stdio; Tools sections): JSON-RPC 2.0 messages; no initialize handshake - per-request _meta protocolVersion and mandatory server/discover, unsupported version error -32022; 2025-11-25 and earlier are legacy; stdio newline-delimited, no non-MCP stdout, logs to stderr; tools/list and tools/call with inputSchema, optional outputSchema and structuredContent; tool-name charset rule.
- Limitations / opposing findings: New breaking revision; many hosts may still be legacy; extensions opt-in.
- Provenance / licence: Spec contributions Apache-2.0, docs CC-BY-4.0, some older MIT (repository LICENSE).
- Decision: Dual-era stdio server (2026-07-28 and legacy 2025-11-25) with supported versions in one constant; -32022 contract test; stdout-purity test; tool-name regex in registry; structuredContent validated; stdin-close exit test.
- Informs: MG-143, MG-182, MG-183, MG-184, MG-185, MG-186, MG-194, MG-196, MG-197, MG-198, MG-199, MG-200, MG-201, MG-299

**S077** JSON-RPC Working Group (2010). *JSON-RPC 2.0 Specification*. jsonrpc.org. No DOI; <https://www.jsonrpc.org/specification>. Accessed 2026-11-30; verification: official page (https://www.jsonrpc.org/specification).

- Claim (Request object; Notification; Error object; Batch): jsonrpc must be '2.0'; requests without id are notifications; standard error codes -32700/-32600/-32601/-32602/-32603; empty batch is invalid.
- Limitations / opposing findings: Stable; MCP restricts usage per revision.
- Provenance / licence: Copyright JSON-RPC Working Group; use/copy permitted with notice; document unmodified.
- Decision: JSON-RPC codec against these codes; fuzz malformed JSON, missing method and notification no-reply; batch handling decided per MCP revision.
- Informs: MG-182, MG-184, MG-199


### File-format specifications (5)

**S079** W3C Music Notation Community Group; ed. Michael Good (2021). *MusicXML 4.0 (Final Community Group Report)*. W3C Community Group report (w3.org). No DOI; <https://www.w3.org/2021/06/musicxml40/>. Accessed 2026-11-30; verification: official page (https://www.w3.org/2021/06/musicxml40/).

- Claim ('Status of this document'; 'File Listings'): Final Community Group Report, not a W3C Standard; provides XSDs (musicxml.xsd, xlink.xsd, xml.xsd, container.xsd, opus.xsd, sounds.xsd) and catalog.
- Limitations / opposing findings: Community report, not Recommendation.
- Provenance / licence: W3C Community Final Specification Agreement; copyright the Contributors.
- Decision: Vendor XSD set with licence notice only after owner approval; CI XSD validation with offline catalog; FSA in third-party notices.
- Informs: MG-142, MG-143, MG-157, MG-158, MG-195, MG-295, MG-299

**S085** MIDI Association (living page (spec file v1.0 96-1-4)). *Standard MIDI Files Specification (RP-001) download page*. midi.org. No DOI; <https://midi.org/standard-midi-files-specification>. Accessed 2026-11-30; verification: official page (https://midi.org/standard-midi-files-specification).

- Claim (page body): Official page offering RP-001 Standard MIDI Files Specification (file v1-0 96-1-4) with download and member sign-up links.
- Limitations / opposing findings: Technical content (chunks, formats, running status, meta events) not verified - PDF not downloaded; download terms ambiguous.
- Provenance / licence: MIDI Association document; obtain only by owner download, never commit.
- Decision: Owner action: obtain RP-001 and record hash in local ignored cache before MIDI production work relies on new clauses; existing independent-parser tests remain the oracle.
- Informs: MG-151, MG-155, MG-157, MG-158, MG-195, MG-295, MG-513, MG-446

**S086** MIDI Association (living page). *General MIDI specifications page*. midi.org. No DOI; <https://midi.org/general-midi>. Accessed 2026-11-30; verification: official page (https://midi.org/general-midi).

- Claim (page body): Official page listing GM1, GM2 and GM Lite documents; GM1 defines a minimum General MIDI System configuration.
- Limitations / opposing findings: Program/percussion tables not verified from the page; download terms as S085.
- Provenance / licence: MIDI Association document; not committed.
- Decision: GM mapping tables remain independently maintained with tests; owner to obtain GM1 document to confirm drum map before MG-233/MG-295 extensions.
- Informs: MG-209, MG-233, MG-294, MG-295

**S087** Nosek, B. A.; Ebersole, C. R.; DeHaven, A. C.; Mellor, D. T. (2018). *The preregistration revolution*. Proceedings of the National Academy of Sciences 115(11):2600-2606. DOI 10.1073/pnas.1708274114; <https://doi.org/10.1073/pnas.1708274114>. Accessed 2026-11-30; verification: bibliographic record (https://api.crossref.org/works/10.1073/pnas.1708274114).

- Claim (title/thesis; text not read): Preregistering hypotheses and the analysis plan before observing outcomes distinguishes confirmatory from exploratory research.
- Limitations / opposing findings: Only the Crossref record was verified (publisher page returned 403); general empirical-science argument, not music-specific.
- Provenance / licence: PNAS article; cited, not reproduced.
- Decision: MG-145 freezes hypotheses, outcomes, arms and analysis before round-2 tuning; changes only as new versions with rationale.
- Informs: MG-145, MG-285, MG-287


**S150** MIDI Association (living page). *MIDI 1.0 Control Change Messages (Data Bytes)*. midi.org. No DOI; <https://midi.org/midi-1-0-control-change-messages>. Accessed 2026-11-30; verification: official page (https://midi.org/midi-1-0-control-change-messages).

- Claim (controller number table): Controller table: 0 bank select MSB and 32 its LSB; 6/38 data entry MSB/LSB; 96/97 data increment/decrement; 98/99 NRPN LSB/MSB; 100/101 RPN LSB/MSB; 120-127 channel mode messages; 20-31 undefined; 11 expression.
- Limitations / opposing findings: Living page; only the controller assignments listed were read; no device behaviour is implied.
- Provenance / licence: MIDI Association page; facts paraphrased, nothing copied or committed.
- Decision: MG-295 refuses lanes and articulation controllers on 0, 32, 6, 38, 96-101 and 120-127; the cc-basic profile uses undefined controller 20.
- Informs: MG-295, MG-516


**S151** MIDI Association (living page). *Summary of MIDI 1.0 Messages*. midi.org. No DOI; <https://midi.org/summary-of-midi-1-0-messages>. Accessed 2026-11-30; verification: official page (https://midi.org/summary-of-midi-1-0-messages).

- Claim (Channel Voice Messages; Channel Mode Messages): Channel voice messages: note off/on (key, velocity), control change (controller 0-119, value 0-127), program change, channel pressure, pitch bend as two 7-bit bytes LSB first with centre 2000H; controllers 120-127 are reserved for channel mode messages.
- Limitations / opposing findings: Summary page; the page does not define note-on with velocity 0 (the independent reader treats it as note-off per common SMF practice).
- Provenance / licence: MIDI Association page; paraphrased, not committed.
- Decision: Lane value ranges (0..127; pitch bend -8192..8191 written as value+8192, LSB first) and the independent reader's message lengths follow this summary.
- Informs: MG-295, MG-515, MG-520, MG-521, MG-523


### Round 3 workspace storage (18)

**S360** SQLite Consortium / D. Richard Hipp (sqlite.org) (living page). *Write-Ahead Logging*. sqlite.org. No DOI; <https://www.sqlite.org/wal.html>. Accessed 2026-11-30; verification: official page (https://www.sqlite.org/wal.html).

- Claim (sections 1 Overview, 2.1 Checkpointing, 3 Activating and configuring WAL mode): WAL lets readers and writers proceed concurrently, needs shared memory so all processes must be on the same host (no network filesystem), keeps -wal and -shm files beside the database, checkpoints copy WAL content back (default near 1000 pages) and long readers can stall them; synchronous FULL syncs the WAL on every commit while NORMAL may lose recent commits on power loss.
- Limitations / opposing findings: Living page; behaviour depends on version and VFS; no measurement made here.
- Provenance / licence: SQLite documentation is in the public domain (S364); paraphrased, nothing copied or committed.
- Decision: Workspace database runs in WAL mode on a local disk only, one writer, readers on separate connections; checkpoints off the UI thread; -wal/-shm treated as part of the database.
- Informs: MG-317, MG-319


**S361** SQLite Consortium / D. Richard Hipp (sqlite.org) (living page). *Pragma statements supported by SQLite*. sqlite.org. No DOI; <https://www.sqlite.org/pragma.html>. Accessed 2026-11-30; verification: official page (https://www.sqlite.org/pragma.html).

- Claim (PRAGMA synchronous, foreign_keys, user_version, application_id, integrity_check, quick_check, busy_timeout): synchronous=FULL is ACID-durable in WAL mode whereas NORMAL may roll back committed transactions after power loss or crash; foreign key enforcement defaults off and is a no-op inside a transaction; user_version and application_id are free application integers in the header; integrity_check finds structural damage but not foreign key errors (foreign_key_check does).
- Limitations / opposing findings: Only the cited pragmas were read (first 100k characters of the page).
- Provenance / licence: SQLite documentation is in the public domain (S364); paraphrased, nothing copied or committed.
- Decision: Open sequence sets journal_mode=WAL, synchronous=FULL, foreign_keys=ON outside any transaction and reads them back; schema version kept in a schema_migrations table and mirrored in user_version; application_id identifies workspace files; restore/verify runs integrity_check plus foreign_key_check.
- Informs: MG-317, MG-319


**S362** SQLite Consortium / D. Richard Hipp (sqlite.org) (living page). *SQLite Foreign Key Support*. sqlite.org. No DOI; <https://www.sqlite.org/foreignkeys.html>. Accessed 2026-11-30; verification: official page (https://www.sqlite.org/foreignkeys.html).

- Claim (sections 2 Enabling foreign key support, 3 Required and suggested indexes, 4.2 Deferred constraints, 4.3 ON DELETE and ON UPDATE actions): Foreign keys are disabled by default and enabled per connection; parent keys must be PRIMARY KEY or UNIQUE; child-key indexes are almost always beneficial; constraints are immediate unless declared deferrable; actions include RESTRICT, CASCADE, SET NULL.
- Limitations / opposing findings: Living page; enforcement is per connection, so every connection must enable it.
- Provenance / licence: SQLite documentation is in the public domain (S364); paraphrased, nothing copied or committed.
- Decision: Schema declares every reference with an explicit parent key, an index on each child key and RESTRICT (no cascading deletes of history); tests execute the DDL with enforcement on and expect violations to fail.
- Informs: MG-317, MG-319


**S363** SQLite Consortium / D. Richard Hipp (sqlite.org) (living page). *SQLite Online Backup API*. sqlite.org. No DOI; <https://www.sqlite.org/backup.html>. Accessed 2026-11-30; verification: official page (https://www.sqlite.org/backup.html).

- Claim (sections 1 Using the online backup API, 1.1 Other backup techniques, 3 Online backup of a running database): The backup API copies a live database page by page into a destination that ends as a consistent snapshot, restarting when another connection writes; VACUUM INTO and sqlite3_rsync are listed alternatives.
- Limitations / opposing findings: The API needs the C interface; it is not exposed by Qt Sql.
- Provenance / licence: SQLite documentation is in the public domain (S364); paraphrased, nothing copied or committed.
- Decision: With the Qt Sql adapter, backups use VACUUM INTO plus verification; the backup API becomes available if a pinned C build is adopted later.
- Informs: MG-317


**S364** SQLite Consortium / D. Richard Hipp (sqlite.org) (living page). *SQLite Copyright*. sqlite.org. No DOI; <https://www.sqlite.org/copyright.html>. Accessed 2026-11-30; verification: official page (https://www.sqlite.org/copyright.html).

- Claim (page body: public domain dedication and Warranty of Title): SQLite code and documentation are dedicated to the public domain; some build scripts carry other licences but do not end up in the library; a Warranty of Title can be purchased where a licence document is required.
- Limitations / opposing findings: Not legal advice; jurisdictions that do not recognise the public domain are mentioned by the page itself.
- Provenance / licence: Official licence statement; nothing vendored.
- Decision: Vendoring a pinned amalgamation is licence-compatible with MIT distribution but is held for owner approval of the download; the Qt-bundled copy is covered by the Qt third-party inventory.
- Informs: MG-317


**S365** The Qt Company (living page (Qt 6)). *SQL Database Drivers (QSQLITE)*. doc.qt.io. No DOI; <https://doc.qt.io/qt-6/sql-driver.html>. Accessed 2026-11-30; verification: official page (https://doc.qt.io/qt-6/sql-driver.html).

- Claim (QSQLITE for SQLite (Version 3 and above); How to build the QSQLITE plugin; connection options): Qt ships SQLite 3 as a bundled third-party library for the QSQLITE driver (system SQLite optional at Qt build time); the driver retries locked writes up to QSQLITE_BUSY_TIMEOUT; reads and writes from different transactions can block until commit.
- Limitations / opposing findings: Living page; the bundled SQLite version is not stated on the page (observed locally instead).
- Provenance / licence: Qt documentation; paraphrased.
- Decision: Adapter uses QSQLITE with QSQLITE_BUSY_TIMEOUT and verifies sqlite_version() at open (minimum 3.37.0).
- Informs: MG-317


**S366** The Qt Company (living page (Qt 6)). *Thread-Support in Qt Modules*. doc.qt.io. No DOI; <https://doc.qt.io/qt-6/threads-modules.html>. Accessed 2026-11-30; verification: official page (https://doc.qt.io/qt-6/threads-modules.html).

- Claim (Threads and the SQL Module): A database connection must only be used from the thread that created it (it can be moved with moveToThread).
- Limitations / opposing findings: Living page; says nothing about SQLite-level concurrency.
- Provenance / licence: Qt documentation; paraphrased.
- Decision: One writer connection owned by the workspace service thread; each reader thread opens its own connection; no connection crosses threads.
- Informs: MG-317


**S367** K. Davis; B. Peabody; P. Leach (IETF) (2024). *RFC 9562: Universally Unique IDentifiers (UUIDs)*. IETF RFC. No DOI; <https://www.rfc-editor.org/rfc/rfc9562.html>. Accessed 2026-11-30; verification: official page (https://www.rfc-editor.org/rfc/rfc9562.html).

- Claim (sections 4 (format), 5.4 (UUIDv4), 5.7 (UUIDv7), 8 (security considerations)): Text form is 8-4-4-4-12 hex groups, upper or lower case accepted on input; v4 is random apart from version/variant bits; v7 puts a 48-bit Unix millisecond timestamp in the most significant bits followed by random bits; UUIDs must not be used as security capabilities and should not be assumed hard to guess.
- Limitations / opposing findings: Only the first 100k characters were read; no conformance test vectors were used.
- Provenance / licence: IETF RFC; paraphrased.
- Decision: Workspace IDs are UUIDv7 printed in lowercase, parsed case-insensitively, version/variant validated; IDs never grant access.
- Informs: MG-318


**S368** SQLite Consortium / D. Richard Hipp (sqlite.org) (living page). *How To Corrupt An SQLite Database File*. sqlite.org. No DOI; <https://www.sqlite.org/howtocorrupt.html>. Accessed 2026-11-30; verification: official page (https://www.sqlite.org/howtocorrupt.html).

- Claim (sections 1.2-1.4 (backup or delete while in use, mispaired journals), 2.1 (broken locks on network filesystems), 3.1-3.2 (failure to sync, disk drives that do not honour sync)): Copying a live database mid-transaction can produce a corrupt mix; safe copies use the backup API, VACUUM INTO or sqlite3_rsync; separating or deleting a hot journal or WAL breaks recovery; network filesystems may have broken locking; drives can acknowledge writes before they are durable, which SQLite cannot detect; synchronous OFF risks corruption.
- Limitations / opposing findings: Living page; describes failure classes, not frequencies.
- Provenance / licence: SQLite documentation is in the public domain (S364); paraphrased, nothing copied or committed.
- Decision: Never copy the live file; keep -wal/-shm with the database; warn on network/sync folders; claim no hardware-level zero loss; fault-injection results reported separately from power-cut.
- Informs: MG-317


**S369** SQLite Consortium / D. Richard Hipp (sqlite.org) (living page). *Limits In SQLite*. sqlite.org. No DOI; <https://www.sqlite.org/limits.html>. Accessed 2026-11-30; verification: official page (https://www.sqlite.org/limits.html).

- Claim (Maximum length of a string or BLOB; Maximum length of an SQL statement): Default maximum string/BLOB length and SQL length are 1,000,000,000 bytes; limits can be lowered at run time and security-sensitive applications are advised to lower the string/BLOB maximum to a few million bytes; large values should be bound as parameters.
- Limitations / opposing findings: Run-time limit setting needs the C API.
- Provenance / licence: SQLite documentation is in the public domain (S364); paraphrased, nothing copied or committed.
- Decision: Payload bounds are enforced in the application and by CHECK(length(...)) constraints in the schema (blob data <= 64 MiB, text fields bounded); all values are bound parameters.
- Informs: MG-319, MG-321


**S370** A. Rundgren; B. Jordan; S. Erdtman (IETF) (2020). *RFC 8785: JSON Canonicalization Scheme (JCS)*. IETF RFC (Informational). No DOI; <https://www.rfc-editor.org/rfc/rfc8785.html>. Accessed 2026-11-30; verification: official page (https://www.rfc-editor.org/rfc/rfc8785.html).

- Claim (sections 3.2.1 (whitespace), 3.2.2 (primitives), 3.2.3 (sorting), 3.2.4 (UTF-8), Appendix F): A canonical JSON form emits no whitespace, serialises numbers per ECMAScript, sorts object members by UTF-16 code units recursively, keeps array order and encodes UTF-8, producing deterministic bytes suitable for hashing or signing.
- Limitations / opposing findings: MidiGenesis does not implement JCS; its serializer sorts by byte order and uses its own number printing, which equals JCS only for ASCII keys.
- Provenance / licence: IETF RFC; paraphrased.
- Decision: The revision envelope hashes the existing deterministic core JSON (sorted ASCII keys, no whitespace, integers for ticks and IDs) and pins golden hashes; JCS conformance is not claimed.
- Informs: MG-320


**S371** National Institute of Standards and Technology (2015). *FIPS 180-4 Secure Hash Standard (SHS)*. FIPS PUB 180-4. No DOI; <https://csrc.nist.gov/pubs/fips/180-4/upd1/final>. Accessed 2026-11-30; verification: official page (https://csrc.nist.gov/pubs/fips/180-4/upd1/final).

- Claim (publication landing page (abstract)): The standard specifies hash algorithms producing message digests used to detect whether messages changed since the digest was generated.
- Limitations / opposing findings: Only the landing page was read; algorithm details and test vectors come from the existing MG-020 SHA-256 implementation and its tests.
- Provenance / licence: US government publication; paraphrased.
- Decision: Component, envelope and blob hashes use SHA-256 for integrity detection; tests include the standard 'abc' digest as a sanity vector.
- Informs: MG-320, MG-321


**S372** S. Chacon; B. Straub (2014 (living web edition)). *Pro Git, 10.2 Git Internals - Git Objects*. git-scm.com. No DOI; <https://git-scm.com/book/en/v2/Git-Internals-Git-Objects>. Accessed 2026-11-30; verification: official page (https://git-scm.com/book/en/v2/Git-Internals-Git-Objects).

- Claim (section 10.2 Git Objects (object storage)): Git is a content-addressable store: the object name is the hash of a header (type, space, byte size, NUL) followed by the content, so equal content of the same type has one name and different types differ.
- Limitations / opposing findings: Describes Git's SHA-1 object format; MidiGenesis only borrows the header-plus-content idea.
- Provenance / licence: Book text CC BY-NC-SA; paraphrased, nothing copied.
- Decision: Blob hash = SHA-256 of 'mgblob1 <kind> <size>' NUL content, so identical payloads of one kind deduplicate and kinds cannot alias.
- Informs: MG-321, MG-363


**S373** Git project (living document). *Git hash function transition*. git-scm.com. No DOI; <https://git-scm.com/docs/hash-function-transition>. Accessed 2026-11-30; verification: official page (https://git-scm.com/docs/hash-function-transition).

- Claim (Background; Choice of hash; Caveats (meaning of signatures)): After a practical SHA-1 collision (SHAttered, 2017) Git moves to SHA-256; content hashes detect accidental corruption, and trusting a name for intended content depends on the hash's collision resistance, with signatures used where authenticity matters.
- Limitations / opposing findings: Design document of another project; no statement about MidiGenesis threat model.
- Provenance / licence: Git documentation (GPL-2.0 project docs); paraphrased.
- Decision: Hashes in the workspace are integrity names only: a stored blob is byte-compared on dedupe hits, never accepted because a caller presents a hash, and no permission is derived from knowing a hash.
- Informs: MG-321


**S374** SQLite Consortium / D. Richard Hipp (sqlite.org) (living page). *SQLite Over a Network, Caveats and Considerations*. sqlite.org. No DOI; <https://www.sqlite.org/useovernet.html>. Accessed 2026-11-30; verification: official page (https://www.sqlite.org/useovernet.html).

- Claim (Issues arising with remote database files; Recommendations; Summary): Network filesystems can lose or reorder writes and have unreliable locking, so a database on another machine risks corruption; recommended alternatives are a client/server database, a same-host WAL database behind a proxy, or rollback mode with exclusive access; SQLite is designed for data and application on one machine.
- Limitations / opposing findings: Living page; recommendations are general.
- Provenance / licence: SQLite documentation is in the public domain (S364); paraphrased, nothing copied or committed.
- Decision: Workspace stays on a local filesystem; the app warns on network shares and cloud-sync folders and uses the portable archive for transfer.
- Informs: MG-317


**S375** SQLite Consortium / D. Richard Hipp (sqlite.org) (living page). *SQLite As An Application File Format*. sqlite.org. No DOI; <https://www.sqlite.org/appfileformat.html>. Accessed 2026-11-30; verification: official page (https://www.sqlite.org/appfileformat.html).

- Claim (list of advantages): An SQLite file gives a single-file document with atomic transactions, incremental updates, a self-describing schema, an application ID for file typing, concurrent readers and a stable, documented format.
- Limitations / opposing findings: Advocacy page by the SQLite authors; disadvantages are not discussed there.
- Provenance / licence: SQLite documentation is in the public domain (S364); paraphrased, nothing copied or committed.
- Decision: Supports one authoritative workspace database instead of a JSON file plus journal; the alternatives table records the counter-arguments (Qt dependency, network shares).
- Informs: MG-317


**S376** SQLite Consortium / D. Richard Hipp (sqlite.org) (living page). *BEGIN TRANSACTION*. sqlite.org. No DOI; <https://www.sqlite.org/lang_transaction.html>. Accessed 2026-11-30; verification: official page (https://www.sqlite.org/lang_transaction.html).

- Claim (Transactions; DEFERRED, IMMEDIATE and EXCLUSIVE transactions): Only one write transaction exists at a time; a deferred transaction that later writes can fail with SQLITE_BUSY mid-transaction, while BEGIN IMMEDIATE takes the write lock up front; in WAL mode EXCLUSIVE equals IMMEDIATE; a failed COMMIT leaves the transaction open.
- Limitations / opposing findings: Living page.
- Provenance / licence: SQLite documentation is in the public domain (S364); paraphrased, nothing copied or committed.
- Decision: Every workspace commit runs as BEGIN IMMEDIATE on the single writer connection; busy is surfaced as a typed retryable error, never a silent overwrite.
- Informs: MG-317, MG-485


**S377** SQLite Consortium / D. Richard Hipp (sqlite.org) (living page). *STRICT Tables*. sqlite.org. No DOI; <https://www.sqlite.org/stricttables.html>. Accessed 2026-11-30; verification: official page (https://www.sqlite.org/stricttables.html).

- Claim (sections 1 Introduction, 2 Datatypes, 3 Backwards compatibility): STRICT tables (SQLite 3.37.0, 2021-11-27) enforce declared column types INT, INTEGER, REAL, TEXT, BLOB or ANY and reject lossy values; older versions cannot read schemas containing STRICT tables without writable_schema.
- Limitations / opposing findings: Living page.
- Provenance / licence: SQLite documentation is in the public domain (S364); paraphrased, nothing copied or committed.
- Decision: All workspace tables are STRICT; the adapter refuses an effective SQLite older than 3.37.0.
- Informs: MG-319

### Security and credential storage (5)

**S076** Model Context Protocol project (2026). *MCP Security Best Practices (revision 2026-07-28)*. modelcontextprotocol.io. No DOI; <https://modelcontextprotocol.io/specification/2026-07-28/basic/security_best_practices>. Accessed 2026-11-30; verification: official page (https://modelcontextprotocol.io/specification/2026-07-28/basic/security_best_practices).

- Claim ('Local MCP Server Compromise'; 'State Handle Hijacking'; 'SSRF'): Local servers should prefer stdio; one-click local setup must show the exact command and get consent; state handles are not authentication and should be random and user-bound; SSRF guidance for URLs.
- Limitations / opposing findings: Much OAuth/HTTP content less relevant to stdio-only server.
- Provenance / licence: Apache-2.0 spec content.
- Decision: Stdio only, no listener; 128-bit random workspace handles bound to workspace; host docs show exact command; items added to threat model.
- Informs: MG-144, MG-170, MG-184, MG-185, MG-196, MG-198, MG-298

**S080** Microsoft (living document). *Windows Credential Manager API: CredWriteW, CredReadW, CREDENTIALW*. Microsoft Learn. No DOI; <https://learn.microsoft.com/en-us/windows/win32/api/wincred/nf-wincred-credwritew>. Accessed 2026-11-30; verification: official page (credwritew, credreadw and ns-wincred-credentialw pages).

- Claim (Syntax, Parameters, Remarks; CREDENTIALW Members): CredWriteW creates or replaces a credential by TargetName/Type; CredReadW returns ERROR_NOT_FOUND when missing and must be freed with CredFree; generic blob max 5*512 bytes; persist session/local machine/enterprise.
- Limitations / opposing findings: Tied to logon session; network logons lack credential sets.
- Provenance / licence: Microsoft Learn terms of use.
- Decision: Keys as CRED_TYPE_GENERIC 'MidiGenesis/<provider>' with LOCAL_MACHINE persistence (no roaming); reject >2560 bytes; RAII CredFree and buffer zeroing; dedicated test target name.
- Informs: MG-144, MG-169, MG-172

**S081** Microsoft (living document). *CryptProtectData function (dpapi.h)*. Microsoft Learn. No DOI; <https://learn.microsoft.com/en-us/windows/win32/api/dpapi/nf-dpapi-cryptprotectdata>. Accessed 2026-11-30; verification: official page (https://learn.microsoft.com/en-us/windows/win32/api/dpapi/nf-dpapi-cryptprotectdata).

- Claim (Parameters; Remarks): DPAPI encrypts a blob typically decryptable only by the same user logon on the same machine, adds integrity; LOCAL_MACHINE widens access; output freed with LocalFree.
- Limitations / opposing findings: Roaming profiles; prompt-struct flow deprecated.
- Provenance / licence: Microsoft Learn terms of use.
- Decision: DPAPI only as fallback/at-rest encryption of audit data; never LOCAL_MACHINE; UI forbidden flag.
- Informs: MG-144, MG-169, MG-180

**S083** OWASP Cheat Sheet Series (living document). *OWASP Server-Side Request Forgery Prevention Cheat Sheet*. cheatsheetseries.owasp.org. No DOI; <https://cheatsheetseries.owasp.org/cheatsheets/Server_Side_Request_Forgery_Prevention_Cheat_Sheet.html>. Accessed 2026-11-30; verification: official page (https://cheatsheetseries.owasp.org/cheatsheets/Server_Side_Request_Forgery_Prevention_Cheat_Sheet.html).

- Claim ('Cases'; 'Deny-list (Last Resort)'): Use allowlists for known destinations, disable redirects, resolve and validate every IP against DNS rebinding; deny-lists as last resort including mapped addresses.
- Limitations / opposing findings: Server-side oriented; adapted to a desktop client.
- Provenance / licence: CC BY-SA 4.0.
- Decision: Fixed HTTPS allowlist for api.anthropic.com; local endpoint must resolve to loopback after normalisation; redirects disabled; tests with hex/octal/mapped encodings.
- Informs: MG-139, MG-144, MG-170, MG-171, MG-298

**S084** R. Fielding; M. Nottingham; J. Reschke (eds.) (2022). *RFC 9110: HTTP Semantics*. RFC Editor / IETF (STD 97). DOI 10.17487/rfc9110; <https://doi.org/10.17487/rfc9110>. Accessed 2026-11-30; verification: official page (https://www.rfc-editor.org/rfc/rfc9110.html ; Crossref API record api.crossref.org/works/10.17487/RFC9110).

- Claim (Section 15.4 'Redirection 3xx'): Clients may follow redirects automatically but should take care with unsafe methods, should drop origin-bound credentials on redirect and detect cycles.
- Limitations / opposing findings: Client behaviour implementation-defined.
- Provenance / licence: IETF Trust Legal Provisions.
- Decision: Provider calls never follow redirects; if ever enabled strip auth headers cross-origin; test no auth leak on 307 to another host.
- Informs: MG-139, MG-144, MG-169, MG-170, MG-298


### Legal and licence sources (9)

**S064** OEIS Foundation Inc. (living document). *The OEIS End-User License Agreement*. oeis.org. No DOI; <https://oeis.org/wiki/The_OEIS_End-User_License_Agreement>. Accessed 2026-11-30; verification: official page (https://oeis.org/wiki/The_OEIS_End-User_License_Agreement).

- Claim (EULA page): OEIS content is CC BY-SA 4.0 with attribution to the OEIS; non-share-alike use requires arrangement.
- Limitations / opposing findings: Share-alike could conflict with bundling in an MIT distribution.
- Provenance / licence: CC BY-SA 4.0.
- Decision: No OEIS data bundled; sequences computed by own code; A-numbers only as attributed links; packaging check rejects b-files.
- Informs: MG-237, MG-252, MG-299

**S073** Anthropic (effective 2025-06-17 as shown). *Commercial Terms of Service*. anthropic.com/legal. No DOI; <https://www.anthropic.com/legal/commercial-terms>. Accessed 2026-11-30; verification: official page (https://www.anthropic.com/legal/commercial-terms).

- Claim (Section B 'Customer Content'): Section B states Anthropic may not train models on Customer Content from the Services.
- Limitations / opposing findings: Legal text, not legal advice; user's own agreement governs; Usage Policy not fetched.
- Provenance / licence: Anthropic legal terms, proprietary.
- Decision: App ships no key; user brings own key under own agreement; settings link to terms without restating them as guarantees.
- Informs: MG-172, MG-179, MG-299

**S082** The Qt Company (living document). *Qt: Obligations of the LGPL*. qt.io. No DOI; <https://www.qt.io/licensing/open-source-lgpl-obligations>. Accessed 2026-11-30; verification: official page (https://www.qt.io/licensing/open-source-lgpl-obligations).

- Claim ('Developing with LGPL'): LGPL use requires providing Qt source (or offer), enabling relinking (dynamic linking recommended), installation information under LGPLv3, licence text and notice.
- Limitations / opposing findings: Vendor summary, not the licence or legal advice.
- Provenance / licence: The Qt Company website content.
- Decision: Ship Qt as DLLs, include LGPLv3/GPLv3 texts and notices, document source access, CI packaging check for licence files.
- Informs: MG-142, MG-299

**S122** The projectM Team (2026). *libprojectM 4.1.8 public C API headers (projectM-4/core.h, audio.h, render_opengl.h, parameters.h, types.h) and ProjectM.cpp render path*. projectM-visualizer/projectm GitHub release v4.1.8 (libprojectM-4.1.8.tar.gz). No DOI; <https://github.com/projectM-visualizer/projectm/releases/tag/v4.1.8>. Accessed 2026-11-30; verification: full text (Official release tarball libprojectM-4.1.8.tar.gz (SHA-256 f72135e8b8e5fd807f908537255b41ac7ba4830309265e830cb756535487239e, equal to the digest GitHub publishes); headers and src/libprojectM/ProjectM.cpp read locally).

- Claim (include/projectM-4/*.h declarations; src/libprojectM/ProjectM.cpp RenderFrame; CMakeLists.txt OpenGL/GLEW block): The C API offers projectm_create/destroy, set_window_size, pcm_add_float (count = samples per channel, PROJECTM_MONO/STEREO), load_preset_file, set_preset_locked, opengl_render_frame and get_version_components; render_frame draws into the default framebuffer (binds framebuffer 0) and needs a current OpenGL 3.3 context; 4.1.8 has no external frame-time setter; on Windows the library is built against GLEW (find_package(GLEW REQUIRED)).
- Limitations / opposing findings: Single release read; the C++ interface is non-portable upstream and not used; frame timing inside projectM follows its own clock, so preset timing cannot be driven from the feed clock.
- Provenance / licence: LGPL-2.1-only (LICENSE.txt, COPYING, vcpkg.json); headers read, not copied; library user-installed and dynamically loaded, never committed or distributed.
- Decision: MG-296 resolves exactly nine C entry points at runtime (ProjectMApi), feeds PCM per feed frame, loads section presets with presets locked, renders into the default framebuffer of a hidden OpenGL 3.3 core surface and reads it back; GLEW is initialised through the already-loaded glew32.dll.
- Informs: MG-296


**S123** Milan Ikits; Marcelo E. Magallon; Lev Povalahev; Nigel Stewart and contributors (2026). *GLEW 2.3.1 LICENSE.txt and Windows binary release*. nigels-com/glew GitHub release glew-2.3.1. No DOI; <https://github.com/nigels-com/glew/releases/tag/glew-2.3.1>. Accessed 2026-11-30; verification: full text (Official asset glew-2.3.1-win32.zip (SHA-256 3792b7bb563d2870ce08491fd3f1147f2fe6a27a43076df475eea7c2b853fd0f, equal to the published digest); LICENSE.txt read locally).

- Claim (LICENSE.txt (glew-2.3.1 root); bin/Release/x64/glew32.dll): The GLEW library is distributed under the Modified BSD License with Mesa 3-D (MIT) and Khronos (MIT) license portions; the GPL text in doc/ applies to the upstream code generator, not the library.
- Limitations / opposing findings: Only the license file and binary layout were inspected; GLEW internals not reviewed.
- Provenance / licence: Modified BSD + MIT; binary placed by the user next to the user-installed libprojectM; not committed or distributed.
- Decision: Record GLEW as an optional, user-installed runtime dependency of libprojectM on Windows in dependencies.json and third-party notices; MidiGenesis never links or ships it.
- Informs: MG-296

**S170** Microsoft Corporation (2026 (Visual Studio 18.11.3 installation)). *Distributable Code for Microsoft Visual Studio (Redist.txt, Visual Studio 18 Community installation)*. Visual Studio 18 Community, Licenses/1033/Redist.txt. No DOI; <https://aka.ms/vs/18/redistribution>. Accessed 2026-11-30; verification: full text (Local file C:/Program Files/Microsoft Visual Studio/18/Community/Licenses/1033/Redist.txt (3 lines, SHA-256 2d69e3b0ac782d5513b503bafdf269a93c4fec0f1f8efac82bfbfa4b6296aef5) read offline; the deployed CRT files come from VC/Redist/MSVC/14.51.36231/x64/Microsoft.VC145.CRT).

- Claim (Redist.txt lines 1-3): The installed Redist.txt names the Visual Studio distributable-code list but contains no file list; it refers to https://aka.ms/vs/18/redistribution for the current version.
- Limitations / opposing findings: The online distributable-code list was not read (offline pass), so whether it names vcruntime140*.dll, msvcp140*.dll and concrt140.dll for this edition is not verified here; license terms, not legal advice.
- Provenance / licence: Microsoft license document, proprietary; cited, not copied.
- Decision: Keep the VC++ runtime claim (DC-06) as open owner decision OD-2: confirm against the current list, or stop deploying the CRT and require vc_redist.x64.exe.
- Informs: MG-299

**S171** The Qt Company; Free Software Foundation (license texts) (2026 (Qt 6.11.1 installation)). *Qt 6.11.1 open-source installation license file (Licenses/LICENSE: GPLv3 and LGPLv3) and licenseInfo.txt*. Qt online installer, open-source installation C:/Qt. No DOI; <https://download.qt.io/official_releases/qt/>. Accessed 2026-11-30; verification: full text (Local files C:/Qt/Licenses/LICENSE (SHA-256 2004ee3ef8282a85f7dbd035dfacf63cf03d569537bc08655ffeb140ea3671c5) and C:/Qt/licenseInfo.txt ('License type [Opensource]', SHA-256 5400bda130de4fd84900a000b0659f3e71c8078cf37d9fce18f682da2c0e37e6) read offline).

- Claim (LICENSE 'GENERAL' preamble; GPL-3.0 section 6 'User Product' and 'Installation Information'; LGPL-3.0 section 4 'Combined Works'): Most Qt functionality is available under LGPLv3 while some tools and add-ons are GPLv3 only; LGPL-3.0 section 4 permits conveying a Combined Work that uses the library through a suitable shared library mechanism (4(d)(1)), and section 4(e) asks for Installation Information only where GPL-3.0 section 6 would (object code conveyed in or with a User Product as part of its transfer).
- Limitations / opposing findings: License text read, not legal advice; the LGPL-only status of each deployed module relies on Qt's module licensing and was not re-verified per module.
- Provenance / licence: LGPL-3.0 and GPL-3.0 texts (verbatim copying permitted); shipped in the package as Qt-LICENSE-LGPL3-GPL3.txt.
- Decision: Keep Qt and FFmpeg as separate unmodified DLLs, state relinking and source locations in the notices (checked by distribution_check.py), and leave the corresponding-source mechanism as open owner decision OD-1.
- Informs: MG-299

**S172** Qwen team (model); lmstudio-community (quantization) (2026). *Local Qwen3.8-27B GGUF file metadata (LM Studio model folder lmstudio-community/Qwen3.8-27B-GGUF)*. LM Studio local model store (user profile .lmstudio/models). No DOI; <https://huggingface.co/lmstudio-community/Qwen3.8-27B-GGUF>. Accessed 2026-11-30; verification: full text (GGUF v3 header key-value metadata of Qwen3.8-27B-Q4_K_M.gguf read offline with a standard-library parser (weights not loaded)).

- Claim (GGUF header general.* keys): The general.* metadata gives architecture qwen35, name Qwen_Qwen3.8 27B, size label 27B and quantization fields but no general.license key, so the model license cannot be read from the file itself.
- Limitations / opposing findings: The URL is derived from LM Studio's local folder naming and was not fetched; the model card and its Apache-2.0 statement (the owner's statement) were not read in this offline pass.
- Provenance / licence: Model weights user-installed outside the repository; not committed, shipped or downloaded by MidiGenesis; only metadata keys were read.
- Decision: Record LM Studio/Qwen as a user-side service (DC-14, not shipped) and the license wording for user docs as open owner decision OD-5.
- Informs: MG-299

**S200** Microsoft Corporation (2025). *Visual Studio Redistribution: Distributable Code Files for Visual Studio 2026 and later*. Microsoft Learn, Visual Studio release documentation (page dated 2025-11-11). No DOI; <https://learn.microsoft.com/en-us/visualstudio/releases/2026/redistribution>. Accessed 2026-11-30; verification: official page (One read-only fetch of the official page on 2026-11-30 (owner decision OD-2: verify, then ship); the page is the Distributable List / REDIST.TXT referenced by the Visual Studio 2026 license terms that the installed Redist.txt (S170) points to).

- Claim (Section 'Distributable Code Files for Visual Studio 2026 and later', subsection 'Visual C++ Runtime Files'): For licensed Visual Studio Enterprise, Professional, Community and Build Tools users, the Visual C++ Runtime Files entry allows copying and distributing with a program any file within [VisualStudioFolder]\VC\redist and its subfolders, unmodified, except the debug_nonredist and onecore\debug_nonredist folders; pre-release or preview files are excluded.
- Limitations / opposing findings: Living page (re-verify at each release); it lists folders rather than individual DLL names, so coverage of the shipped files rests on their provenance: all 8 shipped CRT DLLs are byte-identical to VC\Redist\MSVC\14.51.36231\x64\Microsoft.VC145.CRT (.autonomy/evidence/MG-299/owner-decisions/od2-crt-provenance.log). Distribution stays subject to the Visual Studio license terms the owner accepted; license facts, not legal advice.
- Provenance / licence: Microsoft documentation, cited and paraphrased, not copied.
- Decision: Mark the VC++ runtime claim DC-06 verified (owner decision OD-2, 2026-11-30: verify, then ship) and keep deploying the unmodified CRT DLLs app-locally.
- Informs: MG-299

**S201** Qwen team (2026). *Qwen3.8-27B model card (Hugging Face repository Qwen/Qwen3.8-27B)*. Hugging Face model repository Qwen/Qwen3.8-27B. No DOI; <https://huggingface.co/Qwen/Qwen3.8-27B>. Accessed 2026-11-30; verification: official page (One read-only fetch of the official model card on 2026-11-30 (owner decision OD-5: name as a tested example); the repository exists and its card header states the license).

- Claim (Model card header (License field) and the 'Browse Quantizations' link): The official Qwen3.8-27B model card states the license apache-2.0 in its header metadata; it points to quantized variants usable in llama.cpp, Ollama or LM Studio.
- Limitations / opposing findings: Living page; the card shows no LICENSE file link or update date in the extracted content. The license applies to the upstream weights; the LM Studio community GGUF build used on the development host carries no license metadata (S172). MidiGenesis neither ships nor downloads any model; license facts, not legal advice.
- Provenance / licence: Model card cited and paraphrased; no weights or card text committed.
- Decision: Name qwen/qwen3.8-27b in LM Studio as a tested example (MG-128/MG-181) with the license as stated on this card and a link (DC-19, OD-5 decided 2026-11-30).
- Informs: MG-299


### Round 3 UX and design system sources (MG-309..MG-313) (19)

Added 2026-11-30 for the Round 3 information architecture, mental model, wireframes, design system and trust
language features; counted separately from the Round 2 totals above. Feature notes: docs/lab/engineering/rounds/round3/research/.

**S380** Jakob Nielsen (Nielsen Norman Group) (1994 (updated 2020, reviewed 2024-01-30)). *10 Usability Heuristics for User Interface Design*. nngroup.com article. No DOI; <https://www.nngroup.com/articles/ten-usability-heuristics/>. Accessed 2026-11-30; verification: official page (Live retrieval of the article page).

- Claim (Heuristics 1-10 (sections 'Visibility of System Status' to 'Help and Documentation')): Ten general interface heuristics including visibility of system status, match with users' language, user control and undo, consistency and standards, error prevention, recognition rather than recall, and helping users recognise, diagnose and recover from errors in plain language with a suggested fix.
- Limitations / opposing findings: Heuristics are broad rules of thumb from expert review, not empirical results for music software; applying them does not demonstrate usability.
- Provenance / licence: Cited and paraphrased only; no text or images copied.
- Decision: Use as review criteria for the IA (consistency, recognition), the glossary (users' language) and error copy (plain language, cause, fix).
- Informs: MG-309, MG-310, MG-313

**S381** Jakob Nielsen (Nielsen Norman Group) (2006). *Progressive Disclosure*. nngroup.com article. No DOI; <https://www.nngroup.com/articles/progressive-disclosure/>. Accessed 2026-11-30; verification: official page (Live retrieval of the article page).

- Claim (Sections on initial vs secondary features and 'more than two levels'): Show the most important options first and defer specialised options to a clearly labelled secondary display; designs beyond two disclosure levels tend to have low usability; the split should be chosen from task analysis and usage evidence.
- Limitations / opposing findings: Web-era article; the split must be validated per product; two-level advice is a guideline, not a measured threshold for desktop DAWs.
- Provenance / licence: Cited and paraphrased only.
- Decision: AI-first level as the initial display, Professional level and advanced views as secondary; cap discovery depth at 3 steps (level, workspace, panel).
- Informs: MG-309

**S382** Ableton AG (2024 (Live 12 manual, living document)). *Ableton Live 12 Reference Manual: Live Concepts*. ableton.com manual. No DOI; <https://www.ableton.com/en/manual/live-concepts/>. Accessed 2026-11-30; verification: official page (Live retrieval of the manual chapter).

- Claim (Sections 'Session View', 'Arrangement View', 'Clip View', 'Device View', 'Browser'): Live has two main views (Session and Arrangement) over the same tracks and mixer; switching views changes the display only; Clip and Device views are detail areas; views switch by Tab, view selectors, menu or dedicated shortcuts.
- Limitations / opposing findings: Describes one commercial product's conventions; no usability data; UI and artwork are not reused.
- Provenance / licence: Cited and paraphrased only; no UI copied.
- Decision: Workspaces are views over one song (no per-view score copy); workspace switching has keyboard shortcuts and a visible selector.
- Informs: MG-309, MG-311

**S383** The Qt Company (Qt 6 (living document)). *QMainWindow Class (saveState/restoreState, dock widgets)*. doc.qt.io. No DOI; <https://doc.qt.io/qt-6/qmainwindow.html>. Accessed 2026-11-30; verification: official page (Live retrieval of the class reference).

- Claim (saveState(), restoreState(), addDockWidget(), tabifyDockWidget()): saveState stores toolbar and dock geometry with a version number; restoreState rejects a mismatched version; each dock and toolbar needs a unique objectName for identification; restoreState should only receive data produced by a compatible application version.
- Limitations / opposing findings: API reference; behaviour must be re-verified on the pinned Qt version at implementation.
- Provenance / licence: Cited and paraphrased only.
- Decision: Treat dock object names as stable identities in the capability map; renaming a dock requires a map migration and a layout-version bump.
- Informs: MG-309

**S384** Megan Chan (Nielsen Norman Group); updates a 2010 article by Jakob Nielsen (2024 (reviewed 2026-09-01)). *Mental Models and User Experience Design*. nngroup.com article. No DOI; <https://www.nngroup.com/articles/mental-models/>. Accessed 2026-11-30; verification: official page (Live retrieval of the article page).

- Claim (Sections on definition, mental-model inertia and fixing mismatches): A mental model is what users believe about a system; models come from prior experience with other products, differ between users and resist change; mismatches are fixed by changing the system or by clearer labels, instructions and onboarding.
- Limitations / opposing findings: Practitioner article; recommends think-aloud testing that this project has not performed (no participant study).
- Provenance / licence: Cited and paraphrased only.
- Decision: Ground the glossary in familiar DAW/document terms (song, version, draft), one label per concept, and explain new concepts (proposal, role) in one sentence.
- Informs: MG-310

**S387** W3C SVG Working Group (2018 (Candidate Recommendation, living editor's drafts)). *Scalable Vector Graphics (SVG) 2: Document Structure*. W3C. No DOI; <https://www.w3.org/TR/SVG2/struct.html>. Accessed 2026-11-30; verification: official page (Live retrieval of the specification chapter (first part)).

- Claim (5.1 svg element: width, height, viewBox; descriptive elements title and desc): width and height on the outermost svg give the intrinsic size; viewBox lets the document scale to an arbitrary viewport; title, desc and metadata are permitted descriptive child elements.
- Limitations / opposing findings: Only the first part of the chapter was read; accessible-name mapping of title/desc (section 5.7) not verified here.
- Provenance / licence: Cited and paraphrased only.
- Decision: Wireframes are hand-written SVG with explicit width/height equal to the viewBox (1280x720 or 1920x1080) and a title element; checker validates these attributes.
- Informs: MG-311

**S388** W3C (Accessibility Guidelines Working Group) (2024 (W3C Recommendation 12 December 2024)). *Web Content Accessibility Guidelines (WCAG) 2.2*. W3C Recommendation. No DOI; <https://www.w3.org/TR/WCAG22/>. Accessed 2026-11-30; verification: official page (Live retrieval of the Recommendation (sections read in two passes)).

- Claim (SC 1.4.1, 1.4.3, 1.4.11, 2.5.8; definitions 'contrast ratio', 'relative luminance', 'large scale (text)'): Text needs contrast at least 4.5:1, large text (18 pt, or 14 pt bold) at least 3:1; UI components and graphical objects at least 3:1 against adjacent colours; colour must not be the only visual means; targets at least 24 by 24 CSS pixels; contrast ratio is (L1+0.05)/(L2+0.05) with relative luminance from linearised sRGB (threshold 0.04045, weights 0.2126/0.7152/0.0722).
- Limitations / opposing findings: Written for web content; used as desktop design targets only; meeting computed ratios is not a conformance claim.
- Provenance / licence: W3C document cited and paraphrased; formula reimplemented independently.
- Decision: Design token checker computes WCAG contrast for every text/background and UI pair; minimum control size 24 px; colour is always paired with a non-colour cue.
- Informs: MG-311, MG-312, MG-410

**S389** W3C WAI (2026 (updated 4 October 2026)). *Understanding Success Criterion 1.4.11: Non-text Contrast*. W3C WAI Understanding WCAG 2.2. No DOI; <https://www.w3.org/WAI/WCAG22/Understanding/non-text-contrast.html>. Accessed 2026-11-30; verification: official page (Live retrieval).

- Claim (Sections on user interface components, adjacent colours, focus indicators, exceptions): Visual information needed to identify controls and their states, and focus indicators, needs 3:1 against adjacent colours; inactive (disabled) components are exempt; text in graphics follows 1.4.3 instead.
- Limitations / opposing findings: Informative guidance, not normative; web-oriented.
- Provenance / licence: Cited and paraphrased only.
- Decision: Token pairs of kind 'ui' (borders, focus ring, track colour on canvas, status glyphs) are checked at 3:1; disabled text is excluded and labelled as such.
- Informs: MG-312, MG-533

**S390** Masataka Okabe, Kei Ito (2002 (modified 2008)). *Color Universal Design (CUD): How to make figures and presentations that are friendly to Colorblind people*. J*FLY data depository (University of Cologne mirror). No DOI; <https://jfly.uni-koeln.de/color/>. Accessed 2026-11-30; verification: official page (Live retrieval of the page).

- Claim (Palette figure and accompanying advice): Recommends a palette of hues distinguishable by people with common colour-vision deficiencies and warns that simulations do not reproduce individual vision, that thin lines and small blue or yellow text are hard to read, and that colour-blind people should be consulted.
- Limitations / opposing findings: The palette values appear only as an image on the page (not copied); simulation is approximate; no consultation with colour-blind users has been performed for this project.
- Provenance / licence: Principle cited; palette values not copied; MidiGenesis track colours are original values chosen and checked by script.
- Decision: Original 12-colour track palette spaced in hue and lightness, verified by simulated-deficiency distance check, always paired with track number/name label and pattern.
- Informs: MG-312, MG-410

**S391** Gustavo M. Machado, Manuel M. Oliveira, Leandro A. F. Fernandes (2009). *A Physiologically-based Model for Simulation of Color Vision Deficiency*. IEEE Transactions on Visualization and Computer Graphics 15(6):1291-1298. DOI 10.1109/TVCG.2009.113; <https://www.inf.ufrgs.br/~oliveira/pubs_files/CVD_Simulation/CVD_Simulation.html>. Accessed 2026-11-30; verification: official page (Live retrieval of the authors' project page with the published simulation matrices).

- Claim (Matrices table, severity 1.0 (protanopia, deuteranopia, tritanopia); errata note): Provides 3x3 RGB matrices simulating protan, deutan and tritan deficiencies at severities 0 to 1, with 1.0 representing dichromacy.
- Limitations / opposing findings: The project page does not state whether matrices apply to linear or gamma-encoded RGB; we apply them to linearised sRGB as a heuristic screen, not a model of any individual's vision.
- Provenance / licence: Numeric matrices cited as published scientific data and used in an independent check script.
- Decision: Design token checker requires every pair of track palette colours to remain separated (minimum distance) under all three simulated dichromacies.
- Informs: MG-312, MG-410, MG-532

**S392** The Qt Company (Qt 6 (living document)). *QPalette Class*. doc.qt.io. No DOI; <https://doc.qt.io/qt-6/qpalette.html>. Accessed 2026-11-30; verification: official page (Live retrieval of the class reference).

- Claim (enum ColorRole, enum ColorGroup): QPalette defines colour roles (Window, WindowText, Base, AlternateBase, ToolTipBase, ToolTipText, PlaceholderText, Text, Button, ButtonText, BrightText, Highlight, HighlightedText, Link, LinkVisited, Accent since Qt 6.6 and bevel roles) in Active, Inactive and Disabled groups.
- Limitations / opposing findings: Accent requires Qt 6.6+; the project baseline is Qt 6.5+, so Accent is optional.
- Provenance / licence: Cited and paraphrased only.
- Decision: Token JSON includes a qpalette mapping per theme using these role names so a later Qt feature can load it without a translation table; Accent marked optional.
- Informs: MG-312

**S393** The Qt Company (Qt 6 (living document)). *QStyleHints Class (colorScheme, accessibility)*. doc.qt.io. No DOI; <https://doc.qt.io/qt-6/qstylehints.html>. Accessed 2026-11-30; verification: official page (Live retrieval of the class reference).

- Claim (Property colorScheme; property accessibility): colorScheme (Qt 6.5) follows the system light/dark scheme; setColorScheme/unsetColorScheme are Qt 6.8; explicit palette entries set by the application are not overwritten when the scheme changes; accessibility hints (Qt 6.10) expose platform settings such as high contrast.
- Limitations / opposing findings: Overrides are hints not supported on every platform; newer APIs exceed the Qt 6.5 baseline.
- Provenance / licence: Cited and paraphrased only.
- Decision: Themes are explicit user choices (light, dark, high contrast) with 'follow system' as default where the Qt version supports it; no automatic theme change without a visible setting.
- Informs: MG-312

**S394** Microsoft (2021 (updated 2026-07-14)). *Typography in Windows*. Microsoft Learn, Windows apps design. No DOI; <https://learn.microsoft.com/en-us/windows/apps/design/signature-experiences/typography>. Accessed 2026-11-30; verification: official page (Live retrieval of the page).

- Claim (Type ramp table; Typography best practices in Windows 11): Windows 11 uses Segoe UI Variable with a type ramp (caption 12/16, body 14/20, body large 18/24, subtitle 20/28, title 28/36, title large 40/52, display 68/92 effective pixels), sentence case, semibold for emphasis, minimum 12 px regular or 14 px semibold.
- Limitations / opposing findings: Written for WinUI/XAML; Qt Widgets use point sizes and the system font, so values are mapped approximately.
- Provenance / licence: Cited and paraphrased only; font not bundled.
- Decision: Typography tokens follow the Windows ramp sizes in pixels with the system UI font family (no bundled font), sentence case labels, no italics for status.
- Informs: MG-312

**S395** Microsoft (2026 (updated 2026-08-29)). *Contrast themes (Windows apps)*. Microsoft Learn, Windows apps accessibility. No DOI; <https://learn.microsoft.com/en-us/windows/apps/design/accessibility/high-contrast-themes>. Accessed 2026-11-30; verification: official page (Live retrieval of the page).

- Claim (Contrast colors table; Best practices; Hard-coded colors): Contrast themes use a constrained palette (typically 7:1 or more) of system colours (window, window text, hotlight, gray text, highlight, highlight text, button face, button text) that users can customise; apps should not hard-code colours in high contrast and must keep foreground/background pairings.
- Limitations / opposing findings: WinUI guidance; Qt mapping of these system colours depends on the Qt version and style.
- Provenance / licence: Cited and paraphrased only.
- Decision: High-contrast theme tokens are defined as semantic pairs with a 7:1 text target and documented mapping to the Windows system colour roles; when the OS contrast theme is active the system colours take precedence.
- Informs: MG-312, MG-533

**S396** Tim Neusesser, Evan Sunwall (Nielsen Norman Group) (2023). *Error-Message Guidelines*. nngroup.com article. No DOI; <https://www.nngroup.com/articles/error-message-guidelines/>. Accessed 2026-11-30; verification: official page (Live retrieval of the article page).

- Claim (Sections Visibility, Communication, Efficiency): Show errors near their source with redundant non-colour indicators, match presentation to severity, use plain language describing the specific problem, offer constructive next steps, avoid blame, and preserve the user's input.
- Limitations / opposing findings: Web-form oriented practitioner guidance.
- Provenance / licence: Cited and paraphrased only.
- Decision: Every recovery message states what happened, what is safe, what is not saved and the next action; never blames the user; keeps unsent prompt text.
- Informs: MG-313

**S397** Microsoft (2022 (page updated 2025-07-24)). *Error Messages (Windows desktop UX guidelines)*. Microsoft Learn, Win32 UX guide. No DOI; <https://learn.microsoft.com/en-us/windows/win32/uxguide/mess-error>. Accessed 2026-11-30; verification: official page (Live retrieval of the page).

- Claim (Introduction; 'Is this the right user interface?'; Hall of Shame commentary): Effective error messages say that a problem occurred, why, and give a solution the user can perform; errors that can be prevented or corrected automatically should be; background-task problems belong in status areas rather than modal dialogs.
- Limitations / opposing findings: Written for Windows 7 era applications; still current guidance page but not WinUI-specific.
- Provenance / licence: Cited and paraphrased only.
- Decision: Trust messages use problem/cause/solution structure; background task failures appear in the header status area and task list, modal dialogs only when work is blocked.
- Informs: MG-313

**S398** Aurora Harley (Nielsen Norman Group) (2018). *Visibility of System Status (Usability Heuristic #1)*. nngroup.com article. No DOI; <https://www.nngroup.com/articles/visibility-system-status/>. Accessed 2026-11-30; verification: official page (Live retrieval of the article page).

- Claim (Main sections on feedback and transparency): Users need to know the current system state to decide what to do; feedback confirms whether actions worked and reduces repeated actions; silently changing state erodes trust while explaining status and offering choices builds it.
- Limitations / opposing findings: General practitioner article; no music-software data.
- Provenance / licence: Cited and paraphrased only.
- Decision: Save, network and task states are always visible with distinct labels (saving, saved, not saved, uncertain); no silent state changes or invented progress.
- Informs: MG-313

### Round 3 sources S300-S309 (MG-302, MG-303)

**S300** The Qt Company (2026). *QWidget Class (Qt 6 documentation): grab() and accessibleName*. Qt 6 reference documentation. No DOI; <https://doc.qt.io/qt-6/qwidget.html>. Accessed 2026-11-30; verification: official page (live retrieval of the official reference page (member function and property documentation)).

- Claim (Member Function Documentation: QPixmap QWidget::grab(const QRect &rectangle); Property Documentation: accessibleName): grab() renders the widget, optionally limited to a rectangle, into a pixmap and also paints its child widgets in place; accessibleName is the name assistive technologies announce, is empty by default and matters most for controls without their own text.
- Limitations / opposing findings: The page does not state how grab() behaves for a never-shown top-level window or which platform plugins support it; fonts and DPI of captures depend on the host.
- Provenance / licence: Read only; no Qt documentation text copied beyond short identifiers.
- Decision: Hypothesis: grab() of the live, never-shown studio widgets gives honest 'actual' captures without touching the desktop. Alternative rejected: QScreen::grabWindow (needs a visible window, can capture other apps). Test: MG-302 screenshot manifest labels method and platform; inventory flags controls with neither text nor accessibleName.
- Informs: MG-302, MG-520

**S301** The Qt Company (2026). *QGuiApplication Class (Qt 6 documentation): supported command line options and platformName*. Qt 6 reference documentation. No DOI; <https://doc.qt.io/qt-6/qguiapplication.html>. Accessed 2026-11-30; verification: official page (live retrieval of the official reference page).

- Claim (QGuiApplication constructor: Supported Command Line Options; Property Documentation: platformName): The -platform option selects the platform abstraction plugin and overrides QT_QPA_PLATFORM; platform names include windows and offscreen among others.
- Limitations / opposing findings: The page lists the offscreen plugin without describing its rendering or font behaviour.
- Provenance / licence: Read only.
- Decision: Hypothesis: running the same inventory tool under offscreen (CI) and windows (native rendering, hidden window) gives a deterministic structure and native-looking captures. Alternative: a visible desktop session (not reproducible in CTest). Test: manifest records QGuiApplication::platformName() per image; drift test uses offscreen only.
- Informs: MG-302

**S302** The Qt Company (2026). *QKeySequence Class (Qt 6 documentation): SequenceFormat and standard shortcuts*. Qt 6 reference documentation. No DOI; <https://doc.qt.io/qt-6/qkeysequence.html>. Accessed 2026-11-30; verification: official page (live retrieval of the official reference page).

- Claim (Detailed Description: Standard Shortcuts; enum QKeySequence::SequenceFormat; enum QKeySequence::StandardKey): PortableText is meant for reading and writing files while NativeText is the platform string shown to users; standard key bindings are platform dependent and a Windows column is given in the standard shortcuts table.
- Limitations / opposing findings: Bindings for standard keys vary by platform and Qt version, so an inventory is only valid for the host platform and Qt build it ran on.
- Provenance / licence: Read only.
- Decision: Hypothesis: storing PortableText keeps the committed inventory stable while NativeText documents what a Windows user sees. Alternative: hard-coding shortcut strings from source (misses StandardKey mapping). Test: drift test over the generated shortcut list and duplicate-shortcut gap detection.
- Informs: MG-302

**S303** Maria Rosala (Nielsen Norman Group) (2020). *Task Analysis: Support Users in Achieving Their Goals*. Nielsen Norman Group articles (published 2020-09-20). No DOI; <https://www.nngroup.com/articles/task-analysis/>. Accessed 2026-11-30; verification: official page (live retrieval of the published article).

- Claim (Sections 'Stage 1: Gather Information' and 'Stage 2: Analyze Tasks'): Task analysis studies how users carry out tasks toward a goal; information is gathered by observation, interviews, records, activity sampling or analyst simulation, and is usually documented as a hierarchical task analysis whose plans capture variation such as novices taking more steps than experts; the diagram is then evaluated for number of steps, frequency, cognitive and physical demand and time.
- Limitations / opposing findings: Practitioner article, not a peer-reviewed study; it warns that analyst simulations and self-reports miss details that observing real users would reveal ('you are not the user'). MidiGenesis has no participant study, so its task analysis is an analyst simulation over the actual UI inventory only.
- Provenance / licence: Read only; paraphrased, no text copied.
- Decision: Hypothesis: a hierarchical, step-counted flow per journey with separate novice and experienced plans, grounded in real inventory ids, exposes failure points before redesign. Alternative: GOMS/keystroke-level timing (rejected for now: needs measured operator times; step counts are recorded instead). Test: MG-303 checker resolves every step to an inventory id and recomputes step counts; MG-314/MG-552 later measure clicks and success.
- Informs: MG-303

### Round 3 provider routing sources (MG-482..MG-484)

Added 2026-11-30 for the unified provider factory, provider profile IDs and role routing; Round 3 entries also record design hypothesis, alternatives and test. Feature notes: docs/lab/engineering/rounds/round3/research/.

**S400** Anthropic (living document). *Claude API errors (HTTP errors, Retries)*. platform.claude.com documentation. No DOI; <https://platform.claude.com/docs/en/api/errors>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-482 research); the HTTP error list and the Retries section were read).

- Claim (Section 'HTTP errors' (400, 401, 403, 429, 529 entries) and section 'Retries'): 401 means a credential problem (malformed, revoked or expired key) and 403 means the key lacks permission for the resource. 429 means a rate limit, a tier spend cap or a ramp limit; a spend-cap 429 keeps failing until access resumes, so retries after a 429 should be limited. A 400 is also returned when a spend limit you set is reached. 529 means the API is temporarily overloaded.
- Limitations / opposing findings: Living document; it describes the first-party Claude API, and partner platforms differ. No request was sent to verify behaviour; all MidiGenesis tests use scripted mocks.
- Provenance / licence: Official documentation paraphrased; nothing copied or committed.
- Design hypothesis: Only credential failures are fixed by another account; usage and overload failures are not and must surface to the user.
- Alternatives: Fail over on every 4xx/5xx (rejected: evades usage limits); no failover (rejected: removes the owner-approved recovery for revoked keys).
- Test: tests/qt/test_provider_factory.cpp failoverOnlyOnUnusableKeys (401, 403 switch; 429, 400 spend limit, 529 do not).
- Decision: MG-482: every Claude chain uses the existing account failover only for 401/403 (unusable key) and never for 429, 400 spend limit or 529, so a usage limit is never dodged by switching accounts. The default budget layer adds no automatic retries.
- Informs: MG-482, MG-484, MG-493


**S401** OWASP Cheat Sheet Series (living document). *Server Side Request Forgery Prevention Cheat Sheet*. cheatsheetseries.owasp.org. No DOI; <https://cheatsheetseries.owasp.org/cheatsheets/Server_Side_Request_Forgery_Prevention_Cheat_Sheet.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-482 research)).

- Claim (Sections on allowlist validation, redirect handling and DNS resolution checks): Build outbound requests from an allowlist entry rather than accepting full URLs; disable redirect following; apply the same destination policy to retries and fallback connections; resolve host names and check every resolved address before connecting, because domain allowlisting alone does not prevent DNS rebinding.
- Limitations / opposing findings: Generic web-application guidance; MidiGenesis's endpoint policy (MG-139/MG-170) predates this note, which is used here to justify a single choke point, not to re-derive the policy.
- Provenance / licence: OWASP content (CC BY-SA) paraphrased; nothing copied.
- Design hypothesis: A single construction site guarantees that every outbound request gets the same allowlist, no-redirect and DNS checks.
- Alternatives: Per-call-site checks (rejected: easy to forget; the drift MG-482 removes).
- Test: governance.architecture and governance.architecture_negative (planted bypasses).
- Decision: MG-482: one factory constructs every adapter and only the guarded transport creates network objects, enforced by the architecture rules provider-adapter-factory-only and network-objects-transport-only.
- Informs: MG-482


**S402** The Qt Company (living document (Qt 6)). *QNetworkAccessManager Class (Qt 6)*. doc.qt.io. No DOI; <https://doc.qt.io/qt-6/qnetworkaccessmanager.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-482 research)).

- Claim (Detailed Description): One access manager instance should be enough for a whole Qt application; being a QObject, it can only be used from the thread it belongs to.
- Limitations / opposing findings: Describes Qt's class only; whether MidiGenesis should share one manager across worker threads is not decided by this source.
- Provenance / licence: Qt documentation (GFDL) paraphrased; nothing copied.
- Design hypothesis: Confining network objects to one file keeps thread affinity and policy enforcement in one reviewed place.
- Alternatives: An application-wide shared manager (deferred: adapters run on worker threads; the existing transport is already per request).
- Test: governance.architecture rule network-objects-transport-only and its negative test.
- Decision: MG-482: Qt network objects exist only in the guarded transport (src/qt/llm.cpp), created on the calling worker thread per request; a static rule forbids them elsewhere.
- Informs: MG-482


**S403** Anthropic (living document). *Models overview (Claude API model IDs and the Models API)*. platform.claude.com documentation. No DOI; <https://platform.claude.com/docs/en/about-claude/models/overview>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-482/MG-483 research)).

- Claim (Latest models table notes ('Claude API ID') and section 'Using the Models API'): Every Claude model ID is a pinned snapshot, including the dateless IDs; the Models API reports per-model input and output token limits and a capabilities object.
- Limitations / opposing findings: Living document; the model lineup and capability fields change. MidiGenesis ships no model id and never queries the Models API automatically.
- Provenance / licence: Official documentation paraphrased; nothing copied.
- Design hypothesis: An exact model id is a stable, nonsecret identity component for provenance and profiles.
- Alternatives: Display names or aliases (rejected: not stable identities).
- Test: test_provider_factory layerOrderLocal (audit model); test_provider_profile identity tests.
- Decision: MG-482 records the exact configured model id in the audit and budget ledger of every chain; MG-483 stores it in the nonsecret provider profile, with capabilities supplied by the user configuration.
- Informs: MG-482, MG-483


**S404** A. Barth (IETF) (2011). *RFC 6454: The Web Origin Concept*. IETF RFC Series (Standards Track). No DOI; <https://www.rfc-editor.org/rfc/rfc6454>. Accessed 2026-11-30; verification: full text (One read-only page fetch of the RFC Editor HTML on 2026-11-30 (MG-483 research); sections 4 and 6 read).

- Claim (Section 4 (Origin of a URI) and section 6.2 (ASCII Serialization of an Origin)): The origin of a URI is the triple of scheme, host and port, with scheme and host lower-cased and the protocol's default port used when the URI gives none; non-hierarchical or unsupported URIs get a unique opaque origin. The ASCII serialization is scheme, '://', host, plus ':' and the port only when it differs from the default.
- Limitations / opposing findings: Defines web origins for browser security; MidiGenesis uses only its normalization rule for naming provider endpoints, not its security model.
- Provenance / licence: IETF RFC (Trust Legal Provisions) paraphrased; nothing copied.
- Design hypothesis: Normalizing to an origin makes profile ids stable across spellings and removes every URL part that could carry a token.
- Alternatives: Store the full base URL (rejected: unstable ids, may carry credentials).
- Test: tests/unit/test_provider_profile.cpp canonicalOrigins and idsAreOpaqueAndDeterministic.
- Decision: MG-483: a provider profile stores the RFC 6454 origin of its endpoint (default port omitted, base path dropped) and refuses user information, query and fragment, so equal endpoints get one id and no credential can be carried in the endpoint.
- Informs: MG-483


**S405** OWASP Cheat Sheet Series (living document). *Secrets Management Cheat Sheet*. cheatsheetseries.owasp.org. No DOI; <https://cheatsheetseries.owasp.org/cheatsheets/Secrets_Management_Cheat_Sheet.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-483 research)).

- Claim (Sections 1 (Introduction), 8 (Detection), 8.1 and 8.2): Organizations often keep secrets hardcoded in plaintext in source and configuration files; detection should run early (before commit) and cover API keys, connection strings, passwords, private keys and session tokens; secrets should come from a secrets manager at runtime.
- Limitations / opposing findings: Organizational guidance for services and pipelines; applied here only to the rule that portable configuration must never carry a secret.
- Provenance / licence: OWASP content (CC BY-SA) paraphrased; nothing copied.
- Design hypothesis: Refusing secrets at the data-structure boundary is more reliable than trusting every caller.
- Alternatives: Rely on callers and later redaction only (rejected: defence in depth).
- Test: tests/unit/test_provider_profile.cpp secretsEmailsAndPathsAreRefused, jsonRoundTripAndNoSecrets; tests/qt/test_provider_profiles_store.cpp registryRoundTripWithoutSecrets.
- Decision: MG-483: provider profiles and the references stored with songs refuse key-, token- and e-mail-shaped values and credential-named fields by construction; keys stay in the Windows Credential Manager (MG-169).
- Informs: MG-483


**S406** Anthropic (living document). *Choosing the right model*. platform.claude.com documentation. No DOI; <https://platform.claude.com/docs/en/about-claude/models/choosing-a-model>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-484 research)).

- Claim (Sections 'Establish key criteria' and 'Combine models'): Choosing a model balances capabilities, speed and cost (and effort on supporting models); multi-model setups pair lower-cost models for bulk work with a stronger model for harder decisions, for example an orchestrator delegating to lower-cost workers.
- Limitations / opposing findings: Vendor guide for Claude models only; says nothing about local models or musical tasks; no routing quality claim is derived from it.
- Provenance / licence: Official documentation paraphrased; nothing copied.
- Design hypothesis: Roles differ in what they need from a model, so per-role selection is useful; recording profile and model keeps provenance truthful.
- Alternatives: One provider per session (rejected: owner-approved per-agent choice); automatic app-side routing (rejected: hidden choices and spending).
- Test: tests/unit/test_role_routing.cpp precedenceAndSources, dispatchUsesChosenProfileAndRecordsIt.
- Decision: MG-484: the musician selects a provider profile (Claude, local Qwen) or offline per composer role with per-task overrides; every dispatch records the exact profile and model so choices can be compared honestly.
- Informs: MG-484

### Round 3 playback and instrument sources (MG-512..MG-516)

Added 2026-11-30 for transport, tempo/meter playback, instrument preview selector, instrument browser and track mixer; Round 3 entries also record design hypothesis, alternatives and test. Feature notes: docs/lab/engineering/rounds/round3/research/.

**S480** The Qt Company (living document). *QAudioSink Class (Qt Multimedia 6)*. doc.qt.io Qt 6 documentation. No DOI; <https://doc.qt.io/qt-6/qaudiosink.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-512 research)).

- Claim (Section 'State and error handling' and the member function documentation of start, stop, suspend, resume, reset and stateChanged): suspend() pauses processing while keeping buffered data and resume() continues from the pre-suspend state; stop() releases the system resource and sets the stopped state; reset() halts output immediately and discards buffered data; every state change is reported through stateChanged, and errors leave the sink stopped.
- Limitations / opposing findings: Living documentation for the current Qt 6 release; the project's Qt 6 baseline may differ in minor details (for example the QAudio/QtAudio namespace rename noted on the page). No device behaviour was measured.
- Provenance / licence: Qt documentation (GFDL) paraphrased; nothing copied.
- Design hypothesis: A single transport that maps pause to 'keep position, stop pulling frames' and stop to 'release output and reset to start' gives consistent semantics regardless of which panel started playback.
- Alternatives: Each panel driving its own sink (rejected: competing output ownership); pause implemented as stop plus remembered position (rejected: needless device restarts).
- Test: tests/qt/test_transport_service.cpp seekPauseStopMirrorPlayer, preemptionStopsAndNotifiesFirst; tests/unit/test_transport_state.cpp identicalScriptForEveryOwner.
- Decision: MG-512: one TransportService owns the only preview player; pause keeps the position, stop releases output and returns to 0, and every state change is signalled so the studio shows the actual owner and state.
- Informs: MG-512, MG-517, MG-519, MG-526

**S481** Ableton AG (living document). *Live 12 Reference Manual, chapter 6 Arrangement View (6.3 Transport and Playback, 6.5 Time Signature Changes)*. ableton.com Live 12 manual. No DOI; <https://www.ableton.com/en/manual/arrangement-view/>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-512 and MG-513 research); sections 6.3 and 6.5 were read).

- Claim (Sections 6.3 'Transport and Playback' and 6.5 'Time Signature Changes'): The Arrangement Position fields show the play position in bars, beats and sixteenths and can be edited; double-clicking Stop (or Home on Windows) returns the insert marker to the start position. Time signature markers can be placed anywhere, are not quantized and may create fragmentary bars; the meter can also be changed at the current play location.
- Limitations / opposing findings: Vendor manual describing one commercial DAW; it shows a convention, not a usability result. MidiGenesis anchors meter changes to bar boundaries (MG-011) and does not support fragmentary bars.
- Provenance / licence: Ableton manual paraphrased; nothing copied.
- Design hypothesis: Musicians expect one shared transport with a musical position (bar.beat.tick) next to clock time, and a stop that returns to the start.
- Alternatives: Per-view transports (rejected: conflicting ownership); showing seconds only (rejected for MG-513: loses musical orientation under variable tempo/meter).
- Test: tests/gui/test_studio.cpp transportOwnership; tests/unit/test_tempo_position.cpp fixture round trips.
- Decision: MG-512: a single shared transport; MG-513: the transport reports bar/beat/tick derived from the exact tempo and meter map; meter changes stay bar-anchored (no fragmentary bars) as a documented difference.
- Informs: MG-512, MG-513, MG-442

**S482** FluidSynth project (living document). *FluidSynth API reference: MIDI Channel Messages*. fluidsynth.org API documentation. No DOI; <https://www.fluidsynth.org/api/group__midi__messages.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-514/MG-515 research)).

- Claim (Group 'MIDI Channel Messages': fluid_synth_all_notes_off, fluid_synth_all_sounds_off, fluid_synth_program_change, fluid_synth_cc): fluid_synth_all_notes_off moves every voice on a channel (or all channels with -1) into its release phase; fluid_synth_all_sounds_off stops them immediately without release; fluid_synth_program_change selects program 0..127 on a channel; fluid_synth_cc sends a controller 0..127 with value 0..127.
- Limitations / opposing findings: API reference of the current FluidSynth 2.x; MidiGenesis renders offline through a run-time loaded library and tests use an original substitute library, never FluidSynth itself.
- Provenance / licence: FluidSynth documentation paraphrased; nothing copied or bundled.
- Design hypothesis: Instrument choice is a per-channel program selected before rendering; previews that render complete note-on/note-off pairs offline end in silence by construction.
- Alternatives: Live synthesis with streamed note-ons (rejected for now: stuck notes on interruption need all-notes-off handling and a real-time thread).
- Test: tests/gui/test_instrument_preview.cpp sourceSelectorRightsAndVisibleFallback; tests/unit/test_instrument_browser.cpp pitchPreviewEndsInSilence.
- Decision: MG-514: FluidSynth remains an optional, explicitly selected source with oscillator fallback; MG-515: pitch auditions are offline one-note renders that always end in silence, and any new claim or stop silences the shared transport.
- Informs: MG-514, MG-515

**S483** FluidSynth project (living document). *FluidSynth API reference: SoundFont Management*. fluidsynth.org API documentation. No DOI; <https://www.fluidsynth.org/api/group__soundfont__management.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-514 research)).

- Claim (Group 'SoundFont Management', Detailed Description; fluid_synth_sfload and fluid_synth_sfunload): A SoundFont must be loaded into the synth before any sound is produced; fluid_synth_sfload stacks the loaded font on top, rejects structurally defective files and returns an ID or FLUID_FAILED; unloading is deferred while voices still use the samples.
- Limitations / opposing findings: Describes loading mechanics only; says nothing about SoundFont licensing, which remains the musician's recorded decision (MG-294 approval manifest).
- Provenance / licence: FluidSynth documentation paraphrased; nothing copied or bundled.
- Design hypothesis: Without a loaded, approved SoundFont FluidSynth cannot sound, so an explicit FluidSynth choice must fall back visibly to the built-in oscillator rather than fail playback.
- Alternatives: Fail playback when FluidSynth is selected but unusable (rejected: hides the music behind configuration); silent automatic fallback (rejected: the musician would not know why it sounds different).
- Test: tests/qt/test_fluidsynth_loader.cpp explicitFluidSynthFallsBackVisibly, oscillatorChoiceLoadsNoLibrary; tests/unit/test_instrument_source.cpp decisionTable.
- Decision: MG-514: three explicit instrument sources (automatic, oscillator, FluidSynth); an unusable FluidSynth choice plays with the oscillator under a visible banner naming the cause; the oscillator choice never loads the external library; rights shown only from recorded approvals.
- Informs: MG-514

**S484** MIDI Association (living page). *General MIDI Level 1*. midi.org. No DOI; <https://midi.org/?p=1417>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-515 research)).

- Claim (Page 'General MIDI Level 1' (sections 'General MIDI', 'Level 1')): Under MIDI, sounds are selected by program number rather than by a description of the sound; General MIDI Level 1 assigns a specific instrument name to each program number, but the specification does not define the acoustic characteristics of each named sound.
- Limitations / opposing findings: Overview page; the full GM1 document (sound set table, percussion map) is a member download and was not fetched. The 16 family groupings and program names used are the existing project table already used by production MIDI export (MG-295).
- Provenance / licence: MIDI Association page paraphrased; nothing copied or committed.
- Design hypothesis: An instrument browser can promise names and numbers but not timbre: the same program sounds different on the oscillator and on any SoundFont.
- Alternatives: Describing the expected sound of each program (rejected: not defined by GM1 and backend-dependent).
- Test: tests/unit/test_instrument_browser.cpp programListAndFamilies, search; tests/gui/test_instrument_browser.cpp dockSearchAndAccessibleNames.
- Decision: MG-515: the browser lists the 128 GM1 program names with 1-based numbers and families and makes no timbre claim; auditions use the musician's current instrument source (MG-514).
- Informs: MG-515

**S485** Ableton AG (living document). *Live 12 Reference Manual, chapter 18 Mixing (18.1 The Live Mixer, 18.6 Soloing and Cueing)*. ableton.com Live 12 manual. No DOI; <https://www.ableton.com/en/manual/mixing/>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-516 research); sections 18.1 and 18.6 were read).

- Claim (Section 18.1 'The Live Mixer' (items 2-5) and section 18.6 'Soloing and Cueing'): Turning off a track's Track Activator mutes its output; the Solo switch solos a track by muting all others, exclusive by default, with Ctrl-click or the Exclusive Solo option allowing several soloed tracks; each track has volume and pan controls; Solo in Place and the Cue mode let a track be previewed without changing what the main output plays, the Track Activator still deciding whether a track is heard at the Main output.
- Limitations / opposing findings: Vendor manual for one commercial DAW: a convention, not a usability result. Cue mode needs dedicated hardware outputs; MidiGenesis has a single preview output.
- Provenance / licence: Ableton manual paraphrased; nothing copied.
- Design hypothesis: Musicians expect mute and solo as monitoring controls where mute wins and several solos may combine, and expect preview-only monitoring adjustments to stay separate from what the main output (here: the song and its export) contains.
- Alternatives: Exclusive solo by default (deferred to a preference: the existing render rule combines solos); storing preview trims in the song (rejected: monitoring would leak into exports).
- Test: tests/unit/test_mixer.cpp soloMuteTruthTable, soloRenderEqualsMuteRender, previewMixNeverReachesSongOrExport; tests/gui/test_track_mixer.cpp songValuesAreOneUndoStepEach, previewValuesNeverTouchTheSong.
- Decision: MG-516: mute/solo are song playback flags with the combining-solo, mute-wins rule shown in words per track; MIDI volume/pan are tick-0 CC7/CC10 song values written to exported MIDI; trim and preview mute are session-only preview values never saved or exported.
- Informs: MG-516

### Round 3 human factors and DAW research (MG-304..MG-308) (31)

Round 3 entries carry the extra fields method, alternatives and test; they inform Round 3 features only and are validated per feature by `mg_repo_check round3-research`.

**S310** Saleema Amershi; Dan Weld; Mihaela Vorvoreanu; Adam Fourney; Besmira Nushi; Penny Collisson; Jina Suh; Shamsi Iqbal; Paul N. Bennett; Kori Inkpen; Jaime Teevan; Ruth Kikin-Gil; Eric Horvitz (2019). *Guidelines for Human-AI Interaction*. Proceedings of the 2019 CHI Conference on Human Factors in Computing Systems (CHI 2019), ACM. DOI 10.1145/3290605.3300233; <https://www.microsoft.com/en-us/research/publication/guidelines-for-human-ai-interaction/>. Accessed 2026-11-30; verification: full text (Crossref record for the DOI; Microsoft Research publication page (abstract); author-hosted camera-ready full text on the Microsoft Research site (Sections 1-8, Tables 1-4). The ACM Digital Library page refused automated access (HTTP 403) and was not read.).

- Claim (Table 1 (18 guidelines by phase); Sections 3-6 (four-phase method); Section 7 (Discussion and future work)): The paper condenses two decades of scattered human-AI design advice into 18 short, action-oriented guidelines for AI-infused products, grouped by when they apply: initially (G1-G2), during interaction (G3-G6), when the system is wrong (G7-G11) and over time (G12-G18). Applications and violations of every guideline were found across many product categories.
- Method: Four phases: affinity clustering of 168 candidate recommendations from industry, public articles and scholarship into 20 guidelines; an internal modified heuristic evaluation by 11 team members on 13 AI products reducing them to 18; a heuristic-evaluation style user study with 49 HCI practitioners on 20 products in 10 categories (785 examples, with clarity ratings); and an expert review of revised wordings by 11 UX/HCI experts.
- Limitations / opposing findings: Authors note a generality/specialization trade-off (weaker fit for non-GUI products and high-risk domains), deliberate exclusion of model-level principles not visible in the interface, trade-offs between guidelines (e.g. G13 vs G16), only light treatment of fairness and ethics, participants largely from one company, and some guidelines (G10, G14) hard to observe in a single session. The guidelines are not specific to music or creative tools.
- Provenance / licence: Paper cited and paraphrased; no text, tables or figures copied; PDF not committed.
- Decision (design hypothesis): Use the 18 guidelines as the requirement checklist for Studio 2.0 AI interaction: every guideline maps to an explicit MidiGenesis requirement, non-goal, failure case and test (docs/lab/engineering/rounds/round3/research/human-ai-guidelines.md).
- Alternatives: Google People + AI Guidebook or Apple Human Interface Guidelines (Machine learning) as the organizing frame; rejected as primary because Amershi et al. is the peer-reviewed, empirically checked set named by the AutoCreator.
- Test: python -I scripts/round3_research_check.py --feature MG-304 verifies 18/18 rows, phases and per-row test, failure case and owner features (CTest research.round3_mg304).
- Informs: MG-304, MG-310, MG-313, MG-441, MG-444

**S311** Microsoft (HAX Toolkit, Microsoft Research and Aether) (2026 (living page; no update date shown)). *HAX Toolkit Design Library: Guidelines for Human-AI Interaction (G1-G18 entries)*. Microsoft HAX Toolkit website. No DOI; <https://www.microsoft.com/en-us/haxtoolkit/library/>. Accessed 2026-11-30; verification: official page (Fetched the Design Library page (G1-G18 titles and one-sentence descriptions) and the Design Library overview page (filters by AI type, product category and guideline).).

- Claim (Design Library, guideline entries G1-G18; Design Library overview): The toolkit republishes the 18 CHI 2019 guidelines with current titles and short descriptions and pairs them with design patterns and real-product examples filterable by guideline, as practical guidance for building AI experiences people can understand and control.
- Method: Practitioner resource curated by Microsoft; examples are collected product illustrations, not a new empirical study.
- Limitations / opposing findings: Living page without a visible update date; the phase grouping is not shown on the fetched library page (taken from S310 Table 1); examples come from general AI products, none from music software.
- Provenance / licence: Microsoft web content cited and paraphrased; guideline titles only; no images or pattern text copied.
- Decision (design hypothesis): Use the toolkit's current guideline titles in the MG-304 matrix and its pattern catalogue as a lookup for UI options in downstream features.
- Alternatives: Cite only the 2019 paper wording (risks drift from the maintained toolkit); cite the MSR blog summary (secondary).
- Test: Every MG-304 matrix row cites S311 (checker rule); owners of downstream features re-check the living page when implementing.
- Informs: MG-304, MG-479

**S312** Microsoft (HAX Toolkit) (2026 (living page; no update date shown)). *HAX Toolkit: Guidelines for Human-AI Interaction overview and toolkit components (Design Patterns, Workbook, Playbook)*. Microsoft HAX Toolkit website. No DOI; <https://www.microsoft.com/en-us/haxtoolkit/ai-guidelines/>. Accessed 2026-11-30; verification: official page (Fetched the guidelines overview page (four interaction phases and links to the toolkit components); component pages were identified from its links but their content was not read.).

- Claim (Guidelines overview page: phase headings and toolkit component links): The toolkit frames the guidelines by four interaction phases and offers companion tools: a design-pattern catalogue, a workbook for planning guideline implementation with a team, and a playbook for anticipating failures of AI features.
- Method: Official product-guidance page; describes resources, reports no study.
- Limitations / opposing findings: Workbook and Playbook content were not read in this pass; only their existence and purpose as stated on the overview page are recorded.
- Provenance / licence: Microsoft web content cited and paraphrased; nothing copied.
- Decision (design hypothesis): Adopt the playbook idea of enumerating failure scenarios up front: each MG-304 row carries a concrete failure case, and downstream failure-injection features (MG-552..MG-571) test them.
- Alternatives: Ad hoc failure brainstorming per feature (less systematic); full HAX Workbook exercise with a team (no team or participants in scope).
- Test: Checker requires a non-empty failure case and test in every MG-304 row; MG-552..MG-571 own executable fault-injection tests.
- Informs: MG-304

**S313** Jakob Nielsen (Nielsen Norman Group) (1994 (page last reviewed 2024-01-30)). *10 Usability Heuristics for User Interface Design*. Nielsen Norman Group article. No DOI; <https://www.nngroup.com/articles/ten-usability-heuristics/>. Accessed 2026-11-30; verification: official page (Fetched the article page: title, author, original and last-reviewed dates, the ten headings and their summaries.).

- Claim (Headings #1-#10): Ten broad rules of thumb for interaction design (visibility of status, match with the real world, user control and freedom, consistency and standards, error prevention, recognition over recall, flexibility and efficiency, aesthetic and minimalist design, error recognition/diagnosis/recovery, help and documentation), used as the criteria of heuristic evaluation rather than as specific guidelines.
- Method: Practitioner heuristics derived by the author from earlier factor analysis of usability problems; the page itself reports no new study.
- Limitations / opposing findings: General principles, not domain-specific; a violation is a probable issue, not proven user difficulty; living page.
- Provenance / licence: NN/g article cited and paraphrased; heuristic names only; no text copied.
- Decision (design hypothesis): Review the existing Studio UI against all ten heuristics with findings tied to verified objectNames, actions and source lines (docs/lab/engineering/rounds/round3/research/usability-heuristics.md).
- Alternatives: Shneiderman's eight golden rules; ISO 9241-110 dialogue principles; cognitive walkthrough. Rejected as primary because the AutoCreator names Nielsen and NN/g.
- Test: python -I scripts/round3_research_check.py --feature MG-305 requires coverage of H1-H10 and verifies every cited source line (CTest research.round3_mg305).
- Informs: MG-305

**S314** Kate Kaplan (Nielsen Norman Group) (2021). *10 Usability Heuristics Applied to Complex Applications*. Nielsen Norman Group article (2021-08-15). No DOI; <https://www.nngroup.com/articles/usability-heuristics-complex-applications/>. Accessed 2026-11-30; verification: official page (Fetched the article page: author, date and the per-heuristic adaptations for complex, specialist software.).

- Claim (Headings #1-#10): Applies each of the ten heuristics to complex specialist applications: e.g. show completed and remaining steps for long operations, undo and cancel without losing work, live previews before committing, keyboard accelerators for experts while keeping standard paths, progressive disclosure of advanced options and specific actionable error messages.
- Method: Practitioner article with product examples; no new study reported.
- Limitations / opposing findings: Examples are enterprise/specialist tools, not music software; guidance, not evidence of effect sizes.
- Provenance / licence: NN/g article cited and paraphrased; no text or images copied.
- Decision (design hypothesis): Use the complex-application reading of each heuristic when judging the multi-dock studio (long AI jobs, previews, expert shortcuts).
- Alternatives: Apply only the generic heuristics (misses the long-task and expert-path aspects of a composition workstation).
- Test: MG-305 findings cite S314 where the complex-application reading drives the severity or recommendation (checker verifies citation).
- Informs: MG-305

**S315** Kate Kaplan (Nielsen Norman Group) (2020). *8 Design Guidelines for Complex Applications*. Nielsen Norman Group article (2020-11-08). No DOI; <https://www.nngroup.com/articles/complex-application-design/>. Accessed 2026-11-30; verification: official page (Fetched the article page: author, date and the eight guideline headings with explanations.).

- Claim (Headings #1-#8): Eight guidelines for complex applications: support learning by doing with safe trial and error, help users discover more efficient methods, provide flexible non-linear pathways, help users track actions and thought processes across interruptions, coordinate transitions between tools and workspaces, reduce clutter without reducing capability, ease movement between primary and secondary information, and make important information salient.
- Method: Practitioner synthesis from NN/g research on complex applications; no new study on this page.
- Limitations / opposing findings: Not music-specific; the guidelines are qualitative and must be translated into testable requirements.
- Provenance / licence: NN/g article cited and paraphrased; no text copied.
- Decision (design hypothesis): Check the studio against C1-C8 in addition to H1-H10; findings on dock clutter, interruption recovery and preview-before-commit use these guidelines.
- Alternatives: Treat complex-app guidance as out of scope (the studio creates 14 docks in src/gui/mainwindow.cpp; ignoring it would miss the main structural issue).
- Test: Checker requires every C1-C8 guideline to be assessed in the MG-305 note.
- Informs: MG-305

**S316** Jakob Nielsen (Nielsen Norman Group) (1994). *Severity Ratings for Usability Problems*. Nielsen Norman Group article (1994-11-01). No DOI; <https://www.nngroup.com/articles/how-to-rate-the-severity-of-usability-problems/>. Accessed 2026-11-30; verification: official page (Fetched the article page: factor list, 0-4 scale and the paragraphs on rater reliability.).

- Claim (Severity factors; 0-4 rating scale; reliability of ratings): Severity combines frequency, impact and persistence (plus market impact) and is usually condensed into a 0-4 scale from not a problem through cosmetic, minor and major to catastrophe; ratings by a single evaluator are unreliable, so averaging several independent raters (about three) is advised.
- Method: Practitioner method article; reliability statements summarize the author's earlier studies.
- Limitations / opposing findings: A single-rater review (this feature) is explicitly less reliable than the recommended multi-rater average.
- Provenance / licence: NN/g article cited and paraphrased; no text copied.
- Decision (design hypothesis): Rate every MG-305 finding 1-4 with stated frequency, impact and persistence, record that one agent rated them, and leave re-rating by additional raters as an owner option.
- Alternatives: Three-level high/medium/low scale (coarser, not comparable with NN/g practice).
- Test: Checker requires severity 1-4, the three factors per finding and ordering by severity.
- Informs: MG-305

**S317** Kate Moran; Kelley Gordon (Nielsen Norman Group) (2023). *How to Conduct a Heuristic Evaluation*. Nielsen Norman Group article (2023-06-25). No DOI; <https://www.nngroup.com/articles/how-to-conduct-a-heuristic-evaluation/>. Accessed 2026-11-30; verification: official page (Fetched the article page: preparation, independent evaluation, aggregation, discussion and limitations sections.).

- Claim (Sections on preparation, individual evaluation, aggregation and discussion, limitations): Heuristic evaluation is an inspection method in which 3-5 evaluators independently review a scoped interface against heuristics in a 1-2 hour timebox, log each issue, then aggregate and discuss; it finds probable issues cheaply but does not replace research with real users, and a heuristic violation is not automatically a problem.
- Method: Practitioner method guide; no study reported.
- Limitations / opposing findings: This feature uses one evaluator (an agent) and a source-code inspection plus offscreen behaviour rather than an interactive session, so coverage is lower than the recommended 3-5 evaluators.
- Provenance / licence: NN/g article cited and paraphrased; no text copied.
- Decision (design hypothesis): Document scope, evaluator count and inspection mode explicitly, and treat findings as probable issues to be confirmed by later automated task tests (MG-552..MG-557) and an optional owner walkthrough (MG-569).
- Alternatives: Wait for a multi-evaluator review (no human evaluators in scope; owner decision excludes participant studies).
- Test: Checker requires the evaluator-count and inspection-mode disclosure in the Method section and the evidence-status marker.
- Informs: MG-305

**S320** Ableton AG (2026 (Live 12 manual; no page date shown)). *Live 12 Reference Manual, chapter 10 Editing MIDI (10.8 Multi-Clip Editing, 10.8.1 Focus Mode)*. Ableton Live 12 Reference Manual (online). No DOI; <https://www.ableton.com/en/manual/editing-midi/>. Accessed 2026-11-30; verification: official page (Fetched the chapter page (first ~100k of ~158k characters, covering 10.1, 10.4.2, 10.5.5-10.5.9 and 10.8-10.8.3); the remainder (later sections) was not read.).

- Claim (10.8 Multi-Clip Editing; 10.8.1 Focus Mode; 10.8.2/10.8.3 Session and Arrangement View; 10.4.2 Previewing Notes): Selecting several MIDI clips shows their notes together in one note editor with one coloured loop bar per clip; clicking a clip's notes or loop bar makes it the clip being edited. With Focus Mode on (button or N key, hold N to toggle for one edit) only the active clip is editable and other clips' notes are drawn grey; with it off all shown clips are editable in their own colours. Up to eight clips can be shown. A Preview switch plays a note's pitch when it is clicked, added or moved.
- Method: Vendor reference documentation of intended behaviour; no usability evidence.
- Limitations / opposing findings: Describes one product's intent, not effectiveness; the eight-clip limit is a product choice; the last part of the page and undo behaviour were not read.
- Provenance / licence: Ableton manual cited and paraphrased; no screenshots, icons, text or code copied.
- Decision (design hypothesis): Adopt an explicit two-state edit scope (active track only by default; explicit multitrack edit) with a temporary hold-to-toggle modifier, coloured active layer and greyed context layers, for MG-412..MG-414.
- Alternatives: Always-editable layered view without a focus concept (Bitwig layered editing with locks); per-layer lock toggles only.
- Test: Active-track vs explicit multi-edit hit-testing tests in MG-413/MG-414; MG-306 checker verifies the convention table cites S320.
- Informs: MG-306

**S321** Steinberg Media Technologies GmbH (2026 (Cubase Pro 16.0 documentation; no page date shown)). *Cubase Pro 16 Operation Manual: Handling Several MIDI Parts (Multiple Part Controls)*. steinberg.help Cubase Pro 16.0 documentation. No DOI; <https://www.steinberg.help/r/cubase-pro/16.0/en/cubase_nuendo/topics/midi_editors/midi_editors_parts_handling_c.html>. Accessed 2026-11-30; verification: official page (Fetched the page at several offsets (navigation-heavy, ~448k characters); the Multiple Part Controls text (Show Part Borders, Part Editing Mode, Activate Part for Editing) was read; one block (200k-300k) was not read, and the read text did not itself show the article title.).

- Claim (Multiple Part Controls: Show Part Borders; Part Editing Mode; Activate Part for Editing): With several parts open in a MIDI editor one part is the active part. Showing part borders outlines the active part with its name and greys the others; the editing mode limits edits to the active part or to all parts on the active track; a pop-up lists the opened parts grouped by track in timeline order, with search, and choosing one makes it active. Edits to a shared copy change every copy.
- Method: Vendor reference documentation of intended behaviour; no usability evidence.
- Limitations / opposing findings: Menu names differ between Cubase versions; not every block of the page was read; a third-party forum report suggests clicking a note in another part can change the active part, which the manual does not settle.
- Provenance / licence: Steinberg manual cited and paraphrased; nothing copied.
- Decision (design hypothesis): Expose the active track explicitly (header, outline and a searchable track chooser) and make the edit scope a visible, named setting rather than an implicit side effect of clicking.
- Alternatives: Click-to-activate only (risk of accidental scope changes); a track list without search.
- Test: MG-413 test: clicking a ghost note does not change the active track unless the documented activation gesture is used; MG-306 checker verifies S321 in the convention table.
- Informs: MG-306

**S322** Apple Inc. (2026 (living guide; version selector shows Logic Pro for Mac 13.0 as current)). *Logic Pro User Guide for Mac: Use project alternatives and backups*. Apple Support, Logic Pro User Guide. No DOI; <https://support.apple.com/guide/logicpro/use-project-alternatives-and-backups-lgcpa158ef77/mac>. Accessed 2026-11-30; verification: official page (Read by the lead in a real browser on 2026-11-30 (read-only); final URL after redirect as recorded; page title 'Use project alternatives and backups in Logic Pro for Mac', Logic Pro for Mac 13.0. Earlier automated fetches (en, en-gb, en-lamr 10.7, and two MG-316 retries) returned navigation only; the content below rests on the lead's browser reading, not on an automated fetch.).

- Claim (Article 'Use project alternatives and backups' (lgcpa158ef77), Logic Pro for Mac 13.0): Project alternatives are named snapshots of a project in different states (for example different cuts or mixes) saved inside the project and sharing its assets, listed under File > Project Alternatives; the main alternative cannot be removed; switching alternatives with unsaved changes prompts to save first. Each save keeps a backup of the current alternative, up to ten per alternative, listed newest first under File > Revert to, and reverting asks for confirmation.
- Method: Vendor documentation read in a browser by the lead; paraphrased.
- Limitations / opposing findings: Vendor documentation of intended behaviour, not usability evidence; single read by the lead in a browser (automated fetches could not render the body); Logic Pro 13.0 only; describes project-level versions, not note-editor conventions; the backup count is Logic's own policy, not a requirement.
- Provenance / licence: Apple documentation cited and paraphrased; nothing copied.
- Decision (design hypothesis): Named alternatives share the project's content store; bounded per-branch automatic backups are listed newest first; restore/revert asks for confirmation and creates a new revision; the main line can never be removed (MG-377..MG-391).
- Alternatives: Unbounded backups (storage growth); destructive revert without confirmation; deletable main line.
- Test: MG-380/MG-386/MG-389 tests: named versions share blobs; automatic backups are bounded and listed newest first; restore asks for confirmation and creates a new revision; deleting the main branch is refused.
- Informs: MG-306, MG-442

**S323** Bitwig GmbH (2026 (latest guide; images tagged v2.4)). *Bitwig Studio User Guide, chapter 11 Working with Note Events: Layered Editing Mode*. Bitwig Studio User Guide (online, latest). No DOI; <https://www.bitwig.com/userguide/latest/working_with_note_events/>. Accessed 2026-11-30; verification: official page (Fetched the chapter page and read the Layered Editing Mode subsection; also fetched the Edit View page, which mentions layered editing only in passing.).

- Claim (Chapter 11, Detail Editor Panel, Layered Editing Mode): After choosing clip or track mode, layered editing shows several clips or tracks together. Each layer has a header with colour stripe, a target button for where new or pasted notes go, a name, a visibility toggle and a lock. All unlocked visible layers are editable together and snapping works across layers; locked layers stay visible but heavily dimmed and cannot be selected or changed.
- Method: Vendor reference documentation; no usability evidence.
- Limitations / opposing findings: Guide predates Bitwig 6.0 (whose release notes describe a changed workflow, S324); behaviour is intent, not effectiveness.
- Provenance / licence: Bitwig documentation cited and paraphrased; no icons or text copied.
- Decision (design hypothesis): Separate four per-track states that DAWs combine differently: visible, target (receives new notes), editable and locked; locks use dimming plus a lock icon, not colour alone.
- Alternatives: Single active-track concept without a separate insertion target (Ableton/Cubase).
- Test: MG-409/MG-412 tests: a locked visible layer is drawn and hit-tests as non-editable; new notes go only to the target track.
- Informs: MG-306

**S324** Bitwig GmbH (2026 (released 2026-03-11)). *Bitwig Studio 6.0 Release Notes (Detail Editor layered editing and editor history)*. Bitwig release notes (downloads.bitwig.com). No DOI; <https://downloads.bitwig.com/6.0/Release-Notes-6.0.html>. Accessed 2026-11-30; verification: official page (Fetched the 6.0 release-notes page and read the Detail Editor sections.).

- Claim (Release notes 6.0: Detail Editor, layer headers, Edit only selected layers, Layer List, editor history): Selecting several clips or tracks loads them all into the Detail Editor with headers across the top; one target layer receives new notes and is backed in its clip colour while other headers are dimmed; clicking a dimmed header or editing notes in another clip changes the target; a filter toggles editing of selected layers only and shows a layer list. The editor keeps its last ten states with back/forward navigation, each selection or context change being a step.
- Method: Vendor release notes; brief feature descriptions, no usability evidence.
- Limitations / opposing findings: Release notes are terse; keyboard navigation between layers was not described on the page.
- Provenance / licence: Bitwig release notes cited and paraphrased; nothing copied.
- Decision (design hypothesis): Keep view navigation history (which tracks/region were shown) separate from score undo history, and make the active layer visually backed plus labelled.
- Alternatives: Merge view changes into the score undo stack (pollutes undo with non-edits).
- Test: MG-404/MG-413 tests: switching the active track does not create a score revision; undo after a view change undoes the last edit only.
- Informs: MG-306

**S325** Image-Line Software (2026 (online manual; no version stated)). *FL Studio Online Manual: Piano roll (ghost notes, ghost channels, editable ghosts)*. FL Studio Online Manual. No DOI; <https://www.image-line.com/fl-studio-learning/fl-studio-online-manual/html/pianoroll.htm>. Accessed 2026-11-30; verification: official page (Fetched the Piano roll manual page and read the ghost-note and ghost-channel passages and related menu options.).

- Claim (Piano roll: Ghost notes / Ghost channels; options menu (Editable ghosts, ghost selector)): Ghost notes show other channels' notes in the piano roll as an editing reference: notes from other channels in the same pattern are drawn solid, notes from overlapping patterns are drawn as outlines at the correct timing. Double-right-clicking a solid ghost note switches to its channel; an option makes ghost notes editable, and a selector chooses which channels are ghosted.
- Method: Vendor reference documentation; no usability evidence.
- Limitations / opposing findings: No version or date on the page; ghost distinction is by shape (solid vs outline), colour rules not stated.
- Provenance / licence: Image-Line manual cited and paraphrased; nothing copied.
- Decision (design hypothesis): Ghost layers are read-only by default with a per-track ghost selector; distinguish ghost categories by shape/outline as well as colour (noncolour cue).
- Alternatives: Editable ghosts by default (higher risk of accidental edits to context tracks).
- Test: MG-412 tests: ghost notes are not hit-testable unless explicit multitrack editing is on; ghost rendering includes a noncolour (outline) cue.
- Informs: MG-306

**S326** Cheng-Zhi Anna Huang; Hendrik Vincent Koops; Ed Newton-Rex; Monica Dinculescu; Carrie J. Cai (2020). *AI Song Contest: Human-AI Co-Creation in Songwriting*. Proceedings of the 21st International Society for Music Information Retrieval Conference (ISMIR 2020); arXiv 2010.05388. DOI 10.48550/arXiv.2010.05388; <https://arxiv.org/abs/2010.05388>. Accessed 2026-11-30; verification: full text (arXiv abstract page and the ar5iv HTML full text (method and findings sections); the Google Research publication page was used as a pointer only.).

- Claim (Abstract; survey and thematic-analysis method; findings on modular approach, generate-and-curate and steering): Teams in the 2020 AI Song Contest split songwriting into parts handled by separate models and recombined the outputs, generated large numbers of samples and curated most of them away, and edited what they kept; because steering the models was hard they relied on workarounds such as fine-tuning, priming and interpolation. The authors call for more decomposable, steerable, interpretable and adaptive tools.
- Method: Post-contest survey of participating teams with inductive thematic analysis of the responses.
- Sample: 13 teams, 61 participants (team size 2-15, median 4)
- Limitations / opposing findings: One contest with self-selected, mostly technically skilled teams; self-reported qualitative data; no measured outcomes; models of 2020.
- Provenance / licence: Paper cited and paraphrased; no text, figures or music copied.
- Decision (design hypothesis): Support per-track and per-section generation with recombination, bulk candidate generation with fast audition and ranking, and editing of candidates rather than accept/reject only.
- Alternatives: Whole-song one-shot generation (contradicted by the reported loss of control).
- Test: MG-457/MG-497/MG-500 tests: a candidate can be generated for one track and bar range, auditioned A/B and edited before acceptance.
- Informs: MG-307

**S327** Ryan Louie; Andy Coenen; Cheng Zhi Huang; Michael Terry; Carrie J. Cai (2020). *Novice-AI Music Co-Creation via AI-Steering Tools for Deep Generative Models*. Proceedings of the 2020 CHI Conference on Human Factors in Computing Systems (CHI 2020), ACM. DOI 10.1145/3313831.3376739; <https://doi.org/10.1145/3313831.3376739>. Accessed 2026-11-30; verification: abstract (Crossref bibliographic record and the OpenAlex abstract for the DOI; the author-hosted PDF could not be read as text and the ACM page was not fetched.).

- Claim (Abstract): A needfinding study found novices overwhelmed by the amount of generated music and frustrated by its non-determinism; a summative study of an interface with steering tools (restricting generation to chosen voices, example-based and semantic sliders, and multiple alternatives) reported higher trust, control, comprehension, sense of collaboration, self-efficacy and ownership.
- Method: Needfinding study followed by a summative user study comparing the steering interface with a baseline (details beyond the abstract unverified).
- Sample: Summative study N=21 (abstract); needfinding sample unverified
- Limitations / opposing findings: Abstract-level verification only: study conditions, needfinding sample and stated limitations unverified; novices only; one chorale-style model.
- Provenance / licence: Paper cited and paraphrased from its abstract; nothing copied.
- Decision (design hypothesis): Offer scoped generation (lock or select tracks, voices and bars), a small bounded set of alternatives side by side, and semantic adjustment controls rather than a single regenerate button.
- Alternatives: Unbounded regenerate loop without scoping (reported as overwhelming).
- Test: MG-457 test: candidate generation respects a selected track/bar scope and returns a bounded, reproducible (seeded) set of alternatives.
- Informs: MG-307

**S328** Minhyang (Mia) Suh; Emily Youngblom; Michael Terry; Carrie J. Cai (2021). *AI as Social Glue: Uncovering the Roles of Deep Generative AI during Social Music Composition*. Proceedings of the 2021 CHI Conference on Human Factors in Computing Systems (CHI 2021), ACM. DOI 10.1145/3411764.3445219; <https://doi.org/10.1145/3411764.3445219>. Accessed 2026-11-30; verification: abstract (Crossref bibliographic record and the OpenAlex abstract for the DOI; the Google Research page returned 404.).

- Claim (Abstract): In pairs composing together, generative AI took on social roles: it helped establish common ground early, acted as a psychological safety net that encouraged creative risk-taking, helped groups progress past stalls and shifted collaborators' roles; the authors note AI could enrich, impede or alter social creativity.
- Method: Qualitative lab study of pairs composing a short musical phrase with and without AI.
- Sample: 30 participants in 15 pairs (abstract)
- Limitations / opposing findings: Abstract-level verification; pairs only, short phrase task, lab setting; participant backgrounds and stated limitations unverified.
- Provenance / licence: Paper cited and paraphrased from its abstract; nothing copied.
- Decision (design hypothesis): Treat AI output as a cheap, discardable starting point: non-destructive draft branches, retained rejected candidates and approval before any change to accepted music.
- Alternatives: Direct application of AI output to the score (removes the safety-net quality).
- Test: MG-509/MG-369 tests: rejected candidates remain retrievable and autonomous output stays on a draft branch until promoted.
- Informs: MG-307

**S329** Emma Frid; Celso Gomes; Zeyu Jin (2020). *Music Creation by Example*. Proceedings of the 2020 CHI Conference on Human Factors in Computing Systems (CHI 2020), ACM. DOI 10.1145/3313831.3376514; <https://doi.org/10.1145/3313831.3376514>. Accessed 2026-11-30; verification: abstract (Crossref bibliographic record and the OpenAlex abstract for the DOI.).

- Claim (Abstract): An interface lets video creators supply an example song and then interactively regenerate and mix AI-generated background music; studies across the iterative design process indicated the by-example approach suited creators lacking audio-editing skills and yielded insights on designing and evaluating mixed-initiative creative interfaces.
- Method: Iterative design with user studies at several stages (study types per stage unverified).
- Sample: 104 video creators across the studies (abstract)
- Limitations / opposing findings: Abstract-level verification; target users are video creators needing background music, not composers; per-study breakdown unverified.
- Provenance / licence: Paper cited and paraphrased from its abstract; nothing copied.
- Decision (design hypothesis): Allow conditioning on the user's own reference material (their MIDI or a section of the current song) and partial, component-wise regeneration; never imitate named artists or copied songs.
- Alternatives: Text-only prompting (harder to express musical intent precisely).
- Test: MG-453 test: a region instruction can reference an existing section of the song as the example; MG-307 checker keeps the artist-imitation non-goal.
- Informs: MG-307

**S330** Michele Newman; Lidia J. Morris; Jin Ha Lee (2023). *Human-AI Music Creation: Understanding the Perceptions and Experiences of Music Creators for Ethical and Productive Collaboration*. Proceedings of the 24th International Society for Music Information Retrieval Conference (ISMIR 2023), pp. 80-88. DOI 10.5281/zenodo.10265227; <https://zenodo.org/records/10265227>. Accessed 2026-11-30; verification: abstract (Zenodo record (abstract and metadata) and the ISMIR 2023 programme page; the PDF could not be read as text.).

- Claim (Abstract): Music creators' reactions to AI music tools are polarized; from case studies analysed thematically the authors identify opportunities and challenges from creators' perspective and argue for a middle path of productive and ethical human-AI collaboration, drawing design implications.
- Method: Exploratory multiple case studies of music creators with thematic analysis (interview basis indicated by search snippets, unverified).
- Sample: Not stated in the verified abstract (snippets suggest six case studies; unverified)
- Limitations / opposing findings: Abstract-level verification; number of cases and roles seen only in search snippets (unverified); small qualitative sample; self-report.
- Provenance / licence: Paper cited and paraphrased from its abstract; nothing copied.
- Decision (design hypothesis): Let the musician choose which subtasks and roles to delegate (per role and per task), and make AI provenance visible on every contribution.
- Alternatives: Fixed automation level for all users.
- Test: MG-479/MG-471 tests: per-role delegation settings persist and every note change carries a provenance badge (role/provider or manual).
- Informs: MG-307

**S331** Renaud Bougueng Tchemeube; Jeffrey Ens; Cale Plut; Philippe Pasquier; Maryam Safi; Yvan Grabit; Jean-Baptiste Rolland (2023). *Evaluating Human-AI Interaction via Usability, User Experience and Acceptance Measures for MMM-C: A Creative AI System for Music Composition*. Proceedings of the Thirty-Second International Joint Conference on Artificial Intelligence (IJCAI-23), AI and Arts track, pp. 5769-5778. DOI 10.24963/ijcai.2023/640; <https://www.ijcai.org/proceedings/2023/640>. Accessed 2026-11-30; verification: full text (IJCAI proceedings page (venue, DOI) and the arXiv HTML full text (arXiv 2504.14071, posted 2025).).

- Claim (Sec. 4 Methodology; Sec. 5 Study; Sec. 6 Results; Secs. 7-8 Discussion and Conclusion): Composers using a generative plugin with a single temperature-like control inside a DAW rated usability as acceptable but ease of control low while wanting much more control; enjoyment scored highest and expressiveness lowest on an adapted creativity-support measure; repeated regeneration, non-determinism and surprise were recurring themes, and participants felt they kept authorship.
- Method: Mixed-methods field study over 4-5 weeks with standardized questionnaires (SUS, adapted CSI, TAM) plus controllability and open-ended experience questions.
- Sample: 18 composers who completed at least one task (8 hobbyist and 10 professional expert composers); CSI completed by 13
- Limitations / opposing findings: Deliberately minimal one-parameter interface; one recruitment pool (vendor beta testers); modified CSI with fewer respondents; acceptance results inconclusive; one DAW.
- Provenance / licence: Paper cited and paraphrased; no text, figures or data copied.
- Decision (design hypothesis): Expose musically meaningful constraints (range, density, rhythm, harmony, tracks, bars) instead of a single creativity knob; make regeneration cheap with a persistent candidate history.
- Alternatives: Single temperature/creativity control (reported insufficient for expert control).
- Test: MG-457/MG-363 tests: constraint fields are passed to the task and recorded with each candidate; candidate history survives restart.
- Informs: MG-307

**S332** Ryan Louie; Jesse Engel; Cheng-Zhi Anna Huang (2022). *Expressive Communication: Evaluating Developments in Generative Models and Steering Interfaces for Music Creation*. Proceedings of the 27th International Conference on Intelligent User Interfaces (IUI 2022), ACM, pp. 405-417. DOI 10.1145/3490099.3511159; <https://arxiv.org/abs/2111.14951>. Accessed 2026-11-30; verification: full text (Crossref record for the IUI DOI; arXiv abstract and ar5iv HTML full text of the preprint (titled 'Expressive Communication: A Common Framework for Evaluating Developments in Generative Models and Steering Interfaces'); the published IUI text was not read and may differ slightly.).

- Claim (Abstract; Sec. 4 systems; Sec. 5 composer and listener studies; Secs. 6-7 results): Comparing a pick-from-random-samples baseline with a chunk-wise steering interface on the same model, composers reported significantly more ownership, control and efficacy with steering, and listeners judged steered pieces better at conveying the intended imagery; a stronger model was preferred by listeners independently, so model and interface improvements helped in complementary ways.
- Method: Within-subjects counterbalanced composer study with think-aloud, questionnaires and interviews, plus a crowdsourced pairwise listener study.
- Sample: 26 composers (12 women, 14 men, ages 24-60); 20 crowd listeners rating 51 pairs
- Limitations / opposing findings: Composers were largely non-musicians; short solo piano pieces; picture-card goals; preprint numbers may differ from the published version.
- Provenance / licence: Paper cited and paraphrased; nothing copied.
- Decision (design hypothesis): Support incremental, section-by-section generation with choice and continuation, and evaluate candidates with blind A/B audition kept separate from symbolic metrics.
- Alternatives: Only improving the generator or provider model (study shows interface steering adds independent value).
- Test: MG-500 test: A/B audition can hide candidate identity until the choice is recorded; MG-375 section-wise workflow test.
- Informs: MG-307

**S335** W3C Accessibility Guidelines Working Group (2024). *Web Content Accessibility Guidelines (WCAG) 2.2, W3C Recommendation 12 December 2024*. W3C Recommendation (https://www.w3.org/TR/2024/REC-WCAG22-20241212/). No DOI; <https://www.w3.org/TR/WCAG22/>. Accessed 2026-11-30; verification: full text (Fetched the Recommendation and read the success criteria listed in the locator and the glossary entries for relative luminance, contrast ratio, large-scale text and focus indicator.).

- Claim (SC 1.1.1, 1.3.1, 1.4.1, 1.4.3, 1.4.4, 1.4.6, 1.4.11, 2.1.1, 2.1.2, 2.1.4, 2.2.2, 2.3.3, 2.4.3, 2.4.7, 2.4.11, 2.4.13, 2.5.7, 2.5.8, 3.2.1, 3.3.1, 3.3.4, 4.1.2, 4.1.3; glossary: relative luminance, contrast ratio, large-scale text): WCAG 2.2 sets testable criteria including: colour not the only means of conveying information (1.4.1); text contrast at least 4.5:1, 3:1 for large text (1.4.3), 7:1 and 4.5:1 enhanced (1.4.6); 3:1 for UI component and graphic boundaries and states (1.4.11); all functionality operable by keyboard without traps (2.1.1, 2.1.2); visible, unobscured focus (2.4.7, 2.4.11); single-pointer alternatives to dragging (2.5.7); 24 by 24 px minimum targets with exceptions (2.5.8); programmatic name, role, value and status messages (4.1.2, 4.1.3). Contrast ratio is (L1+0.05)/(L2+0.05) with relative luminance from linearized sRGB using 0.2126, 0.7152, 0.0722 and a 0.04045 threshold.
- Method: Normative W3C technical standard developed through the W3C process; not an empirical study.
- Limitations / opposing findings: Normative for web content; desktop software applicability is via WCAG2ICT interpretation (S336); CSS pixels need a platform-unit mapping; passing criteria does not establish usability for any person.
- Provenance / licence: W3C document cited and paraphrased; criterion numbers and names only; W3C Document License not needed because nothing is copied.
- Decision (design hypothesis): Use WCAG 2.2 AA thresholds as MidiGenesis desktop design targets (not a conformance claim) with contrast computed by the documented formula on the actual theme palettes.
- Alternatives: EN 301 549 software clauses (they reference WCAG via WCAG2ICT); platform-only guidance without numeric thresholds.
- Test: MG-308 checker recomputes every contrast ratio in the note from hex colours with the WCAG formula; MG-533 owns runtime contrast validation of theme tokens.
- Informs: MG-308

**S336** W3C Accessibility Guidelines Working Group (editors Mary Jo Mueller, Phil Day, Daniel Montalvo) (2025). *Guidance on Applying WCAG 2 to Non-Web Information and Communications Technologies (WCAG2ICT), W3C Group Note 11 December 2025*. W3C Group Note (https://www.w3.org/TR/2025/NOTE-wcag2ict-22-20251211/). No DOI; <https://www.w3.org/TR/wcag2ict-22/>. Accessed 2026-11-30; verification: official page (Fetched the Group Note and read most of it (about 300k of 330k characters), including the interpretations of 1.3.1, 1.4.4, 1.4.11, 2.1.1, 2.4.7, 2.4.11, 2.5.8, 4.1.2, 4.1.3 and the definition mapping for CSS pixel; the text for 1.4.3 and 2.4.13 was not read.).

- Claim (Key terms (web page as software program; CSS pixel); SC interpretations 1.3.1, 1.4.4, 1.4.11, 2.1.1, 2.4.7, 2.4.11, 2.5.8, 4.1.2, 4.1.3; Appendix A closed functionality): For non-web software, WCAG's 'web page' is read as a software program; programmatic determination of structure, name, role and value is achieved through platform accessibility services, so custom components must expose name, role, settable states, values, change notifications and actions there; status messages must be exposed without moving focus; keyboard operability refers to the platform's keyboard interface; software may rely on platform text scaling; CSS pixel maps to the platform's density-independent unit.
- Method: Informative W3C Group Note interpreting WCAG for non-web ICT; not normative.
- Limitations / opposing findings: Informative only; wording for 1.4.3 and 2.4.13 not read in this pass (presumed direct application, unverified); regulatory exclusions differ by jurisdiction.
- Provenance / licence: W3C document cited and paraphrased; nothing copied.
- Decision (design hypothesis): Map each WCAG target to Qt Widgets via platform accessibility (UI Automation) and Windows density-independent pixels: 24 px targets at 100% scaling scale with DPI.
- Alternatives: Apply WCAG literally to the desktop app (CSS and web page terms do not map).
- Test: Checklist items for 4.1.2/4.1.3 require Accessibility Insights or UIA tree inspection (manual) and Qt accessibility unit tests (automated).
- Informs: MG-308, MG-531

**S337** The Qt Company (2026 (Qt 6.12 documentation)). *Qt 6 documentation: Accessibility for QWidget Applications*. doc.qt.io Qt 6. No DOI; <https://doc.qt.io/qt-6/accessible-qwidget.html>. Accessed 2026-11-30; verification: official page (Fetched the page (Qt 6.12 documentation) and read the sections on QAccessibleInterface, convenience classes, roles/states/text, events, child elements, actions and plugins/factories.).

- Claim (Sections: Accessibility in Qt Widgets; QAccessibleInterface; Using QAccessibleWidget/QAccessibleObject; Updating accessibility; Implementing accessibility for custom widgets; QAccessibleActionInterface; installFactory): Qt describes UI elements to assistive technology through a tree of QAccessibleInterface objects with role, state, relations and text per kind (name, value, description). After a state or value change the widget must send an accessibility event (QAccessible::updateAccessibility) after the change. Parts of a widget without their own QObject must be exposed as child elements with rectangle, role, state and text; custom widgets need their own interface, provided by a plugin or an installed factory, and actions should use standard non-localized names.
- Method: Vendor API documentation.
- Limitations / opposing findings: Documentation of Qt 6.12 while MidiGenesis baselines Qt 6.5+ (API present since Qt 5; re-check per version); accessible name/description setters are documented on the QWidget class page, not here.
- Provenance / licence: Qt documentation cited and paraphrased (GFDL docs not copied).
- Decision (design hypothesis): Implement a QAccessibleInterface for the piano roll exposing notes and keys as child elements (role, name like 'C4, bar 3 beat 1, velocity 96, track Bass, locked'), plus an accessible equivalent note list; emit value/selection events after each committed edit.
- Alternatives: Rely only on a separate list view of notes (equivalent but loses spatial context); per-note QWidget children (rejected by the AutoCreator for performance).
- Test: MG-530 test: QAccessible::queryAccessibleInterface on the roll returns child count equal to visible notes and a name containing pitch, position, velocity and lock state; events fire after edits.
- Informs: MG-308, MG-492

**S338** The Qt Company (2026 (Qt 6.12 documentation)). *Qt 6 documentation: Accessibility (overview)*. doc.qt.io Qt 6. No DOI; <https://doc.qt.io/qt-6/accessible.html>. Accessed 2026-11-30; verification: official page (Fetched the overview page and read its sections on system settings, keyboard navigation and assistive technology support.).

- Claim (Overview sections: system palette and fonts; keyboard focus, navigation and shortcuts; do not rely on colour or sound alone; platform accessibility APIs): Qt widgets follow the system palette and fonts by default, support keyboard focus, navigation and shortcuts, and expose semantic structure through each platform's accessibility API; applications should not rely on colour alone or sound alone, and custom controls can expose additional information.
- Method: Vendor documentation.
- Limitations / opposing findings: The page does not name the Windows backend; that Qt uses UI Automation on Windows is known from Qt source and change logs (secondary, unverified on doc.qt.io).
- Provenance / licence: Qt documentation cited and paraphrased.
- Decision (design hypothesis): Prefer standard Qt widgets for every control except the canvas widgets; do not override the system palette in high-contrast mode; pair every colour cue with a shape, text or pattern.
- Alternatives: Custom-styled controls throughout (loses platform accessibility and system colours).
- Test: MG-532 test enumerates colour-coded states and asserts each has a noncolour cue; MG-541 gate.
- Informs: MG-308

**S339** The Qt Company (2026 (Qt 6.12 documentation)). *Qt 6 documentation: QStyleHints (colorScheme, accessibility) and QAccessibilityHints (contrastPreference, motionPreference)*. doc.qt.io Qt 6. No DOI; <https://doc.qt.io/qt-6/qaccessibilityhints.html>. Accessed 2026-11-30; verification: official page (Fetched the QStyleHints (https://doc.qt.io/qt-6/qstylehints.html) and QAccessibilityHints class pages and read the colorScheme, accessibility, contrastPreference and motionPreference entries with their 'since' versions.).

- Claim (QStyleHints::colorScheme (since 6.5), setColorScheme (6.8), accessibility() (6.10); QAccessibilityHints::contrastPreference (6.10), motionPreference (6.12)): Qt reports the system light/dark scheme from 6.5 and, from 6.10, an accessibility-hints object exposing the system contrast preference (with change signal) and, from 6.12, a motion preference; on scheme changes Qt re-reads the system palette and custom-painted widgets should react to palette change events.
- Method: Vendor API documentation.
- Limitations / opposing findings: contrastPreference and motionPreference need Qt 6.10/6.12, newer than the 6.5 baseline; enum values not verified; on older Qt the Win32 high-contrast flag (S342) is the fallback.
- Provenance / licence: Qt documentation cited and paraphrased.
- Decision (design hypothesis): Detect high contrast via QAccessibilityHints when built with Qt >= 6.10, else via SPI_GETHIGHCONTRAST; detect reduced motion via motionPreference on >= 6.12, else keep the existing user toggle (actionReducedMotion).
- Alternatives: Only a manual theme switch (ignores the system setting).
- Test: MG-536/MG-533 tests: simulated contrast/motion preference changes switch the palette and disable animations; version-gated compile test.
- Informs: MG-308

**S340** Microsoft (2025 (ms.date 2025-07-14)). *UI Automation Overview (Win32)*. Microsoft Learn, Windows Accessibility documentation. No DOI; <https://learn.microsoft.com/en-us/windows/win32/winauto/uiauto-uiautomationoverview>. Accessed 2026-11-30; verification: official page (Fetched the overview page and read the components, element tree, properties, control patterns and events sections.).

- Claim (UI Automation components; UI Automation tree (raw, control, content views); properties (Name, ControlType); control patterns; events): UI Automation gives assistive technology and test tools programmatic access to UI elements arranged in a tree rooted at the desktop; providers expose properties such as Name and ControlType and control patterns describing behaviour, and clients subscribe to events; the Inspect tool shows the tree views.
- Method: Vendor platform documentation.
- Limitations / opposing findings: Platform overview only; does not describe Qt's mapping; AutomationId wording not on this page.
- Provenance / licence: Microsoft documentation cited and paraphrased.
- Decision (design hypothesis): Verify MidiGenesis accessibility at the UIA level (Name and ControlType of every interactive element, piano roll children visible in the control view) rather than only at the Qt API level.
- Alternatives: Rely on Qt-level unit tests only (cannot prove what Narrator receives).
- Test: MG-540 manual review with Inspect or Accessibility Insights records UIA Name/ControlType for the checklist elements (owner/manual, labelled as such).
- Informs: MG-308

**S341** Microsoft (2026 (living support pages; undated)). *Complete guide to Narrator: Appendix B Narrator keyboard commands and touch gestures; Chapter 3 Using scan mode*. Microsoft Support. No DOI; <https://support.microsoft.com/en-us/help/22806>. Accessed 2026-11-30; verification: official page (Fetched Appendix B (help/22806), Chapter 2 Narrator basics (help/22808), Chapter 3 Using scan mode (help/22809) and the standard keyboard layout page.).

- Claim (Appendix B General commands; Chapter 3 scan mode; Standard keyboard layout): Narrator starts and stops with Windows logo key + Ctrl + Enter; the Narrator key is Caps Lock or Insert; scan mode toggles with Narrator + Space and moves with arrow keys; commands read the window title, the current item and repeat the last phrase; Ctrl stops reading.
- Method: Vendor end-user documentation.
- Limitations / opposing findings: Commands differ between standard and legacy layouts; pages undated; Narrator behaviour with a given Qt version is not documented here.
- Provenance / licence: Microsoft documentation cited and paraphrased.
- Decision (design hypothesis): Define a Narrator smoke script (start Narrator, Tab through the main window, read current item on the piano roll and note list, trigger a status message) as an optional owner/manual check.
- Alternatives: NVDA or JAWS screen readers (third-party; not required by the AutoCreator).
- Test: MG-540 manual Narrator review recorded as manual evidence only, never as automated pass.
- Informs: MG-308

**S342** Microsoft (2025 (ms.date 2025-07-14)). *High contrast parameter (SPI_GETHIGHCONTRAST)*. Microsoft Learn, Windows Accessibility documentation. No DOI; <https://learn.microsoft.com/en-us/windows/win32/winauto/high-contrast-parameter>. Accessed 2026-11-30; verification: official page (Fetched the page and read the guidance for applications.).

- Claim (High contrast parameter: detecting the mode and rendering guidance): Applications check SystemParametersInfo with SPI_GETHIGHCONTRAST at startup and on WM_SYSCOLORCHANGE; when the HCF_HIGHCONTRASTON flag is set they should map colours to system foreground/background pairs (window text on window, button text on button face), avoid images behind text and draw multicolour images in the text colours.
- Method: Vendor platform documentation.
- Limitations / opposing findings: Win32 guidance; Qt applications reach it through Qt's palette handling or a direct Win32 call (platform code outside mg_core).
- Provenance / licence: Microsoft documentation cited and paraphrased.
- Decision (design hypothesis): When Windows high contrast is on, use the system palette pairs instead of MidiGenesis theme colours and convey track identity by labels and patterns, since track colours collapse to system colours.
- Alternatives: Keep the app's own high-contrast theme regardless of the system theme (conflicts with the user's chosen system colours).
- Test: MG-533 test: with a simulated high-contrast flag the roll uses palette Window/WindowText/Highlight pairs; owner check in the four Windows contrast themes.
- Informs: MG-308

**S343** Microsoft (2026 (ms.date 2026-08-29)). *Contrast themes (Windows apps design guidance)*. Microsoft Learn, Windows apps design: accessibility. No DOI; <https://learn.microsoft.com/en-us/windows/apps/design/accessibility/high-contrast-themes>. Accessed 2026-11-30; verification: official page (Fetched the page and read the sections on built-in themes, system colour pairs and testing.).

- Claim (Contrast themes: built-in themes, system colour pairs, testing guidance): Windows contrast themes use a constrained palette with typically at least 7:1 contrast; there are four built-in themes (Aquatic, Desert, Dusk, Night sky), toggled with Left Alt + Left Shift + Print Screen; apps should use the system colour pairs (window/window text, highlight/highlight text, button face/button text, hotlight for links, gray text for disabled) and never mix incompatible pairs or hard-code colours, and should test in all four themes.
- Method: Vendor design guidance.
- Limitations / opposing findings: Written for WinUI/Windows App SDK; Qt Widgets must apply it through the palette; detection API on this page is WinUI-specific.
- Provenance / licence: Microsoft documentation cited and paraphrased.
- Decision (design hypothesis): Add the four contrast themes to the owner/manual test matrix and forbid hard-coded colours in custom painting outside theme tokens.
- Alternatives: Test only the app's own dark/light/high-contrast themes (misses system themes).
- Test: MG-533 automated lint: no literal QColor in custom paint code outside the theme token file; manual check in four contrast themes.
- Informs: MG-308

**S344** Microsoft (2026 (undated page)). *Accessibility Insights for Windows: overview (Live Inspect, FastPass, Color Contrast Analyzer)*. accessibilityinsights.io documentation. No DOI; <https://accessibilityinsights.io/docs/windows/overview/>. Accessed 2026-11-30; verification: official page (Fetched the overview page and read the feature descriptions.).

- Claim (Overview: Live Inspect, FastPass, Color contrast analyzer, Event monitor): Accessibility Insights for Windows is built on UI Automation; Live Inspect shows UIA properties, patterns and the element tree; FastPass runs automated checks against more than 60 requirements plus a tab-stop test in a few minutes; it includes a colour contrast analyzer and an event monitor.
- Method: Vendor tool documentation.
- Limitations / opposing findings: Passing automated checks does not establish conformance or usability; tool is optional and user-installed (no automatic download by MidiGenesis).
- Provenance / licence: Microsoft documentation cited and paraphrased; tool not bundled.
- Decision (design hypothesis): Recommend FastPass and Live Inspect as the manual review instruments for MG-540, results recorded as manual evidence with tool version.
- Alternatives: Windows SDK Inspect only (no automated rule set).
- Test: MG-540 records FastPass output (manual run) separately from CTest results.
- Informs: MG-308


### Round 3 research review gate sources (MG-316) (14)

Added by the MG-316 research review: section-3 plan sources that were missing from the register, two further primary music co-creation studies and sources for decisions in plan sections 4-6. Each was read with a read-only page fetch on 2026-11-30; the decision map is in `docs/lab/engineering/rounds/round3/research/research-review.md` and is validated by `python -I scripts/research_review_check.py`.

**S450** The Qt Company (2026 (Qt 6.12.1 documentation)). *QPainter Class (Qt 6 documentation): Performance and paint devices*. doc.qt.io Qt 6. No DOI; <https://doc.qt.io/qt-6/qpainter.html>. Accessed 2026-11-30; verification: official page (Read-only fetch of the class page on 2026-11-30 (MG-316); read the Detailed Description subsections Drawing, Rendering Quality and Performance (first 100k characters of the page).).

- Claim (Detailed Description: 'Performance' (Raster and OpenGL 2.0 (ES) backends; list of reliably fast operations); paint devices QWidget (paintEvent only), QImage, QOpenGLWidget): QPainter paints on any QPaintDevice; on a QWidget only inside paintEvent. The raster engine is pure software and the default for QWidget and QPixmap, and is fastest with premultiplied ARGB32, RGB32 or RGB16 formats; painting on a QOpenGLWidget uses the OpenGL 2.0 (ES) backend for acceleration. Simple transforms, unscaled pixmap drawing, solid or simple gradient rectangle fills, rectangular clipping and Source/SourceOver composition are reliably fast; other operations should be benchmarked on the target platform.
- Method: Vendor API documentation.
- Limitations / opposing findings: Vendor guidance without measurements; 'reliably fast' is qualitative; the second part of the page (member documentation after 100k characters) was not read; says nothing about remote desktop.
- Provenance / licence: Qt documentation cited and paraphrased; nothing copied.
- Design hypothesis: A raster QPainter baseline that draws batched solid rectangles with rectangular clipping and cached grid pixmaps can meet the frame budget without GPU acceleration.
- Alternatives: GPU-first rendering (QOpenGLWidget or QRhiWidget) as the only path; per-note QGraphicsItem scene.
- Test: MG-407/MG-429/MG-544 benchmarks: raster backend p95 frame time on the 100k-note fixture recorded with hardware; only reliably fast operations used in the hot path.
- Decision: Baseline piano roll on QWidget plus QPainter raster with a shared scene; restrict the hot path to the documented fast operations and benchmark before adding acceleration.
- Informs: MG-316

**S451** The Qt Company (2026 (Qt 6.12 documentation)). *QOpenGLWidget Class (Qt 6 documentation)*. doc.qt.io Qt 6 (Qt OpenGL Widgets). No DOI; <https://doc.qt.io/qt-6/qopenglwidget.html>. Accessed 2026-11-30; verification: official page (Read-only fetch of the class page on 2026-11-30 (MG-316); read Painting Techniques, Threading, Resource Initialization and Cleanup, and Limitations and Other Considerations.).

- Claim (Sections 'Painting Techniques', 'Threading', 'Resource Initialization and Cleanup', 'Limitations and Other Considerations', 'Alternatives'): QOpenGLWidget renders into a framebuffer object and, once present, makes the top-level window composite through OpenGL; QPainter can be used in paintGL. Widgets under a transparent QOpenGLWidget do not show; reparenting to another window recreates the context so resources must be reinitialised; worker-thread rendering needs explicit context moves; QOpenGLWindow with createWindowContainer avoids the extra composition step and is faster, while QOpenGLWidget is described as the stable cross-platform solution.
- Method: Vendor API documentation.
- Limitations / opposing findings: No performance numbers; remote-session behaviour is described only for X11 colour depth, not Windows Remote Desktop; adding the widget can recreate the native window (Qt 6.4+), affecting the whole shell.
- Provenance / licence: Qt documentation cited and paraphrased; nothing copied.
- Design hypothesis: Optional acceleration via QOpenGLWidget is worthwhile only if measured faster than raster on the reference host, and the composition cost and context-loss handling are acceptable.
- Alternatives: QOpenGLWindow in a window container (faster but stacking limits); QRhiWidget (S453).
- Test: MG-429/MG-549 tests: accelerated backend behind a setting; context loss and reparenting re-initialise resources; benchmark compares raster vs accelerated on the same scene.
- Decision: Treat QOpenGLWidget as an optional, benchmarked backend sharing the same scene; never mandatory; detect failure and fall back to raster.
- Informs: MG-316

**S452** The Qt Company (2026 (Qt 6.12 documentation)). *2D Painting Example (Qt OpenGL, Qt 6 documentation)*. doc.qt.io Qt 6 examples. No DOI; <https://doc.qt.io/qt-6/qtopengl-2dpainting-example.html>. Accessed 2026-11-30; verification: official page (Read-only fetch of the example page on 2026-11-30 (MG-316); read the whole page.).

- Claim (Whole example: Helper class, Widget and GLWidget classes, Window class; closing remarks on driver support): One Helper class holds the painting code and is called from both a QWidget and a QOpenGLWidget so both render identical content; painting on the OpenGL widget is hardware accelerated only if the system's OpenGL driver supports it, quality and speed depend on driver multisampling support, and a driver may fall back to a software renderer.
- Method: Vendor example with narrative.
- Limitations / opposing findings: Toy animation at about 20 frames per second, not a benchmark; no statement about large scenes or remote desktop.
- Provenance / licence: Qt example cited and paraphrased; no example code copied.
- Design hypothesis: A single scene/paint routine shared by raster and GL widgets keeps both backends functionally identical, so the software path stays fully functional.
- Alternatives: Separate renderers per backend (risk of divergent behaviour).
- Test: MG-411/MG-549 test: the same fixture rendered through both backends produces equivalent hit-test results and the raster image matches a golden within tolerance.
- Decision: Share one scene and paint routine across backends; backend choice must not change editing behaviour.
- Informs: MG-316

**S453** The Qt Company (2026 (Qt 6.8.9 documentation; class since Qt 6.7)). *QRhiWidget Class (Qt 6.8 documentation)*. doc.qt.io Qt 6.8. No DOI; <https://doc.qt.io/qt-6.8/qrhiwidget.html>. Accessed 2026-11-30; verification: official page (Read-only fetch of the Qt 6.8 class page on 2026-11-30 (MG-316).).

- Claim (Header note (since Qt 6.7); Detailed Description (compatibility note on QRhi, QShader, QShaderDescription); enum Api; signal renderFailed()): QRhiWidget (since Qt 6.7) renders through QRhi with backends Null, OpenGL, Metal, Vulkan, Direct3D 11 and 12, defaulting to Direct3D 11 on Windows; QRhi classes carry no source or binary compatibility guarantee beyond the Qt version built against and require private Qt GUI headers; renderFailed() is emitted when no QRhi is available. No software fallback is described.
- Method: Vendor API documentation.
- Limitations / opposing findings: Requires Qt 6.7+ while the project baseline is Qt 6.5; private-API dependency; behaviour of the Null API and of remote sessions not documented on the page.
- Provenance / licence: Qt documentation cited and paraphrased; nothing copied.
- Design hypothesis: QRhiWidget is unsuitable as a mandated backend under the 6.5 baseline and private-API churn; research-only until an owner-approved Qt upgrade.
- Alternatives: Adopt now with a Qt upgrade (owner decision required).
- Test: MG-407 ADR records the supported Qt matrix; build check proves the piano roll compiles without QRhi headers.
- Decision: Do not mandate QRhiWidget; keep it as a documented future option in the render ADR.
- Informs: MG-316

**S454** Microsoft (2025 (ms.date 2025-11-13)). *CryptProtectData function (dpapi.h)*. Microsoft Learn, Win32 API reference. No DOI; <https://learn.microsoft.com/en-us/windows/win32/api/dpapi/nf-dpapi-cryptprotectdata>. Accessed 2026-11-30; verification: official page (Read-only fetch of the reference page on 2026-11-30 (MG-316); read Parameters, Remarks and Requirements.).

- Claim (Summary; Parameters (pOptionalEntropy, pPromptStruct deprecation note, dwFlags table); Remarks): CryptProtectData encrypts a blob so that typically only a user with the same logon credentials can decrypt it, usually only on the same computer (roaming profiles are an exception); CRYPTPROTECT_LOCAL_MACHINE lets any user of the machine decrypt; optional entropy must be supplied again to decrypt; a MAC guards against tampering; the prompt-structure flow is deprecated with removal announced for April 2027; output must be freed with LocalFree.
- Method: Vendor API documentation.
- Limitations / opposing findings: Does not describe key backup, password reset or domain recovery consequences; protection is only as strong as the Windows account; not a format for portable archives.
- Provenance / licence: Microsoft documentation cited and paraphrased; no code copied.
- Design hypothesis: Optional transcripts encrypted with user-scope DPAPI (no LOCAL_MACHINE flag, no prompt struct) cannot be read by another account and must be excluded from portable archives.
- Alternatives: Machine scope (any local user can decrypt); application-managed keys (key storage problem); plaintext (forbidden by plan).
- Test: MG-491/MG-355 tests: decrypt fails under a different user context or with altered entropy; tampered ciphertext is rejected; archive export excludes transcripts by default.
- Decision: Use user-scope CryptProtectData without prompt flow for optional transcripts; disclose non-portability; no plaintext fallback.
- Informs: MG-316, MG-491, MG-492, MG-355

**S456** Francesca Ronchini; Luca Comanducci; Simone Marcucci; Fabio Antonacci (2025). *AI-Assisted Music Production: A User Study on Text-to-Music Models*. Proceedings of the 17th International Symposium on Computer Music Multidisciplinary Research (CMMR 2025); arXiv 2509.23364. DOI 10.48550/arXiv.2509.23364; <https://arxiv.org/abs/2509.23364>. Accessed 2026-11-30; verification: full text (Read-only fetch of the arXiv HTML full text (v1) on 2026-11-30 (MG-316); sections 3-6 read.).

- Claim (Sec. 3 (participants, setting, tasks); Sec. 4.2-4.3 (questionnaire results and themes: need for greater control, lack of editability, partial usability, ethical considerations); Sec. 5-6): Seventeen producers made excerpts with a text-to-music model plus source separation in one-hour sessions; they found the loops inspiring for ideation but wanted control over tempo, key, beat alignment and loop length, iterative partial re-generation, piano-roll-style editing and DAW integration, and raised copyright, compensation and homogenisation concerns.
- Method: Single-session user study with pre/post questionnaires (descriptive statistics) and semi-structured interviews with inductive thematic analysis.
- Sample: 17 music producers (Sec. 3)
- Limitations / opposing findings: Audio text-to-music, not symbolic MIDI composition; one-hour sessions; mixed in-person and remote setups; no dedicated limitations section; participant counts in the paper are internally inconsistent; preprint numbers may differ from the proceedings.
- Provenance / licence: Paper cited and paraphrased; no text, figures or audio copied.
- Design hypothesis: Musicians need editable symbolic output with partial re-generation inside the existing editor rather than whole-take regeneration.
- Alternatives: Whole-piece regenerate-only workflows.
- Test: MG-453/MG-456 tests: region-scoped regeneration leaves notes outside the region and locked tracks unchanged; candidates are editable in the piano roll before approval.
- Decision: Region-scoped regeneration and direct editing of candidates; keep musical constraints (tempo, key, meter, length) explicit inputs.
- Informs: MG-316

**S457** Stephen James Krol; Maria Teresa Llano; Jon McCormack (2025). *Supporting Creative Ownership through Deep Learning-Based Music Variation*. arXiv preprint 2509.25834 (cs.HC). DOI 10.48550/arXiv.2509.25834; <https://arxiv.org/abs/2509.25834>. Accessed 2026-11-30; verification: full text (Read-only fetch of the arXiv HTML full text (v1) on 2026-11-30 (MG-316); method, findings (4.1-4.4), discussion and limitations read. The PDF rendering could not be read as text and was not used.).

- Claim (Sec. 2 (Rhapsody Refiner); Sec. 3 (method, Table 1); Sec. 4.1-4.4 (themes); Sec. 5.1-5.3 (discussion); Sec. 6 (limitations)): Eight practising musicians used a MIDI variation tool for four weeks in their own environments; they valued fragments rather than whole outputs, felt in control because the system depended on their input, mostly claimed full or near-full ownership, and wanted to supply the initial idea themselves; the authors argue ownership-supporting tools should require user effort and support rather than lead.
- Method: Four-week ecological evaluation with composition journals, system logs and semi-structured interviews; inductive thematic analysis by two independent coders.
- Sample: 8 practising musicians (Sec. 3, Table 1)
- Limitations / opposing findings: n = 8 from the authors' networks; unpublished preprint; tool not a DAW plugin; no comparison condition; authors note imperfect outputs may disadvantage novices.
- Provenance / licence: Paper cited and paraphrased; no text, figures or music copied.
- Design hypothesis: Letting the musician seed the material and harvest fragments of candidates (selective acceptance) supports ownership better than all-or-nothing acceptance of AI output.
- Alternatives: Accept/reject whole candidates only; AI-initiated full songs as default.
- Test: MG-508 test: a subset of notes or bars of a candidate can be accepted as one revision with provenance; MG-471 provenance badges distinguish user-seeded from AI material.
- Decision: Support selective (partial) acceptance and user-seeded generation; record provenance at note level.
- Informs: MG-316

**S458** Microsoft (2018 (ms.date 2018-12-05; page updated 2024)). *CredWriteW function (wincred.h)*. Microsoft Learn, Win32 API reference. No DOI; <https://learn.microsoft.com/en-us/windows/win32/api/wincred/nf-wincred-credwritew>. Accessed 2026-11-30; verification: official page (Read-only fetch of the reference page on 2026-11-30 (MG-316); read Parameters, Return value and Remarks.).

- Claim (Summary; Return value table (ERROR_NO_SUCH_LOGON_SESSION etc.); Remarks): CredWrite creates or replaces a credential in the current user's credential set, keyed by target name and type, associated with the logon session of the current token; network logon sessions have no credential set and fail with ERROR_NO_SUCH_LOGON_SESSION.
- Method: Vendor API documentation.
- Limitations / opposing findings: Persistence and blob-size limits are documented on the CREDENTIAL structure page, which was not read; says nothing about malware running as the same user.
- Provenance / licence: Microsoft documentation cited and paraphrased; nothing copied.
- Design hypothesis: Storing provider keys in Credential Manager keyed by an opaque profile ID keeps secrets out of the workspace database and exports.
- Alternatives: Plaintext key file (kept only as an explicitly warned legacy option); keys in the workspace database (forbidden).
- Test: MG-483/MG-576 tests: workspace and archive contain only profile IDs; a failed credential read surfaces a configuration issue instead of a fallback to another provider.
- Decision: Prefer Windows Credential Manager for provider secrets; workspaces store opaque provider profile IDs only.
- Informs: MG-316

**S459** SQLite Consortium / D. Richard Hipp (sqlite.org) (living page). *Atomic Commit In SQLite*. sqlite.org. No DOI; <https://www.sqlite.org/atomiccommit.html>. Accessed 2026-11-30; verification: official page (Read-only fetch of the page on 2026-11-30 (MG-316); sections 2, 3, 6.2, 9 and 10 read.).

- Claim (Sec. 2 Hardware Assumptions; Sec. 9 Things That Can Go Wrong (9.1 broken locking, 9.2 incomplete disk flushes, 9.5 deleting a hot journal); Sec. 10): SQLite's atomic commit assumes that a flush returns only after data is durable; on some Windows versions FlushFileBuffers can be disabled by registry settings and some disks report writes complete while still cached, in which case corruption after power loss is possible and SQLite cannot detect it; broken locking on network filesystems and deleting or moving a hot journal also defeat recovery.
- Method: Vendor design documentation.
- Limitations / opposing findings: Describes rollback-journal mode; WAL commit (S360) uses a different mechanism though the flush assumption still applies; no measurements.
- Provenance / licence: SQLite documentation is public domain (S364); paraphrased, nothing copied.
- Design hypothesis: Durability claims must be bounded by the storage stack: process-kill and simulated I/O-error tests can be passed, but power-cut durability depends on hardware honouring flushes and must be reported separately.
- Alternatives: Promise zero data loss (unsupported).
- Test: MG-351/MG-337 tests: process-kill matrix passes; power-loss results reported separately with the actual hardware; documentation contains no hardware-level zero-loss promise.
- Decision: Do not promise hardware-level zero loss; keep the WAL and journal files beside the database and warn against moving live files.
- Informs: MG-316, MG-352, MG-356

**S460** Model Context Protocol project (Anthropic and contributors) (2025 (protocol revision 2025-06-18)). *Model Context Protocol specification 2025-06-18: Transports*. modelcontextprotocol.io specification. No DOI; <https://modelcontextprotocol.io/specification/2025-06-18/basic/transports>. Accessed 2026-11-30; verification: official page (Read-only fetch of the specification page on 2026-11-30 (MG-316); read stdio and Streamable HTTP sections.).

- Claim (Sections 'stdio' and 'Streamable HTTP' (Security Warning)): With stdio the client launches the server as a subprocess and exchanges newline-delimited JSON-RPC over stdin/stdout, with stderr for logs; clients should support stdio whenever possible. Streamable HTTP servers must validate Origin to prevent DNS rebinding, should bind to localhost when local and should authenticate connections.
- Method: Protocol specification.
- Limitations / opposing findings: One protocol revision; newer revisions may differ; the transport says nothing about what an external MCP host does with the data it receives.
- Provenance / licence: Specification cited and paraphrased; nothing copied.
- Design hypothesis: Keeping MCP on local stdio with explicit capability grants avoids opening a network listener; data shared with an external host is governed by that host.
- Alternatives: HTTP MCP server (needs Origin validation, localhost binding and authentication).
- Test: MG-331 test: the MCP bridge starts only on stdio, rejects tool calls outside granted capabilities and arbitrary paths; no listening socket is opened.
- Decision: MCP remains local stdio with capability grants; warn that the external host's own terms govern shared data.
- Informs: MG-316

**S461** Element Labs (LM Studio) (living document (read 2026-11-30)). *LM Studio: OpenAI Compatibility Endpoints*. lmstudio.ai developer documentation. No DOI; <https://lmstudio.ai/docs/app/api/endpoints/openai>. Accessed 2026-11-30; verification: official page (Read-only fetch of the page on 2026-11-30 (MG-316).).

- Claim (Whole page: base URL example, supported endpoints list): LM Studio exposes OpenAI-compatible endpoints (models, responses, chat completions, completions, embeddings) at a base URL such as http://localhost:1234/v1, with the model field set to the LM Studio model identifier.
- Method: Vendor documentation.
- Limitations / opposing findings: Living page; no statement about where a loaded model or plug-in may send data; port is configurable so 1234 is only the example default.
- Provenance / licence: LM Studio documentation cited and paraphrased; nothing copied.
- Design hypothesis: A local Qwen profile can use the same OpenAI-compatible request shape through the shared guarded transport, restricted to a loopback endpoint by default.
- Alternatives: Custom native inference (out of scope per constitution).
- Test: MG-482/MG-493 tests: local profile accepts loopback URLs only unless explicitly approved; no remote fallback when the local server is down.
- Decision: Treat LM Studio as an approved local HTTP endpoint through the unified provider factory; loopback by default.
- Informs: MG-316

**S463** Jakob Nielsen (Nielsen Norman Group) (1993 (2014 update)). *Response Times: The 3 Important Limits*. nngroup.com article (excerpt from Usability Engineering, 1993). No DOI; <https://www.nngroup.com/articles/response-times-3-important-limits/>. Accessed 2026-11-30; verification: official page (Read-only fetch of the article on 2026-11-30 (MG-316).).

- Claim (Sections on the 0.1 s, 1 s and 10 s limits; progress-indicator advice; 2014 update): About 0.1 s feels instantaneous, about 1 s keeps the flow of thought, and about 10 s is the limit of attention; longer operations need percent-done or running progress shown in absolute terms (for example naming the item being processed) and a way to interrupt.
- Method: Expert synthesis of perception and HCI research (book excerpt).
- Limitations / opposing findings: Rule-of-thumb thresholds from 1968-1993 literature; not specific to music editing or audio latency; says nothing about frame rate.
- Provenance / licence: Article cited and paraphrased; nothing copied.
- Design hypothesis: Input feedback within 100 ms and progress shown as actual task states (not invented percentages) for long AI work fit these limits without fabricating ETAs.
- Alternatives: Estimated percent-complete bars for AI tasks (would require invented ETAs).
- Test: MG-545 latency test (<=100 ms input feedback on the reference host); MG-400/MG-469 tests: long tasks show counts and per-task state and offer cancel.
- Decision: 100 ms input feedback target; long AI work shows real task counts/states and cancel, never a fabricated ETA.
- Informs: MG-316

**S464** Anthropic (living document (read 2026-11-30)). *Handling stop reasons (Claude API documentation)*. platform.claude.com documentation. No DOI; <https://platform.claude.com/docs/en/build-with-claude/handling-stop-reasons>. Accessed 2026-11-30; verification: official page (Read-only fetch on 2026-11-30 (MG-316); stop_reason values and the max_tokens, refusal and context-window sections read (first 100k characters).).

- Claim (Sections 'Stop reason values', 'Handling max_tokens truncation' (incomplete tool_use blocks), 'Handling refusal', 'Handling model_context_window_exceeded'): Successful HTTP 200 responses carry a stop_reason; max_tokens and model_context_window_exceeded mean truncated output (a final tool_use block may be incomplete), refusal is returned as a 200 response, and errors are separate 4xx/5xx responses.
- Method: Vendor API documentation.
- Limitations / opposing findings: Claude-specific; local OpenAI-compatible servers use different finish reasons; page tail beyond 100k characters not read.
- Provenance / licence: Anthropic documentation cited and paraphrased; nothing copied.
- Design hypothesis: An HTTP 200 is not proof of a complete musical result: truncation and refusal must be detected before a candidate is validated and committed.
- Alternatives: Treat any 200 as success (would store truncated patches).
- Test: MG-362 tests: responses with max_tokens, context-window or refusal stop reasons are never committed as candidates and are stored only as safe diagnostics.
- Decision: Validate completeness (stop reason plus schema and musical validation) before committing a candidate.
- Informs: MG-316

**S465** The Qt Company (2026 (Qt 6.12 documentation)). *Qt for Windows - Graphics Acceleration*. doc.qt.io Qt 6. No DOI; <https://doc.qt.io/qt-6/windows-graphics.html>. Accessed 2026-11-30; verification: official page (Read-only fetch of the page on 2026-11-30 (MG-316).).

- Claim (Sections on Qt Quick default (Direct3D 11, WARP via QSG_RHI_PREFER_SOFTWARE_RENDERER), 'Dynamically Loading OpenGL' (opengl32sw.dll / Mesa llvmpipe fallback, QT_OPENGL, Qt::AA_UseSoftwareOpenGL), 'Direct dependency to opengl32.dll'): Default Qt Windows builds load OpenGL dynamically: if the system opengl32.dll lacks OpenGL 2 the bundled software rasteriser opengl32sw.dll (Mesa llvmpipe) is used; QT_OPENGL=software or Qt::AA_UseSoftwareOpenGL forces it; builds linked directly to opengl32.dll cannot use the fallback; Qt Quick defaults to Direct3D 11 and may fall back to software in VMs without GPU passthrough.
- Method: Vendor platform documentation.
- Limitations / opposing findings: Remote Desktop behaviour is not covered; software OpenGL availability depends on deploying opengl32sw.dll; Qt Quick statements do not apply directly to Widgets.
- Provenance / licence: Qt documentation cited and paraphrased; nothing copied.
- Design hypothesis: GL availability on Windows varies (VMs, remote sessions, driver blocklists), so the raster QPainter path must remain the fully functional default and acceleration must be opt-in and detectable.
- Alternatives: Require hardware OpenGL (fails on VMs and some remote sessions).
- Test: MG-549 test: forcing software GL or disabling acceleration leaves every piano-roll feature working; remote-desktop check recorded separately as manual evidence.
- Decision: Raster default; acceleration opt-in with automatic fallback; deployment includes or explicitly omits the software GL DLL as recorded in the render ADR.
- Informs: MG-316

### Round 3 workspace service and concurrency sources (MG-322..MG-326) (9)

Added 2026-11-30 for the workspace service API, SQLite adapter, single writer queue, per-project locking and read models; Round 3 entries also record design hypothesis, alternatives and test. Feature notes: docs/lab/engineering/rounds/round3/research/.

**S470** The Qt Company (living document (Qt 6)). *QSqlDatabase Class (Qt 6)*. doc.qt.io. No DOI; <https://doc.qt.io/qt-6/qsqldatabase.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-322..MG-326 research)).

- Claim (Detailed Description; addDatabase() and removeDatabase() warnings; setConnectOptions()): A QSqlDatabase instance may only be accessed by the thread that created it (Qt 6.8 adds moveToThread). A connection is identified by its connection name, adding a connection under an existing name replaces it, and removeDatabase() must not be called while queries on it are open. Connect options are driver-specific and only take effect when set before open().
- Limitations / opposing findings: Living document; describes Qt's wrapper, not SQLite locking.
- Provenance / licence: Qt documentation paraphrased; nothing copied or committed.
- Design hypothesis: Thread-owned connections plus a single writer thread avoid undefined cross-thread use of Qt Sql objects.
- Alternatives: One shared connection guarded by a mutex (rejected: Qt forbids cross-thread use); moveToThread (rejected: needs Qt 6.8 and still one user at a time).
- Test: tests/qt/test_workspace_sqlite.cpp threadAffinity; tests/qt/test_workspace_writer.cpp
- Decision: MG-323/MG-324: every SqliteWorkspaceStore connection gets a unique name, is created, used and removed on one thread (the writer thread or the reader's own thread); a use from another thread is refused with ws.store.thread.
- Informs: MG-323, MG-324

**S471** The Qt Company (living document (Qt 6)). *SQL Database Drivers (Qt 6), section QSQLITE for SQLite (Version 3 and above)*. doc.qt.io. No DOI; <https://doc.qt.io/qt-6/sql-driver.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-322..MG-326 research)).

- Claim (QSQLITE for SQLite (Version 3 and above): connection options table): The QSQLITE driver accepts QSQLITE_BUSY_TIMEOUT (busy handler timeout in milliseconds), QSQLITE_OPEN_READONLY (open read-only; fails if the file does not exist), QSQLITE_OPEN_URI, QSQLITE_OPEN_NOFOLLOW (refuse a symbolic-link filename) and others; Qt bundles SQLite 3 unless built against the system library.
- Limitations / opposing findings: Living document; no default busy timeout is stated, so the adapter sets one explicitly.
- Provenance / licence: Qt documentation paraphrased; nothing copied or committed.
- Design hypothesis: Explicit options make busy handling and read-only opening deterministic instead of relying on driver defaults.
- Alternatives: PRAGMA busy_timeout only (kept as a verified read-back); no busy timeout (rejected: immediate SQLITE_BUSY under reader load).
- Test: tests/qt/test_workspace_sqlite.cpp readOnlyStore, pragmasVerified
- Decision: MG-323: connections open with an explicit QSQLITE_BUSY_TIMEOUT and QSQLITE_OPEN_NOFOLLOW; read-only stores (second instance, MG-325) add QSQLITE_OPEN_READONLY.
- Informs: MG-323, MG-325

**S472** The Qt Company (living document (Qt 6)). *QSqlQuery Class (Qt 6)*. doc.qt.io. No DOI; <https://doc.qt.io/qt-6/qsqlquery.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-322..MG-326 research)).

- Claim (Approaches to Binding Values; prepare(); exec(const QString &); setForwardOnly(); finish()): prepare() compiles a query with positional (?) or named (:name) placeholders whose values are bound with bindValue/addBindValue; for SQLite exec(QString) runs only one statement at a time; forward-only mode must be set before exec; finish() releases the active result.
- Limitations / opposing findings: Living document; does not itself claim injection safety, so the project also forbids string-built SQL with values by a static check.
- Provenance / licence: Qt documentation paraphrased; nothing copied or committed.
- Design hypothesis: Bound values keep user text (titles, reasons, names) out of SQL text.
- Alternatives: Building SQL strings with escaped values (rejected).
- Test: tests/qt/test_workspace_sqlite.cpp hostileText; scripts/workspace_access_check.py
- Decision: MG-323: every statement with values is prepared with positional placeholders; the embedded migration DDL is split into single statements and executed one at a time inside one transaction.
- Informs: MG-323

**S473** SQLite Consortium / D. Richard Hipp (sqlite.org) (living page). *Isolation In SQLite*. sqlite.org. No DOI; <https://www.sqlite.org/isolation.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-322..MG-326 research)).

- Claim (Isolation Between Database Connections; Isolation And Concurrency; Summary): Only one writer at a time; in WAL mode readers and a writer run concurrently and a read transaction sees an unchanging snapshot from its start, so commits made meanwhile stay invisible to it; a reader with an outdated snapshot that tries to write fails with SQLITE_BUSY_SNAPSHOT, which BEGIN IMMEDIATE avoids by taking the write lock first; transactions are serializable.
- Limitations / opposing findings: Living page; shared-cache read_uncommitted connections are an exception (not used).
- Provenance / licence: SQLite documentation is in the public domain (S364); paraphrased, nothing copied or committed.
- Design hypothesis: Snapshot reads plus one serialized writer give ordered revisions without blocking readers.
- Alternatives: Reads outside a transaction (rejected: multi-statement reads could mix two commits); several writers retrying on busy (rejected: wasted work, starvation).
- Test: tests/core_standalone/workspace_service_check.cpp; tests/qt/test_workspace_writer.cpp concurrentReadersWriters
- Decision: MG-322/MG-324/MG-326: a StoreReader is one read transaction (consistent snapshot); all mutations go through one writer with BEGIN IMMEDIATE; published read models are tagged with the revision they were read at.
- Informs: MG-322, MG-324, MG-326

**S474** Microsoft (living document). *LockFileEx function (fileapi.h)*. learn.microsoft.com (Win32 API reference). No DOI; <https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-lockfileex>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-322..MG-326 research)).

- Claim (Parameters (dwFlags: LOCKFILE_EXCLUSIVE_LOCK, LOCKFILE_FAIL_IMMEDIATELY); Remarks): LockFileEx takes a shared or exclusive byte-range lock, optionally failing immediately; locking a range beyond end of file is allowed; when a process terminates or closes the handle the operating system releases its locks, but the release may take some time, so processes should unlock explicitly.
- Limitations / opposing findings: Living document; byte-range locks on network shares depend on the redirector (local filesystem only is supported, ADR R3-0001).
- Provenance / licence: Microsoft documentation paraphrased; nothing copied or committed.
- Design hypothesis: OS-held locks cannot go stale; the file content only describes the holder for diagnosis.
- Alternatives: Presence of a lock file alone (rejected: crashes leave false locks); PID liveness checks (rejected: PID reuse).
- Test: tests/qt/test_workspace_lock.cpp (two processes, killed holder)
- Decision: MG-325: the project lock is an exclusive, fail-immediately byte-range lock beyond the end of workspace.lock; a crashed holder's lock is released by the OS, so a leftover lock file without a held lock is diagnosed as stale, never as a live writer.
- Informs: MG-325

**S475** Microsoft (living document). *CreateFileW function (fileapi.h)*. learn.microsoft.com (Win32 API reference). No DOI; <https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-createfilew>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-322..MG-326 research)).

- Claim (Parameters: dwShareMode, dwCreationDisposition (OPEN_ALWAYS); Return value): The share mode decides which later opens of the same file are allowed (read, write, delete or none); an open whose requested access conflicts with an existing handle's share mode fails with a sharing violation; OPEN_ALWAYS opens an existing file or creates a new one.
- Limitations / opposing findings: Living document.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied or committed.
- Design hypothesis: Sharing the file but locking a byte range lets the second instance explain who holds the workspace.
- Alternatives: Share mode 0 (rejected: the second instance could not read the diagnosis).
- Test: tests/qt/test_workspace_lock.cpp
- Decision: MG-325: workspace.lock is opened with OPEN_ALWAYS and read/write sharing so a second instance can read the holder description while the byte-range lock decides ownership.
- Informs: MG-325

**S476** The Qt Company (living document (Qt 6)). *QLockFile Class (Qt 6)*. doc.qt.io. No DOI; <https://doc.qt.io/qt-6/qlockfile.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-322..MG-326 research)).

- Claim (Detailed Description; Limitations; setStaleLockTime(); removeStaleLockFile(); getLockInfo()): QLockFile records PID, host name and application name; tryLock() treats a lock as stale (and deletes it) when no running process has that PID or the stale time has passed; setStaleLockTime(0) is advised for long-lived document locks; a lock from another host can only be judged by time.
- Limitations / opposing findings: Living document. PID-based staleness can be fooled by PID reuse, and the file records the host name.
- Provenance / licence: Qt documentation paraphrased; nothing copied or committed.
- Design hypothesis: The diagnosis should never silently delete another live instance's lock.
- Alternatives: QLockFile with staleLockTime 0 (viable fallback; rejected for automatic stale deletion and host-name storage).
- Test: tests/qt/test_workspace_lock.cpp staleDiagnosis
- Decision: MG-325: rejected as the primary mechanism in favour of an OS byte-range lock (S474) that cannot outlive its process; its holder-description idea (PID, application, start time) is reused without the host name.
- Informs: MG-325

**S477** cppreference.com contributors (living document). *std::atomic<std::shared_ptr> (C++20)*. cppreference.com. No DOI; <https://en.cppreference.com/w/cpp/memory/shared_ptr/atomic2>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-322..MG-326 research)).

- Claim (Description; member functions load/store/exchange; Notes): std::atomic<std::shared_ptr<T>> lets several threads load and store one shared_ptr without a data race; the reference-count increment is part of the atomic load; concurrent non-const access to the same plain shared_ptr object is a data race.
- Limitations / opposing findings: Community reference, not the ISO text; MSVC's implementation may use an internal lock (not lock-free).
- Provenance / licence: Community reference (CC-BY-SA) paraphrased; nothing copied or committed.
- Design hypothesis: Immutable values behind shared pointers make old snapshots safe to keep while new ones are published.
- Alternatives: Copying the score for every reader (rejected: cost); mutable model with change notifications (rejected: torn reads).
- Test: tests/core_standalone/workspace_read_model_check.cpp
- Decision: MG-326: the published read model per branch is a shared_ptr to an immutable object, swapped under a mutex (portable equivalent); readers keep their own shared_ptr, so an older snapshot stays valid and unchanged after later commits.
- Informs: MG-326

**S478** Python Software Foundation (living document). *sqlite3 - DB-API 2.0 interface for SQLite databases (Python 3)*. docs.python.org. No DOI; <https://docs.python.org/3/library/sqlite3.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-322..MG-326 research)).

- Claim (Module functions (connect, uri parameter); Module constants (sqlite_version); How to work with SQLite URIs): sqlite3.connect(..., uri=True) with a file: URI and mode=ro opens a database read-only (writes fail); sqlite3.sqlite_version reports the runtime SQLite library version.
- Limitations / opposing findings: Living document; the Python runtime's SQLite (3.49.1 observed in ADR R3-0001) differs from Qt's bundled 3.53.0.
- Provenance / licence: Python documentation paraphrased; nothing copied or committed.
- Design hypothesis: A second SQLite implementation reading the file proves the adapter wrote a standard, consistent database.
- Alternatives: Checking only through the adapter itself (rejected: not independent).
- Test: tests/scripts/test_workspace_sqlite_oracle.py
- Decision: MG-323: an independent Python oracle opens the adapter-produced database read-only and checks pragmas, schema, integrity, foreign keys and the committed rows; it is a test-time tool only.
- Informs: MG-323
### Round 3 evaluation protocol (MG-315) (4)

Round 3 entries carry the extra fields method, alternatives and test and inform Round 3 features only.

**S410** W3C Accessibility Guidelines Working Group (eds. Alastair Campbell, Chuck Adams, Rachael Bradley Montgomery, Michael Cooper, Andrew Kirkpatrick) (2024). *Web Content Accessibility Guidelines (WCAG) 2.2*. W3C Recommendation REC-WCAG22-20241212. No DOI; <https://www.w3.org/TR/WCAG22/>. Accessed 2026-11-30; verification: official page (One read-only fetch of the W3C Recommendation on 2026-11-30 (status and date block; success criteria 1.4.1, 1.4.3, 1.4.11, 2.1.1, 2.4.7, 2.4.11 read; the remainder of the long page was not read)).

- Claim (Status of this document (12 December 2024); SC 1.4.1 Use of Color; SC 1.4.3 Contrast (Minimum); SC 1.4.11 Non-text Contrast; SC 2.1.1 Keyboard; SC 2.4.7 Focus Visible; SC 2.4.11 Focus Not Obscured (Minimum)): Text needs a contrast ratio of at least 4.5:1 (3:1 for large text); visual information identifying UI components, their states and needed graphics needs at least 3:1 against adjacent colours; colour must not be the only means of conveying information; all functionality must be operable by keyboard; keyboard focus must be visible and not entirely hidden by author content.
- Method: Consensus W3C standard; normative success criteria with testable thresholds; not an empirical study.
- Limitations / opposing findings: Written for web content; applied to a native Qt Widgets desktop application only as design targets, never as a conformance claim. Numeric thresholds do not establish that real users with disabilities can complete the tasks; only manual review with assistive technology approaches that.
- Provenance / licence: W3C document cited and paraphrased; no normative text copied.
- Decision (design hypothesis): MG-315 accessibility checks A1..A8 use these criteria as thresholds and name the evidence class for each (computed contrast is automation; Narrator and keyboard observation are owner walkthrough).
- Alternatives: Windows high-contrast and Microsoft Learn accessibility guidance only (no single numeric contrast target); Section 508 (references WCAG 2.0 AA, older).
- Test: python -I scripts/evaluation_protocol_check.py requires each accessibility check to cite S410 or S411/S412, carry an evidence class and a pending result (CTest governance.evaluation_protocol).
- Informs: MG-315

**S411** Microsoft Corporation (2026 (living page; no update date shown)). *Complete guide to Narrator*. Microsoft Support, Windows accessibility. No DOI; <https://support.microsoft.com/en-us/windows/complete-guide-to-narrator-e4397a0d-ef4f-b386-d8ae-c172f109bdb1>. Accessed 2026-11-30; verification: official page (One read-only fetch of the guide's landing page on 2026-11-30; chapter list and basic commands read; individual chapter pages were not opened).

- Claim (Landing page summary; Chapter 1 Introducing Narrator; Chapter 2 Narrator basics; Chapter 3 Using scan mode; Chapter 5 Navigation): Narrator starts with Ctrl + Windows logo key + Enter; the Narrator key is Caps Lock or Insert by default (configurable); scan mode is toggled with Narrator + Spacebar and then navigated with the arrow keys; views are changed with Narrator + Page Up/Page Down.
- Method: Vendor user documentation; no study.
- Limitations / opposing findings: Living page; the excerpt read did not state the exit command explicitly, so the protocol only cites the start command and the toggle. Narrator behaviour differs between Windows builds; an owner check on one machine is one observation, not a compatibility claim.
- Provenance / licence: Microsoft documentation cited and paraphrased.
- Decision (design hypothesis): Owner Narrator walkthrough steps (W7, A5..A6) use only these documented commands and record the Windows build observed.
- Alternatives: NVDA or JAWS screen readers (third-party installs; not required); UI Automation inspection only (no speech output).
- Test: Checker requires the Narrator checks to cite S411 and keep evidence class owner-walkthrough with result pending until observed.
- Informs: MG-315

**S412** Microsoft Corporation (2026 (living page; no update date shown)). *Accessibility Insights for Windows: overview (Live Inspect, FastPass, Troubleshooting)*. accessibilityinsights.io documentation. No DOI; <https://accessibilityinsights.io/docs/windows/overview/>. Accessed 2026-11-30; verification: official page (One read-only fetch of the overview page on 2026-11-30; the tool was not downloaded or run).

- Claim (Sections 'What's Accessibility Insights for Windows?' (Live Inspect, FastPass, Troubleshooting)): The tool offers Live Inspect of UI Automation properties, FastPass (automated checks covering more than 60 requirements plus a tab-stops test for missing tab stops, keyboard traps and wrong tab order) and troubleshooting tools including a contrast checker.
- Method: Vendor tool documentation; no study.
- Limitations / opposing findings: FastPass targets common high-impact issues and is not a complete audit; the tab-stops test is manual. Installing it is an owner choice (no automatic download by MidiGenesis or agents). Results of the tool are automation evidence, not human evaluation.
- Provenance / licence: Documentation cited and paraphrased; tool not redistributed.
- Decision (design hypothesis): Optional owner-run FastPass is listed as an automated evidence class item (A8), never as a walkthrough or participant result.
- Alternatives: Qt QAccessible unit tests inside the project (preferred automation, owned by MG-308/MG-540); Windows Inspect.exe from the SDK.
- Test: Checker requires A8 to carry evidence class automated and cite S412.
- Informs: MG-315

**S413** Jakob Nielsen (Nielsen Norman Group) (2012). *Thinking Aloud: The #1 Usability Tool*. nngroup.com articles (published 2012-01-15). No DOI; <https://www.nngroup.com/articles/thinking-aloud-the-1-usability-tool/>. Accessed 2026-11-30; verification: official page (One read-only fetch of the article on 2026-11-30).

- Claim (Article sections defining the method, its benefits and its downsides): Thinking aloud asks a representative user to perform representative tasks while verbalising their thoughts, with the facilitator mostly silent; a handful of users finds the most important problems; prompts can bias behaviour and the method does not support detailed statistics.
- Method: Practitioner essay summarising long industry experience; not a controlled study.
- Limitations / opposing findings: Practitioner guidance, not peer reviewed; small-sample qualitative findings cannot support statistical or generalised claims; participants may filter remarks; the setting is unnatural.
- Provenance / licence: Article cited and paraphrased; one short phrase not quoted.
- Decision (design hypothesis): The optional consenting human session uses thinking aloud, reports only qualitative observations with n stated, and is never required by any gate.
- Alternatives: Formal controlled user study with statistics (rejected: owner decision, no participant study); questionnaires such as SUS (not meaningful at n=1).
- Test: Checker rejects participant sessions without a consent record and any wording presenting owner walkthroughs or automation as participant research.
- Informs: MG-315

### Round 3 provider privacy review (MG-495) (6)

Round 3 entries carry the extra fields method, alternatives and test and inform Round 3 features only.

**S414** Anthropic (2026 (living page; no update date shown)). *API and data retention (Claude Platform documentation)*. platform.claude.com documentation, Manage Claude. No DOI; <https://platform.claude.com/docs/en/manage-claude/api-and-data-retention>. Accessed 2026-11-30; verification: official page (One read-only fetch of the full page on 2026-11-30 for MG-495 (re-verification of the page first registered as S072 for MG-179)).

- Claim (Introduction (processor per platform); 'How Anthropic approaches data retention'; 'Legacy zero data retention'; 'Model-specific data retention requirements'; 'Feature eligibility' tables (Structured outputs, Batch processing, Files API, MCP connector, Code execution); 'Retention regardless of arrangement'): Anthropic states that retained data is not used for model training without express permission; conversation content is not retained by default except for designated Covered Models, which require 30-day retention; Legacy ZDR is an arrangement requested through sales and applies per organization; structured-output JSON schemas are cached up to 24 hours since last use; stateful features (Batch 29 days, Files API until deleted, code execution containers up to 30 days, MCP connector standard policy) are outside ZDR; regardless of arrangement, data may be retained where required by law or when flagged by trust and safety systems, inputs and outputs for up to 2 years. On Amazon Bedrock and Google-managed Google Cloud the cloud provider is the processor.
- Method: Vendor documentation read in full; statements paraphrased with section locators; no request to the API was made.
- Limitations / opposing findings: Living page that changes with products and models (Covered Models list was new compared with the MG-179 reading); it defers standard commercial retention to a separate privacy article (S415) and states that the contract governs. Which arrangement applies to a given user's organization is unknown to MidiGenesis.
- Provenance / licence: Anthropic documentation cited and paraphrased; nothing copied beyond short field names.
- Decision (design hypothesis): The Claude notice discloses Anthropic as recipient, names the facts above as Anthropic statements with this source ID and date, and states that the retention for a given request is unknown to MidiGenesis (depends on model, features and account arrangement). No zero-retention or blanket privacy claim.
- Alternatives: Quote only the in-app MG-179 disclosure (stale wording, omits Covered Models naming and the commercial 30-day article); link only without facts (less useful to users).
- Test: python -I scripts/provider_privacy_check.py requires S414 cited in the Claude notice and rejects blanket claims unless quoted with a source ID (CTest governance.provider_privacy).
- Informs: MG-495

**S415** Anthropic (2026 (article states Updated July 1, 2026)). *How long do you store my organization's data? (commercial data retention article)*. Anthropic Privacy Center (privacy.claude.com). No DOI; <https://privacy.claude.com/en/articles/7996866-how-long-do-you-store-my-organization-s-data>. Accessed 2026-11-30; verification: official page (One read-only fetch on 2026-11-30, followed from the S414 page link to the commercial data retention policy).

- Claim (Sections 'Standard Retention Timeframe', 'Usage Policy Violations', 'Feedback Data'; header 'Updated'): For API customers Anthropic states inputs and outputs are deleted from its backend within 30 days of receipt or generation, except where the customer uses a service with longer retention (such as the Files API), agrees other terms (such as zero data retention), for Usage Policy enforcement or legal compliance; flagged inputs and outputs may be kept up to 2 years and classification scores up to 7 years; feedback data is kept 5 years; data may be anonymised and kept longer where the contract allows.
- Method: Vendor policy article read in full; paraphrased.
- Limitations / opposing findings: Its 30-day default reads differently from S414's 'not retained by default' wording; MidiGenesis cannot resolve which applies to a given organization and model, so both statements are disclosed and the effective retention is labelled unknown. Living article; contract terms prevail.
- Provenance / licence: Anthropic article cited and paraphrased.
- Decision (design hypothesis): Disclose the commercial 30-day statement next to S414 and label effective retention unknown; never summarise as zero retention.
- Alternatives: Rely on S414 alone (omits the 30-day statement and the 7-year classification score retention).
- Test: Checker requires S415 cited in the Claude notice and the phrase 'unknown' for effective retention.
- Informs: MG-495

**S416** Anthropic (2026 (living terms; effective on first acceptance or access per preamble)). *Commercial Terms of Service*. anthropic.com legal. No DOI; <https://www.anthropic.com/legal/commercial-terms>. Accessed 2026-11-30; verification: official page (One read-only fetch on 2026-11-30; sections B, C and E read).

- Claim (Section B (Customer Content), Section C (Data Processing Addendum reference), Sections E.1-E.2 (confidentiality); preamble (effective date)): Under the commercial terms the customer retains rights to inputs and owns outputs as far as law permits; Anthropic may not train models on customer content from the services; customer content is treated as the customer's confidential information and processed under Anthropic's Data Processing Addendum.
- Method: Terms read and paraphrased; not legal advice.
- Limitations / opposing findings: Applies to the user's own agreement with Anthropic, which MidiGenesis does not see; consumer plans and other agreements differ; the DPA itself was not read. License and terms facts, not legal advice.
- Provenance / licence: Terms cited and paraphrased.
- Decision (design hypothesis): The notice states that requests are governed by the user's own agreement with Anthropic, summarises the training and ownership terms as Anthropic statements, and tells users to check their own terms.
- Alternatives: Consumer terms (not applicable to API keys); no terms summary (users lack context).
- Test: Checker requires S416 cited in the Claude notice.
- Informs: MG-495

**S417** LM Studio (Element Labs) (living document). *LM Studio: Offline Operation*. lmstudio.ai/docs. No DOI; <https://lmstudio.ai/docs/app/offline>. Accessed 2026-11-30; verification: official page (One read-only fetch on 2026-11-30).

- Claim (Sections 'Using downloaded LLMs', 'Running a local server', 'Searching for models', 'Downloading runtimes', 'Checking for app updates'): LM Studio states that with downloaded models chats and document processing stay on the device and the local server works without internet; network requests are made for model search and catalog details, model and runtime downloads, and update checks at launch on Windows and macOS.
- Method: Vendor documentation read; paraphrased.
- Limitations / opposing findings: Vendor statement about its own app, not verified by traffic inspection in this feature; it describes LM Studio only, not other servers on the same port or proxies; plugins/MCP features are covered separately (S419).
- Provenance / licence: Documentation cited and paraphrased.
- Decision (design hypothesis): The local notice attributes 'chat data stays on the device' to LM Studio (S417) rather than stating it as a MidiGenesis guarantee, and lists LM Studio's own outbound network activity.
- Alternatives: Claim local equals private (rejected: blanket claim); packet capture by the owner (optional future evidence, not performed).
- Test: Checker requires S417 cited in the local notice and rejects unquoted blanket local-privacy claims.
- Informs: MG-495

**S418** LM Studio (Element Labs) (living document). *LM Studio: Serve on Local Network*. lmstudio.ai/docs (developer, core, server). No DOI; <https://lmstudio.ai/docs/developer/core/server/serve-on-network>. Accessed 2026-11-30; verification: official page (One read-only fetch on 2026-11-30; the server overview page https://lmstudio.ai/docs/developer/core/server was also read).

- Claim (Section 'Serve on Local Network' and its 'Heads Up' callout): Enabling Serve on Local Network makes the API server reachable by other devices and binds it to a non-localhost address (CLI: lms server start --bind 0.0.0.0); LM Studio warns that binding beyond 127.0.0.1 exposes the server and recommends enabling authentication.
- Method: Vendor documentation read; paraphrased.
- Limitations / opposing findings: The page does not state the default explicitly (localhost-only is implied); the default port is not stated on the pages read (MidiGenesis uses 1234 from LM Studio examples, S078).
- Provenance / licence: Documentation cited and paraphrased.
- Decision (design hypothesis): The local notice tells users that a server reachable on the network can receive requests from other devices and that a LAN profile sends data to that other computer; MidiGenesis does not change LM Studio settings.
- Alternatives: Ignore LAN mode (rejected: MidiGenesis supports approved local-network profiles).
- Test: Checker requires S418 cited in the local notice.
- Informs: MG-495

**S419** LM Studio (Element Labs) (living document). *LM Studio: Server Settings*. lmstudio.ai/docs (developer, core, server). No DOI; <https://lmstudio.ai/docs/developer/core/server/settings>. Accessed 2026-11-30; verification: official page (One read-only fetch on 2026-11-30).

- Claim (Sections 'Server Port', 'Serve on Local Network', 'Enable CORS', 'Require Authentication', 'Allow Per-Request MCPs', 'Allow Calling Servers from mcp.json'): Server settings include the port, Serve on Local Network, CORS, just-in-time model loading, Require Authentication (API tokens), Allow Per-Request MCPs (clients may use remote MCP servers not in mcp.json for the duration of a request) and Allow Calling Servers from mcp.json (can expose file systems or private data; requires authentication).
- Method: Vendor documentation read; paraphrased.
- Limitations / opposing findings: Does not document request logging or retention of prompts by the server; defaults are not stated for every setting. MidiGenesis does not send MCP fields, but other clients or server-side configuration could route data elsewhere.
- Provenance / licence: Documentation cited and paraphrased.
- Decision (design hypothesis): The local notice states that LM Studio settings such as MCP integrations can forward data to other services and that what the local server logs or keeps is unknown to MidiGenesis.
- Alternatives: State that loopback requests never leave the computer (rejected: the server, a proxy or MCP settings may forward them).
- Test: Checker requires S419 cited in the local notice and 'unknown' retention for local servers.
- Informs: MG-495

### Round 3 piano roll sources (MG-407..MG-410)

Added 2026-11-30 for the layered piano roll scene, viewport, track layers and track palette; feature notes: docs/lab/engineering/rounds/round3/research/.

**S420** The Qt Company (2026 (Qt 6 documentation, current)). *QPainter Class (Qt 6)*. Qt documentation. No DOI; <https://doc.qt.io/qt-6/qpainter.html>. Accessed 2026-11-30; verification: official page (Live retrieval of the class reference page).

- Claim (Detailed Description: Performance; Coordinate Transformations; Limitations): The raster (software) and OpenGL 2 backends are the performance-focused paths; solid or two-colour gradient rectangle fills, simple transforms (translation, scaling, right-angle rotation), unsmoothed pixmap drawing and rectangular clipping are listed as fast; on the raster engine coordinates beyond roughly plus or minus 2^15 are not guaranteed to render because short integers are used internally; logical coordinates map to device coordinates through the combined window, viewport and world transform.
- Limitations / opposing findings: Reference documentation without benchmark data; the stated limits apply to the raster engine; other operations must be benchmarked on the target system.
- Provenance / licence: Cited and paraphrased only; no documentation text or code copied.
- Decision: The draw list uses only solid rectangle fills, lines and text in integer viewport-relative coordinates clipped to [-64, extent+64], so no backend receives coordinates near the raster limit; patterns are optional overlays, not the main fill path.
- Informs: MG-407, MG-408

**S421** The Qt Company (2026 (Qt 6 documentation, current)). *QOpenGLWidget Class (Qt 6)*. Qt documentation. No DOI; <https://doc.qt.io/qt-6/qopenglwidget.html>. Accessed 2026-11-30; verification: official page (Live retrieval of the class reference page).

- Claim (Detailed Description: Painting Techniques; Resource Initialization and Cleanup; Limitations and Other Considerations; Threading): QOpenGLWidget is a QWidget subclass that can be painted with QPainter inside paintGL (raw OpenGL only between beginNativePainting and endNativePainting); its context can be destroyed and recreated when the widget moves to another top-level window, so resources are created in initializeGL and released with the context current; transparent QOpenGLWidgets do not show widgets underneath; composition happens on the GUI thread.
- Limitations / opposing findings: Driver quality, remote desktop and virtual machines determine whether acceleration is available; documentation gives no performance figures.
- Provenance / licence: Cited and paraphrased only.
- Decision: The optional accelerated backend is a QOpenGLWidget that opens a QPainter in paintGL and calls the same paintDrawList as the raster widget; no GPU resources are owned by the scene, so context loss needs no scene rebuild; raster stays the always-available fallback. Not implemented in MG-407.
- Informs: MG-407, MG-549

**S422** The Qt Company (2026 (Qt 6 documentation, current)). *2D Painting Example (Qt OpenGL)*. Qt documentation, examples. No DOI; <https://doc.qt.io/qt-6/qtopengl-2dpainting-example.html>. Accessed 2026-11-30; verification: official page (Live retrieval of the example page).

- Claim (Overview; Helper class; Widget and GLWidget class definitions): One helper object holds brushes, pens and fonts and a paint function taking a QPainter; a plain QWidget and a QOpenGLWidget both call that function from paintEvent, so the drawing code is written once and only the widget class changes, with hardware acceleration depending on the OpenGL driver.
- Limitations / opposing findings: Toy animation example; no large data sets, culling or measurements.
- Provenance / licence: Cited and paraphrased only; example code not copied.
- Decision: paintDrawList(QPainter&, const DrawList&) is the single paint routine; raster widget, offscreen images, recorded pictures and a future accelerated widget all call it.
- Informs: MG-407

**S423** The Qt Company (2026 (Qt 6 documentation, current)). *Graphics View Framework (Qt 6)*. Qt documentation, overviews. No DOI; <https://doc.qt.io/qt-6/graphicsview.html>. Accessed 2026-11-30; verification: official page (Live retrieval of the overview page).

- Claim (Introduction; The Graphics View Architecture: The Scene; The Graphics View Coordinate System; Performance): Graphics View keeps one item object per graphic, indexes items with a BSP tree for fast discovery by point or rectangle, returns items in descending stacking order, and maps between view (pixel), scene and item coordinate systems; the page claims real-time visualisation of large scenes but gives no benchmark conditions.
- Limitations / opposing findings: Large-scene claim is unquantified; floating-point scene coordinates; per-item objects.
- Provenance / licence: Cited and paraphrased only.
- Decision: Rejected as the roll model: per-note objects and floating scene coordinates conflict with the Round 3 rule of no unbounded per-note objects and with integer ticks; its ideas (spatial index, topmost-first discovery, explicit view/scene mapping) are reused in a Qt-free interval index and hit test.
- Informs: MG-407

**S424** The Qt Company (2026 (Qt 6 documentation, current)). *Coordinate System (Qt 6)*. Qt documentation, overviews. No DOI; <https://doc.qt.io/qt-6/coordsys.html>. Accessed 2026-11-30; verification: official page (Live retrieval of the overview page).

- Claim (Rendering (Logical Representation, Aliased Painting, Anti-aliased Painting); Transformations; Window-Viewport Conversion): QPainter draws in logical coordinates converted to physical device coordinates through window-viewport conversion and a world transform; the default unit is one pixel; aliased one-pixel pens render to the right and below the mathematical point; QRect right() and bottom() are one less than the true edge, so QRectF is recommended for exact edges.
- Limitations / opposing findings: Does not cover high-DPI device pixel ratios (see the High DPI page).
- Provenance / licence: Cited and paraphrased only.
- Decision: Draw-list rectangles are half-open integer rectangles in device-independent pixels with no world transform; the Qt backend fills them with fillRect (no pen) so edges match the hit-test rectangle exactly.
- Informs: MG-407, MG-408, MG-534

**S429** The Qt Company (2024 (Qt 6.8 documentation)). *QRhiWidget Class (Qt 6.8)*. Qt documentation. No DOI; <https://doc.qt.io/qt-6/qrhiwidget.html>. Accessed 2026-11-30; verification: official page (Live retrieval of the class reference page).

- Claim (Detailed Description; Member Type Documentation (Api); setApi): QRhiWidget, introduced in Qt 6.7, is the portable counterpart of QOpenGLWidget over the QRhi abstraction (OpenGL, Vulkan, Metal, Direct3D 11 and 12; Direct3D 11 default on Windows); the QRhi classes carry no source or binary compatibility guarantee and are tied to the Qt version they were written against; one window uses one graphics API.
- Limitations / opposing findings: Requires a newer Qt than the 6.5 baseline; limited API compatibility.
- Provenance / licence: Cited and paraphrased only.
- Decision: Research only: not mandated; the backend interface stays independent of the GPU API so a QRhiWidget backend could be added after an owner-approved Qt baseline change.
- Informs: MG-407

**S425** David Goldberg (1991). *What Every Computer Scientist Should Know About Floating-Point Arithmetic*. ACM Computing Surveys 23(1) (edited reprint as Appendix D of the Oracle/Sun Numerical Computation Guide). DOI 10.1145/103162.103163; <https://docs.oracle.com/cd/E19957-01/806-3568/ncg_goldberg.html>. Accessed 2026-11-30; verification: full text (Live retrieval of the edited reprint; the ACM publisher page refused automated access).

- Claim (Rounding Error (Floating-point Formats; Relative Error and Ulps; Cancellation); The IEEE Standard): Rounding error is the characteristic feature of floating-point computation: most real results must be rounded, many simple decimal values such as 0.1 are not exactly representable in binary, error is bounded relative to magnitude (ulps, machine epsilon) so absolute spacing grows with the exponent, and subtracting nearby rounded values can cancel catastrophically; equality comparisons of computed values are unreliable.
- Limitations / opposing findings: General numerical analysis tutorial; says nothing about graphics or music software; the reprint is edited.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Decision: Positions are integer ticks and integer pixels with a rational zoom (num/den) and floor/ceil integer division; no floating point in the forward or inverse mapping, so long songs have no drift and pixel-to-tick-to-pixel round trips are exact by construction.
- Informs: MG-408

**S428** The Qt Company (2026 (Qt 6 documentation, current)). *High DPI (Qt 6)*. Qt documentation, overviews. No DOI; <https://doc.qt.io/qt-6/highdpi.html>. Accessed 2026-11-30; verification: official page (Live retrieval of the overview page).

- Claim (Conceptual Model; Drawing; Device Independent Screen Geometry; Configuring (Windows)): Qt applications work in device-independent pixels mapped to physical pixels by a floating-point device pixel ratio (for example 1.75 on Windows with 25 percent steps); window, widget and event geometry use device-independent pixels; low-level drawing code must account for the ratio; a rounding policy can limit fractional factors when artifacts appear.
- Limitations / opposing findings: No dedicated guidance on artifacts at fractional scales beyond the rounding policy.
- Provenance / licence: Cited and paraphrased only.
- Decision: The roll's integer coordinates are device-independent pixels; the device pixel ratio is applied only by QPainter at paint time, never stored in the musical mapping, so the same tick/pixel mapping and hit tests hold at any DPI.
- Informs: MG-408, MG-534

**S426** Ableton AG (2026 (Live 12 manual, current)). *Live 12 Reference Manual: Editing MIDI, section 10.8 Multi-Clip Editing (incl. 10.8.1 Focus Mode)*. Ableton Live 12 Reference Manual (official). No DOI; <https://www.ableton.com/en/manual/editing-midi/>. Accessed 2026-11-30; verification: official page (Live retrieval of the manual chapter).

- Claim (10.8 Multi-Clip Editing; 10.8.1 Focus Mode; 10.8.2 and 10.8.3): Notes of several selected clips can be shown and edited together in one MIDI note editor, each clip identified by a coloured loop bar; with Focus mode on only the active clip's notes are coloured and editing affects only that clip while the others are shown in grey; with Focus off all notes keep their clip colour and edits apply to all selected clips; velocity and chance editors work on the foreground clip only.
- Limitations / opposing findings: Product documentation of one commercial DAW; describes behaviour, not usability evidence; no UI copied.
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Decision: Layer model keeps one active track edited by default and other visible tracks as context, with per-layer editable flags for an explicit multi-track editing policy; non-colour cues are required in addition (MG-410) because grey-versus-colour alone would encode state only in colour.
- Informs: MG-409, MG-411, MG-412, MG-413, MG-414

**S427** W3C Web Accessibility Initiative (AG Working Group) (2023 (Understanding WCAG 2.2, current)). *Understanding Success Criterion 1.4.1: Use of Color (WCAG 2.2)*. W3C WAI Understanding documents. No DOI; <https://www.w3.org/WAI/WCAG22/Understanding/use-of-color.html>. Accessed 2026-11-30; verification: official page (Live retrieval of the Understanding page).

- Claim (Intent; Success Criterion text and notes; Examples; Sufficient Techniques Situations A and B): Colour must not be the only visual means of conveying information, indicating an action, prompting a response or distinguishing an element; another visual cue such as shape, pattern or a text label is needed; a colour difference that also has 3:1 lightness contrast counts as an additional distinction; sufficient techniques include colour plus pattern (G111) and colour plus text (G14).
- Limitations / opposing findings: Web-content guidance applied to a desktop canvas as a design target, not a conformance claim; does not address categorical palettes with many hues.
- Provenance / licence: Cited and paraphrased only.
- Decision: Track identity is carried by the track-number label and pattern besides colour; note states use outline style and label text (badges, parentheses for context notes); every state combination has a distinct non-colour signature.
- Informs: MG-410, MG-434, MG-532

### Round 3 timeline sources (MG-432..MG-436)

**S510** Ableton AG (2026 (Live 12 manual, current)). *Live 12 Reference Manual: Arrangement View (6.1 Layout, 6.2 Navigation and Zooming, 6.4 Locators, 6.9 Selecting Clips and Time)*. Ableton Live 12 Reference Manual (official). No DOI; <https://www.ableton.com/en/manual/arrangement-view/>. Accessed 2026-11-30; verification: official page (Read-only fetch of the manual chapter on 2026-11-30 (MG-432).)

- Claim (6.1 Layout (Arrangement Overview, track lanes, locators); 6.2 Navigation and Zooming (zoom to time selection, +/- keys, Follow); 6.4 Launching the Arrangement with Locators; 6.9 Selecting Clips and Time): Clips sit in per-track lanes stacked vertically; an Overview strip shows the whole arrangement with an outline of the visible part that can be dragged to scroll or zoom and double-clicked to show everything; a key zooms to the current time selection and another steps back through zoom states; +/- zoom around the selection; Follow keeps the playback position in view and pauses while the user scrolls or edits; locators are named points that can be jumped to; dragging in the background selects a timespan, shift-click extends it.
- Limitations / opposing findings: One commercial DAW's documented behaviour, not usability evidence; locators are points, not sections with lengths; no UI copied.
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Decision: Timeline shows section markers above coloured track lanes with derived per-section clips; navigation offers fit song, fit section/selection, anchored zoom, scroll and a minimap with a visible-window rectangle; follow mode is suspended by manual scrolling.
- Informs: MG-432, MG-433, MG-434, MG-435, MG-436, MG-445

**S511** Andy Cockburn; Amy Karlson; Benjamin B. Bederson (2009). *A review of overview+detail, zooming, and focus+context interfaces*. ACM Computing Surveys 41(1), 1-31. DOI 10.1145/1456650.1456652; <https://doi.org/10.1145/1456650.1456652>. Accessed 2026-11-30; verification: bibliographic record (Crossref metadata and abstract fetched on 2026-11-30 (MG-432); the publisher page refused automated access (HTTP 403), full text not read.)

- Claim (Abstract (four approaches: overview+detail, zooming, focus+context, cue-based techniques)): Interfaces that let users move between focused and contextual views fall into four approaches: overview+detail separates the views spatially, zooming separates them in time, focus+context shows the focus inside the context, and cue-based techniques highlight or suppress items.
- Limitations / opposing findings: Only the abstract was read; the paper's empirical comparisons were not checked; survey classification is not evidence that this layout is usable.
- Provenance / licence: Cited and paraphrased only.
- Decision: Use overview+detail (timeline + minimap above the roll) plus linear zoom; reject fisheye distortion because exact tick/bar positions must stay linear.
- Informs: MG-432, MG-436

**S512** Ben Shneiderman (1996). *The eyes have it: a task by data type taxonomy for information visualizations*. Proceedings 1996 IEEE Symposium on Visual Languages, pp. 336-343. DOI 10.1109/VL.1996.545307; <https://doi.org/10.1109/VL.1996.545307>. Accessed 2026-11-30; verification: bibliographic record (Crossref metadata fetched on 2026-11-30 (MG-436); no abstract in the record and full text not read.)

- Claim (Bibliographic record only (title, proceedings, pages)): Bibliographic record of the paper that proposes a task-by-data-type taxonomy for information visualisation (widely cited for the overview, zoom and filter, details-on-demand mantra; that content was not re-read in this pass).
- Limitations / opposing findings: Only the bibliographic record was verified; the mantra is cited from the paper's title context and secondary familiarity, not re-read; no empirical evidence.
- Provenance / licence: Cited only.
- Decision: Initial timeline view fits the whole song; one action fits a section or selection.
- Informs: MG-436

**S513** W3C Web Accessibility Initiative (AG Working Group) (2023 (Understanding WCAG 2.2, current)). *Understanding Success Criterion 2.5.7: Dragging Movements (WCAG 2.2)*. W3C WAI Understanding documents. No DOI; <https://www.w3.org/WAI/WCAG22/Understanding/dragging-movements.html>. Accessed 2026-11-30; verification: official page (Read-only fetch of the Understanding page on 2026-11-30 (MG-435).)

- Claim (Success Criterion text (Level AA); Intent; Examples (slider track click, adjacent text input)): Functionality that uses dragging must also be operable by a single pointer without dragging unless dragging is essential; people using trackballs, head pointers or eye gaze find dragging hard; clicking a slider track or typing a value are acceptable alternatives.
- Limitations / opposing findings: Web-content criterion applied to a desktop widget as a design target, not a conformance claim.
- Provenance / licence: Cited and paraphrased only.
- Decision: Every range selection is reachable by click, shift-click and keyboard; drag is an optional shortcut.
- Informs: MG-433, MG-435

**S514** The Qt Company (2026 (Qt 6.12.1 documentation)). *QAbstractScrollArea Class (Qt Widgets)*. doc.qt.io Qt 6. No DOI; <https://doc.qt.io/qt-6/qabstractscrollarea.html>. Accessed 2026-11-30; verification: official page (Read-only fetch of the class page on 2026-11-30 (MG-436).)

- Claim (Detailed Description (viewport, scroll bars, subclass responsibilities, scrollContentsBy, painting the viewport)): A scroll area has a central viewport with scroll bars that appear when content exceeds it; subclasses must set scroll bar range, value and page step, react to scroll bar changes, paint the viewport according to the values and call update on the viewport; programmatic scrolling should go through the scroll bars.
- Limitations / opposing findings: Describes the toolkit contract only; scroll bar values are int, so very long songs need pixel ranges within int.
- Provenance / licence: Cited and paraphrased only.
- Decision: Custom widget with model-owned integer viewport and a synchronized scroll bar; never a full-song-sized widget.
- Informs: MG-436

### Round 3 arrangement editing sources (MG-437..MG-441)

**S570** Ableton AG (living document). *Live 12 Reference Manual: Arrangement View (6.11 Using the ...Time Commands; 6.1 Lock Envelopes)*. ableton.com Live 12 manual. No DOI; <https://www.ableton.com/en/manual/arrangement-view/>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-437 research); section 6.11 and the Lock Envelopes switch in 6.1 were read)

- Claim (Section 6.11 'Using the ...Time Commands' (Cut Time, Paste Time, Duplicate Time, Delete Time, Insert Silence); section 6.1 Lock Envelopes switch): Unlike Cut/Copy/Paste, the time commands act on all tracks: Duplicate Time inserts a copy of the selected span and lengthens the arrangement, Delete Time and Cut Time remove the span and close the gap so later material moves earlier, Paste Time and Insert Silence insert time; time signature markers inside the span are affected too. A separate Lock Envelopes switch keeps automation at its song position while clips are moved.
- Method: Vendor product documentation.
- Limitations / opposing findings: One commercial DAW's documented behaviour, not usability evidence; Live moves time signature markers and allows fragmentary bars, which MidiGenesis does not support; locked tracks are not discussed.
- Provenance / licence: Ableton manual paraphrased; nothing copied.
- Design hypothesis: Section edits should behave like whole-song time commands (all tracks move together, later material shifts), with an explicit option to leave material at its song position, analogous to Lock Envelopes.
- Alternatives: Per-track section moves (rejected: desynchronises parts); marker-only edits as the only behaviour (kept as the explicit StayInPlace policy); moving meter changes with the span (deferred: refuse instead, section.meter_varies).
- Test: tests/core_standalone/section_edit_check.cpp checkMove, checkDuplicate, checkResizeSplit (per-item oracle), checkStaleAndStructure (meter refusal, tempo notice).
- Decision: MG-437: move/duplicate/resize/split act on every track with onset ownership; FollowSection or StayInPlace chosen separately for notes and harmony; meter must be uniform over the affected bars; tempo changes stay at their positions with a notice.
- Informs: MG-437

**S571** Microsoft (2026 (page dated 2026-07-15)). *Dialog controls (Windows apps design guidance)*. Microsoft Learn, Windows apps documentation. No DOI; <https://learn.microsoft.com/en-us/windows/apps/design/controls/dialogs-and-flyouts/dialogs>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-438 research))

- Claim (Sections 'Is this the right control?', 'General guidelines', 'Provide a safe action', 'The three dialog buttons' (CloseButton, DefaultButton) and 'Confirmation dialogs (OK/Cancel)'): Dialogs are appropriate to request confirmation before an action completes; every dialog needs at least one safe, nondestructive button, which Escape also triggers; action buttons should carry specific responses to the question rather than generic labels; one button may be marked default and then answers Enter; inline errors belong on the canvas, not in dialogs.
- Method: Vendor platform design guidance.
- Limitations / opposing findings: Guidance for WinUI ContentDialog; MidiGenesis uses Qt Widgets QMessageBox, so only the interaction rules transfer; not usability evidence.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied.
- Design hypothesis: A removal confirmation that names the track and the material lost, with a specific 'Remove track' button and a safe default Cancel that Escape triggers, prevents accidental destructive edits without slowing deliberate ones.
- Alternatives: Undo only without confirmation (rejected: acceptance requires confirmation); typing the track name to confirm (rejected: disproportionate for an undoable action).
- Test: tests/core_standalone/track_ops_check.cpp checkRemoval; tests/gui/test_track_manager_panel.cpp removalNeedsConfirmation, lockedAndColour.
- Decision: MG-438: removal is two-step (prepareRemoval issues a confirmation bound to the track and song fingerprint; removeTrack refuses anything else); the panel dialog offers 'Remove track' and a default, Escape-bound Cancel; refusals that need no decision (locked) are reported inline without a dialog.
- Informs: MG-438

**S572** W3C Music Notation Community Group (2021 (MusicXML 4.0)). *MusicXML 4.0 Reference: the <harmony> element*. w3.org MusicXML 4.0 reference. No DOI; <https://www.w3.org/2021/06/musicxml40/musicxml-reference/elements/harmony/>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-439 research))

- Claim (Element page '<harmony>' (description, content model: root or numeral, kind, inversion, bass, degree, offset; attributes type, default-x)): The harmony element represents harmony analysis, covering pop chord symbols and classical functional harmony; each harmony-chord carries either a root pitch or a scale-degree numeral plus a required kind, optional inversion, bass and degrees; the element is placed within a measure (horizontal position relative to the measure start) independently of notes, and its type attribute distinguishes explicit, implied and alternate analyses.
- Method: Format specification (community group reference).
- Limitations / opposing findings: Describes notation interchange, not interaction design; MidiGenesis stores chords with tick start and duration rather than measure-relative placement, and does not export MusicXML harmony in this feature.
- Provenance / licence: W3C community group reference paraphrased; nothing copied.
- Design hypothesis: Harmony is a bar-positioned annotation layer separate from notes, so a lane that lists chords by bar and beat with symbol, numeral and bass matches how notation formats model it.
- Alternatives: Deriving displayed chords from the notes (rejected: a second authority; analysis is a separate feature).
- Test: tests/core_standalone/harmony_lane_check.cpp checkLane (positions and keys vs hand-computed bar/beat values with a meter change).
- Decision: MG-439: the harmony lane lists stored chords and key changes by bar and beat with symbol, Roman numeral (or unknown), length in beats, key in force and lock state; edits are addressed by identity-checked references and previewed before one-step commits.
- Informs: MG-439

**S573** David Meredith, Kjell Lemström, Geraint A. Wiggins (2002). *Algorithms for discovering repeated patterns in multidimensional representations of polyphonic music*. Journal of New Music Research 31(4), 321-345. DOI 10.1076/jnmr.31.4.321.14162; <https://doi.org/10.1076/jnmr.31.4.321.14162>. Accessed 2026-11-30; verification: bibliographic record (Crossref metadata fetched on 2026-11-30 (MG-440); no abstract in the record and the full text was not read)

- Claim (Title and bibliographic record only (Crossref)): Bibliographic record of a peer-reviewed article on algorithms that discover repeated patterns in multidimensional (point-set) representations of polyphonic music; no content beyond the title and venue is claimed.
- Method: Peer-reviewed journal article (record only).
- Limitations / opposing findings: Only the bibliographic record was verified; no claim is made about the algorithms, their results or their transformation classes. MidiGenesis does not discover patterns: it compares tagged occurrences with stored motif definitions.
- Provenance / licence: Cited only; no text read or copied; no PDF stored.
- Design hypothesis: Treating a motif occurrence as the stored pattern under one exact transformation (in a pitch-time representation) gives an exact, explainable relation and an honest 'unknown' when no transformation fits.
- Alternatives: Approximate similarity scores (rejected: would present guesses as relations); discovering untagged repetitions (non-goal of MG-440).
- Test: tests/core_standalone/motif_lane_check.cpp checkRelations (oracle = applied MG-033 transform), unknown cases.
- Decision: MG-440: relations are exact transformations in scale steps (same intervals with octave-free transposition, inversion, retrograde, retrograde inversion, integer augmentation/diminution, prefix fragments); everything else is labelled unknown with a reason.
- Informs: MG-440


**S430** Stuart K. Card, Thomas P. Moran, Allen Newell (1980). *The Keystroke-Level Model for User Performance Time with Interactive Systems*. Communications of the ACM 23(7), 396-410. DOI 10.1145/358886.358895; <https://doi.org/10.1145/358886.358895>. Accessed 2026-11-30; verification: abstract (Read the first page of the scanned article in the Carnegie Mellon University Newell archive (the publisher page returned HTTP 403)).

- Claim (Abstract and Section 1 'Introduction' (p. 396)): The keystroke-level model predicts the time an expert needs to perform a task with a given method by counting keystrokes and other low-level operations, adding mental preparation and system response, and summing operator times; heuristic rules place the mental operators; tested on 10 systems it had about 21 percent prediction error for individual tasks.
- Limitations / opposing findings: Predicts error-free expert execution only; says nothing about learning, errors, recall or satisfaction; operator values come from 1970s systems and the placement of mental operators is judgement.
- Provenance / licence: Read only; paraphrased, no text copied; no PDF stored in the repository.
- Decision: Hypothesis: a model prediction next to the measured software time makes interaction cost comparable across Round 3 redesigns without claiming human data. Alternative: report raw counts only. Test: scripts/ux_baseline.py recomputes the prediction from recorded gestures and fails when it is stale.
- Informs: MG-314

**S431** David Kieras (University of Michigan) (1993). *Using the Keystroke-Level Model to Estimate Execution Times*. University of Michigan tutorial notes (course mirror). No DOI; <https://www.cs.umd.edu/~golbeck/INST631/KSM.pdf>. Accessed 2026-11-30; verification: full text (Read pages 1-3 of the tutorial hosted on a University of Maryland course page (the author's own link timed out)).

- Claim (Section 'Operators and Times' (pp. 2-3)): Lists standard operators and times: K keystroke 0.12-1.2 s with 0.28 s recommended for most users and Shift or Control counted as a separate keystroke; P point with mouse 1.1 s; B press or release a mouse button 0.1 s, a click 0.2 s; H home hands between keyboard and mouse 0.4 s; M routine mental act about 1.2 s; W waiting for the system; choosing where M operators go is the hardest part.
- Limitations / opposing findings: Tutorial notes, not a peer-reviewed study; values are averages; the M placement rule used here (one per primary step) simplifies its heuristics.
- Provenance / licence: Read only; paraphrased, no text copied; no PDF stored in the repository.
- Decision: Hypothesis: K 0.28, P 1.1, B 0.1, H 0.4 and M 1.2 s with one M per primary step give a stable, explained prediction. Alternative: the Card et al. M value of 1.35 s (noted in the report). Test: the constants and their sources are printed in usability-baseline.md and recomputed by the checker.
- Informs: MG-314

**S432** The Qt Company (2026 (Qt 6.12 documentation)). *QTest Namespace (Qt Test)*. Qt documentation. No DOI; <https://doc.qt.io/qt-6/qtest.html>. Accessed 2026-11-30; verification: official page (Live retrieval of the reference page).

- Claim (Functions mouseClick, mouseDClick, keyClick, keyClicks, keySequence): mouseClick, mouseDClick, keyClick, keyClicks and keySequence simulate mouse clicks, double-clicks, single keys with modifiers, typed strings and key sequences on a widget or window; the click position defaults to the widget centre; individual press and release events need short delays to form a double-click, so mouseDClick is recommended.
- Limitations / opposing findings: Synthetic events skip pointer travel, OS input handling and human timing; the page is for Qt 6.12 while the build uses Qt 6.11 (same functions).
- Provenance / licence: Cited and paraphrased only.
- Decision: Hypothesis: driving the real menus, shortcuts and dialogs with QTest input counts clicks and keystrokes for the actual UI paths. Alternative: calling actions directly (rejected: bypasses menus and dialogs). Test: ux.usability_baseline reruns the replay and compares every count.
- Informs: MG-314

**S433** The Qt Company (2026 (Qt 6.12 documentation)). *QElapsedTimer Class*. Qt documentation. No DOI; <https://doc.qt.io/qt-6/qelapsedtimer.html>. Accessed 2026-11-30; verification: official page (Live retrieval of the reference page).

- Claim (Sections 'Reference Clocks', clockType() and isMonotonic()): QElapsedTimer measures elapsed time with the platform's monotonic reference clock where available, so it is not affected by changes of the wall clock, time zone or daylight saving; on Windows the listed clock is the performance counter, and since Qt 6.6 it is based on std::chrono::steady_clock; values are comparable only on the same machine and clock.
- Limitations / opposing findings: The page does not state a resolution for Windows and is inconsistent about the clock type it reports; timings still depend on host load.
- Provenance / licence: Cited and paraphrased only.
- Decision: Hypothesis: a monotonic per-run timer with min, median, max and standard deviation over 10 runs gives an honest software-time baseline. Alternative: a single run (rejected: no variance). Test: the checker recomputes the statistics from the samples and enforces only a 30 s ceiling per run.
- Informs: MG-314

**S434** Raluca Budiu (Nielsen Norman Group) (2017). *Quantitative vs. Qualitative Usability Testing*. Nielsen Norman Group articles (published 2017-10-01). No DOI; <https://www.nngroup.com/articles/quant-vs-qual/>. Accessed 2026-11-30; verification: official page (Live retrieval of the published article).

- Claim (Sections on definitions, goals, study conditions and metrics): Quantitative usability studies with participants measure how many and how much (task success, time on task, errors, satisfaction) under tightly controlled conditions with larger samples, mainly to benchmark against a previous version or a competitor; qualitative studies with few participants explain why problems occur; quantitative numbers need a reference point and do not explain causes.
- Limitations / opposing findings: Practitioner article about studies with people, which this project does not run (owner decision); it only defines what the scripted baseline is not.
- Provenance / licence: Read only; paraphrased, no text copied.
- Decision: Hypothesis: labelling the replay 'automated measurement - not user research' and listing what it cannot show prevents it being read as a usability study, while still giving a benchmark for later versions. Alternative: none (participant study out of scope). Test: the checker fails when the label is missing from the JSON or the Markdown.
- Informs: MG-314
### Round 3 provider privacy and isolation sources (MG-486..MG-489)

Added 2026-11-30 for the consent gate, payload inspector, context minimization and provider response isolation; Round 3 entries also record design hypothesis, alternatives and test. Feature notes: docs/lab/engineering/rounds/round3/research/.

**S435** Information Commissioner's Office (UK) (living document). *How should we obtain, record and manage consent?*. ico.org.uk UK GDPR guidance and resources. No DOI; <https://ico.org.uk/for-organisations/uk-gdpr-guidance-and-resources/lawful-basis/consent/how-should-we-obtain-record-and-manage-consent/>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-486 research)).

- Claim (Sections on granular and specific consent, recording consent, withdrawing consent, and refreshing consent): Consent must be specific and granular (separate opt-ins per purpose), cannot be assumed from silence, inactivity, pre-ticked boxes or default settings, must be recorded (who, when, what they were told), must be as easy to withdraw as to give, and processing stops as soon as possible after withdrawal; refreshing consent means asking again.
- Limitations / opposing findings: Regulator guidance on personal-data processing under UK GDPR, not a rule for software design; MidiGenesis uses it only as a design reference for affirmative, revocable, per-destination network consent. No compliance claim is made.
- Provenance / licence: Official guidance paraphrased; one short quotation at most; nothing copied.
- Design hypothesis: Musicians trust provider use more when consent is per destination and model, never implied by a status check or by reopening a project, and withdrawal takes effect immediately.
- Alternatives: Exempt status checks (rejected: they still contact the destination); let a re-grant reopen running chains (rejected: autonomous work could resume after a revoke without notice).
- Test: tests/qt/test_consent_gate.cpp everyEntryPointSendsNothingWithoutConsent, revocationIsFinalEvenAfterRegrant, resumeNeverReauthorizes, modelListingNeedsConsentUnderRequire.
- Decision: MG-486: one consent rule for every provider path including status checks and model listing (no assumed consent for 'harmless' actions); revocation permanently closes the affected chain; resume never grants or restores consent; the loopback exemption is an explicit, persisted user setting.
- Informs: MG-486


**S436** National Institute of Standards and Technology (2015). *Secure Hash Standard (SHS), FIPS PUB 180-4*. Federal Information Processing Standards Publication 180-4 (csrc.nist.gov). DOI 10.6028/NIST.FIPS.180-4; <https://csrc.nist.gov/pubs/fips/180-4/upd1/final>. Accessed 2026-11-30; verification: official page (One read-only page fetch of the publication page on 2026-11-30 (MG-487 research); the abstract was read, not the full PDF).

- Claim (Publication page, Abstract): The standard specifies hash algorithms that generate message digests; a digest lets a recipient detect whether a message changed after the digest was computed.
- Limitations / opposing findings: A digest detects change; it does not authenticate who produced the message and is not a signature. MidiGenesis binds a preview to a request inside one process, where no adversary can recompute the digest without also controlling the process.
- Provenance / licence: US government publication; paraphrased.
- Design hypothesis: Hashing the exact bytes after redaction guarantees that what the musician previewed is what is sent, including any later change of sharing toggles, model or destination.
- Alternatives: Re-render and compare text (rejected: a canonicalisation mismatch could hide changes); compare the request object instead of the body (rejected: builder differences would escape the check).
- Test: tests/qt/test_payload_inspector.cpp approvedPayloadIsSentByteForByte, changedPayloadIsRefused.
- Decision: MG-487: the payload inspector binds the approved preview to the SHA-256 digest of the exact wire body (and its destination); the adapter recomputes the digest of the body it is about to transmit and refuses with zero requests on any mismatch.
- Informs: MG-487


**S437** OWASP Gen AI Security Project (2025). *LLM02:2025 Sensitive Information Disclosure*. OWASP Top 10 for LLM Applications 2025 (genai.owasp.org). No DOI; <https://genai.owasp.org/llmrisk/llm022025-sensitive-information-disclosure/>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-487/MG-488 research)).

- Claim (Prevention and Mitigation Strategies: Sanitization; Access Controls; User Education and Transparency): Mitigations include data sanitization and minimization (redaction and pattern matching before processing, least-privilege access to data, limiting model access to external data) and user transparency (clear terms, opt-out, retention policies).
- Limitations / opposing findings: Generic guidance for LLM applications; focuses partly on training data, which MidiGenesis does not do; no measured effectiveness.
- Provenance / licence: OWASP content (CC BY-SA) paraphrased; nothing copied.
- Design hypothesis: Seeing the actual minimized payload and controlling what is shared reduces accidental disclosure of unreleased music and personal data.
- Alternatives: Rely on redaction alone without preview (rejected: users cannot see what leaves); send the whole project for better answers (rejected: not minimal).
- Test: tests/qt/test_payload_inspector.cpp noSecretsVisible; tests/unit/test_context_minimization.cpp.
- Decision: MG-487: show the musician the redacted wire payload, destination, retention disclosure and sharing toggles before sending; MG-488: share only the selected music, constraints and summaries, with wider context opt-in.
- Informs: MG-487, MG-488


**S438** Information Commissioner's Office (UK) (living document). *Principle (c): Data minimisation*. ico.org.uk UK GDPR guidance and resources (A guide to the data protection principles). No DOI; <https://ico.org.uk/for-organisations/uk-gdpr-guidance-and-resources/data-protection-principles/a-guide-to-the-data-protection-principles/data-minimisation/>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-488 research)).

- Claim (Key points; 'How do we decide what is adequate, relevant and limited?'): Data processed should be adequate, relevant and limited to what is necessary for the purpose; identify the minimum needed for the purpose, hold that and no more, decide necessity from a clear purpose, and review periodically.
- Limitations / opposing findings: Regulator guidance about personal data; unreleased music is not necessarily personal data, so it is used only as a design reference for sharing the minimum. No compliance claim is made.
- Provenance / licence: Official guidance paraphrased; nothing copied.
- Design hypothesis: Deciding what a task needs from its scope (selected tracks and bars) gives a minimal, explainable context that still lets a role do its job.
- Alternatives: Send the whole song summary every time (rejected: more than necessary for a scoped task); send nothing but the prompt (rejected: not adequate for musical work).
- Test: tests/unit/test_context_minimization.cpp onlySelectionShared, privateRegionsNeverShared, metadataNeverShared.
- Decision: MG-488: a provider request carries only the selected tracks and bars, their locks as constraints, a short summary of the rest only when the musician opts into wider context, never metadata, private tracks or regions, raw audio, files or paths.
- Informs: MG-488


**S439** OWASP Gen AI Security Project (2025). *LLM01:2025 Prompt Injection*. OWASP Top 10 for LLM Applications 2025 (genai.owasp.org). No DOI; <https://genai.owasp.org/llmrisk/llm01-prompt-injection/>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-489 research)).

- Claim (Prevention and Mitigation Strategies 1-7): Mitigations include constraining model behaviour, defining and validating output formats with deterministic code, input and output filtering, least privilege (privileged functions handled in code, not by the model), human approval for high-risk actions, segregating and labelling untrusted content, and adversarial testing; no method is fully foolproof.
- Limitations / opposing findings: Generic guidance without measured effectiveness; string filters are bypassable, so MidiGenesis treats them as one layer behind schema validation, tool allowlists, locks and user approval.
- Provenance / licence: OWASP content (CC BY-SA) paraphrased; nothing copied.
- Design hypothesis: Denying malformed, oversized, unexpected-tool and injection-marked responses before they reach musical code keeps a compromised or confused model from acting beyond proposing music for user review.
- Alternatives: Trust strict tool use and structured outputs alone (rejected: local models do not enforce schemas); an LLM-based injection classifier (rejected: needs another model call and is itself fallible).
- Test: tests/unit/test_response_isolation.cpp injectionDenied, unexpectedToolDenied.
- Decision: MG-489: all model text and tool arguments are untrusted data; deterministic bounded schema plus semantic validation; tools allowed only when offered in the request; injection markers in tool arguments and structured output are denied; nothing a model returns can change approvals, locks or provider settings.
- Informs: MG-489


**S440** OWASP Gen AI Security Project (2025). *LLM05:2025 Improper Output Handling*. OWASP Top 10 for LLM Applications 2025 (genai.owasp.org). No DOI; <https://genai.owasp.org/llmrisk/llm052025-improper-output-handling/>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-489 research)).

- Claim (Prevention and Mitigation Strategies (zero-trust approach, validation, encoding, monitoring)): Model output should be treated with zero trust, like input from any user: validated and sanitized before it reaches backend functions, encoded for its context, and monitored for anomalous patterns.
- Limitations / opposing findings: Web-oriented examples (XSS, SQL); MidiGenesis has no web or SQL sink for model text, so encoding items map to escaping in UI display and the musical validators.
- Provenance / licence: OWASP content (CC BY-SA) paraphrased; nothing copied.
- Design hypothesis: A single validating layer that every outbound path shares makes output handling uniform across Claude, local Qwen and future providers.
- Alternatives: Validate in each consumer (rejected: easy to forget a path).
- Test: tests/unit/test_response_isolation.cpp oversizedDenied, controlCharactersDenied; tests/qt/test_response_isolation_chain.cpp.
- Decision: MG-489: the outermost chain layer validates every response (size, shape, tool allowlist, schema, control and bidirectional-override characters) and returns a typed failure instead of the content; denials are audited by code only.
- Informs: MG-489


**S441** Anthropic (living document). *Mitigate jailbreaks and prompt injections*. platform.claude.com documentation. No DOI; <https://platform.claude.com/docs/en/test-and-evaluate/strengthen-guardrails/mitigate-jailbreaks>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-488/MG-489 research)).

- Claim (Sections 'Jailbreaks and direct prompt injection', 'Indirect prompt injection'): Distinguishes direct from indirect prompt injection; recommends delivering untrusted content in tool results or JSON-encoded, stating in the system prompt that such content is data, limiting access to sensitive data and actions (least privilege), screening tool outputs, and red-teaming with injected content.
- Limitations / opposing findings: Vendor guidance written for Claude; the screening pattern needs an extra model call, which MidiGenesis does not make; local models may behave differently.
- Provenance / licence: Official documentation paraphrased; nothing copied.
- Design hypothesis: Least privilege plus JSON-encoded context limits what a successful injection could reach or cause.
- Alternatives: Model-based screening call before each use (rejected: extra cost and latency, not deterministic).
- Test: tests/unit/test_context_minimization.cpp; tests/unit/test_response_isolation.cpp.
- Decision: MG-488: user-authored names and summaries are shared JSON-encoded and only when opted in; secrets and file access are never available to the model. MG-489: model output is screened deterministically and treated as data, never as instructions.
- Informs: MG-488, MG-489


**S442** Anthropic (living document). *Define tools*. platform.claude.com documentation. No DOI; <https://platform.claude.com/docs/en/agents-and-tools/tool-use/define-tools>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-489 research)).

- Claim (Sections 'Specifying client tools', 'Controlling Claude's output', 'Model responses with tools'): Client tools are declared in the request's tools parameter with a name (letters, digits, underscore, hyphen, 1-128 characters), description and JSON Schema input_schema; responses carry tool_use blocks with id, name and input; strict tool use can guarantee schema-valid inputs; the application should treat accompanying assistant text like any generated text and not rely on its formatting.
- Limitations / opposing findings: Describes the Claude API only; OpenAI-compatible local servers may not enforce schemas, which is why MidiGenesis validates every tool call itself.
- Provenance / licence: Official documentation paraphrased; nothing copied.
- Design hypothesis: The offered tool list is the allowlist; a call outside it is either a model error or an injection and must never run.
- Alternatives: Accept any registered MidiGenesis tool even if not offered (rejected: widens privilege beyond the task).
- Test: tests/unit/test_response_isolation.cpp unexpectedToolDenied, toolSchemaViolationDenied.
- Decision: MG-489: a tool call is accepted only when its name was offered in the same request and its input validates against that tool's schema; anything else is denied before musical code sees it.
- Informs: MG-489


**S443** T. Bray (Ed.), IETF (2017). *The JavaScript Object Notation (JSON) Data Interchange Format (RFC 8259)*. IETF RFC 8259 / STD 90. DOI 10.17487/RFC8259; <https://www.rfc-editor.org/rfc/rfc8259>. Accessed 2026-11-30; verification: full text (One read-only page fetch on 2026-11-30 (MG-489 research); sections 4, 8.1 and 9 were read).

- Claim (Sections 4 (Objects), 8.1 (Character Encoding), 9 (Parsers)): Implementations may limit the size of texts, nesting depth, number range and string length (section 9); duplicate object names make behaviour unpredictable (section 4); JSON exchanged between systems must be UTF-8 (section 8.1).
- Limitations / opposing findings: Defines the format, not security policy; the concrete limits are MidiGenesis design choices.
- Provenance / licence: IETF RFC; paraphrased.
- Design hypothesis: Bounded parsing prevents oversized or deeply nested model output from exhausting memory or confusing downstream code.
- Alternatives: Unbounded parsing (rejected: denial of service by an oversized answer).
- Test: tests/unit/test_response_isolation.cpp oversizedDenied, depthDenied.
- Decision: MG-489: response isolation enforces explicit limits on text size, tool-argument size, nesting depth, string length and array length, and rejects invalid UTF-8.
- Informs: MG-489


**S444** A. Wright, H. Andrews, B. Hutton (Eds.) (2022). *JSON Schema Validation: A Vocabulary for Structural Validation of JSON (draft 2020-12)*. json-schema.org (draft-bhutton-json-schema-validation-01). No DOI; <https://json-schema.org/draft/2020-12/json-schema-validation>. Accessed 2026-11-30; verification: full text (One read-only page fetch on 2026-11-30 (MG-489 research)).

- Claim (Sections 6.1-6.5): Defines bounding keywords such as maxLength (6.3.1), maxItems (6.4.1), maxProperties (6.5.1) and maximum (6.2.2), plus enum (6.1.2) and required (6.5.3); additionalProperties lives in the core specification.
- Limitations / opposing findings: MidiGenesis implements a documented subset of the vocabulary (MG-173 validator); unsupported keywords are refused by the provider schema check rather than ignored.
- Provenance / licence: Specification text paraphrased; nothing copied.
- Design hypothesis: Schema bounds plus global isolation limits make every accepted value finite and of the expected shape.
- Alternatives: Trust provider-side strict mode (rejected: not available on every provider).
- Test: tests/unit/test_response_isolation.cpp toolSchemaViolationDenied, structuredOutputValidated.
- Decision: MG-489: tool inputs and structured outputs are validated against the offered schema with the existing bounded validator, after the isolation size and depth limits.
- Informs: MG-489


### Round 3 keyboard, focus and naming sources (MG-527..MG-529)

Added 2026-11-30 for the keyboard action map, focus traversal and accessible naming. Feature notes: docs/lab/engineering/rounds/round3/research/.

**S490** Microsoft (2024 (page dated 2024-06-11)). *Access keys design guidelines (Windows apps)*. Microsoft Learn, Windows apps documentation. No DOI; <https://learn.microsoft.com/en-us/windows/apps/design/input/access-keys>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-527 research)).

- Claim (sections 'Overview', 'Set access key scope', 'Avoid access key collisions', 'Choose access keys'): An access key is Alt plus one or more alphanumeric keys; access keys may be scoped (a primary scope such as the menu bar and secondary scopes inside it) and may repeat across scopes. A collision is two elements in the same scope with the same key, and the system then processes only the first, so keys should be unique within a scope. Single-character keys, the command's first letter or a distinctive consonant, and well-known precedents (F for File) are recommended.
- Limitations / opposing findings: Written for WinUI/XAML access keys, not Qt menus; Qt maps '&' mnemonics to Alt+letter with comparable behaviour (S492). No user data in the page.
- Provenance / licence: Official documentation paraphrased; nothing copied.
- Design hypothesis: Unique access keys per scope make every menu command reachable with a short predictable key path.
- Alternatives: Arrow-key menu navigation only (works but slow and not discoverable); renaming the Tools menu (rejected: convention).
- Test: tests/gui/test_keyboard_action_map.cpp conflictKindsAreDetected, defaultMapHasNoConflictsAndKnownFixes, everyCriticalCommandReachable.
- Decision: MG-527: each menu-bar menu and each command inside a menu has an access key unique in its scope; duplicates are reported as conflicts; Transport moves to Alt+N so Tools keeps the conventional Alt+T.
- Informs: MG-527


**S491** Microsoft (2026 (page dated 2026-08-28)). *Keyboard accelerators (Windows apps)*. Microsoft Learn, Windows apps documentation. No DOI; <https://learn.microsoft.com/en-us/windows/apps/design/input/keyboard-accelerators>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-527 research)).

- Claim (sections 'Scoped accelerators', 'Resolving accelerators', 'Common Keyboard Accelerators'): Accelerators are app-wide or scoped to a region and fire only while focus is in that scope. When two accelerators share a key combination the first one found wins. Common accelerators include Ctrl+N (new item), Ctrl+Z undo, Ctrl+Y redo, Ctrl+S save, Ctrl+F find, F6 and Shift+F6 for the next and previous pane; apps should stay consistent with these.
- Limitations / opposing findings: WinUI guidance; the page does not list a Quit accelerator; consistency, not a usability measurement.
- Provenance / licence: Official documentation paraphrased; nothing copied.
- Design hypothesis: Explicit scopes plus overlap detection prevent silent first-match shadowing.
- Alternatives: Allow overlaps and rely on Qt's ambiguity signal (rejected: the user gets no feedback).
- Test: tests/gui/test_keyboard_action_map.cpp conflictKindsAreDetected, assignClearResetAndRefusals.
- Decision: MG-527: window and panel scopes in the action map; the same key in overlapping scopes is a conflict because only one command can win; conventional Ctrl keys kept; F6/Shift+F6 reserved for pane movement (MG-528).
- Informs: MG-527, MG-528


**S492** The Qt Company (living page (Qt 6.11)). *QShortcut Class (Qt 6)*. Qt documentation. No DOI; <https://doc.qt.io/qt-6/qshortcut.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-527 research)).

- Claim (Detailed Description; property 'context'; signal activatedAmbiguously()): A shortcut's context (Qt::ShortcutContext) decides when it may fire; the default is window scope. A completed key sequence that still matches more than one shortcut emits activatedAmbiguously() instead of activated(). An '&' in widget text creates an Alt+letter mnemonic ('&&' for a literal ampersand); Windows usually hides the underline until Alt is pressed.
- Limitations / opposing findings: API reference; behaviour of ambiguous matches seen by the user (nothing happens) is inferred from the signal contract.
- Provenance / licence: Qt documentation (GFDL) paraphrased; nothing copied.
- Design hypothesis: Detecting ambiguity at assignment time avoids keys that silently stop working.
- Alternatives: Handle activatedAmbiguously at run time (rejected: too late for the user).
- Test: tests/gui/test_keyboard_action_map.cpp assignClearResetAndRefusals.
- Decision: MG-527: panel shortcuts use WidgetWithChildrenShortcut and carry stable ids; duplicate keys in overlapping contexts are refused because an ambiguous key would do nothing.
- Informs: MG-527


**S493** The Qt Company (living page (Qt 6.11)). *QKeySequence Class (Qt 6)*. Qt documentation. No DOI; <https://doc.qt.io/qt-6/qkeysequence.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-527 research)).

- Claim (Detailed Description, 'Standard Shortcuts' table; enum SequenceFormat (NativeText, PortableText)): PortableText is the platform-neutral format meant for reading and writing files; NativeText is for display. Standard keys map to platform bindings, and the standard-shortcut table lists no Quit key for Windows (Ctrl+Q only on Apple, KDE and GNOME).
- Limitations / opposing findings: Living page; tables can change between Qt versions.
- Provenance / licence: Qt documentation (GFDL) paraphrased; nothing copied.
- Design hypothesis: Portable storage keeps bindings readable and stable across sessions and machines.
- Alternatives: Store key codes as integers (rejected: unreadable, layout dependent).
- Test: tests/gui/test_keyboard_action_map.cpp overridesPersistAndCorruptDataSkipped, defaultMapHasNoConflictsAndKnownFixes.
- Decision: MG-527: overrides stored as PortableText, displayed as NativeText; Quit gets an explicit Ctrl+Q because the Windows standard binding is empty.
- Informs: MG-527

**S494** The Qt Company (living page (Qt 6.11)). *Keyboard Focus in Widgets (Qt 6)*. Qt documentation. No DOI; <https://doc.qt.io/qt-6/focus.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-528 research)).

- Claim (sections 'Focus Motion' (Tab or Shift+Tab), 'The User Moves the Focus to This Window'): Tab and Shift+Tab move focus around a circular per-window list whose default order is widget construction order; QWidget::setTabOrder changes it. Most focusable widgets should take part in Tab focus; text editors that need to insert tabs are the noted exception. When a window regains focus, the widget that last had focus gets it back.
- Limitations / opposing findings: The page says nothing about visible focus indicators or compound widgets; behaviour of dynamically created children is inferred from 'construction order'.
- Provenance / licence: Qt documentation (GFDL) paraphrased; nothing copied.
- Design hypothesis: A live, region-based order stays logical when panels rebuild their controls.
- Alternatives: One-time QWidget::setTabOrder at build (rejected: rebuilt children are appended at the end of the chain).
- Test: tests/gui/test_focus_traversal.cpp tabCycleFollowsRegionOrder, noKeyboardTrapsInWindow.
- Decision: MG-528: the studio computes its Tab order live by region instead of relying on construction order, because panels rebuild children at run time; text editors move focus on Tab.
- Informs: MG-528


**S495** Microsoft (2026 (page dated 2026-11-10)). *Keyboard accessibility (Windows apps)*. Microsoft Learn, Windows apps documentation. No DOI; <https://learn.microsoft.com/en-us/windows/apps/design/accessibility/keyboard-accessibility>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-528 research)).

- Claim (sections 'Keyboard navigation among UI elements', 'Keyboard navigation between application panes with F6', 'An example of a visual state for a focus indicator'): Tab order defaults to insertion order and should match the visual reading order; divergence must be intentional and tested. F6 moves between major panes, Shift+F6 reverses, it must be implemented explicitly, and each F6 region should have an accessible name. Composite controls keep one tab stop and use arrow keys inside. Focusable custom controls must show a clear visual focus indicator.
- Limitations / opposing findings: WinUI guidance; Qt Widgets differ in mechanism. No measurement of how users perceive the order.
- Provenance / licence: Official documentation paraphrased; nothing copied.
- Design hypothesis: Region jumps plus a visual-order Tab path reduce keystrokes without hiding controls.
- Alternatives: Tab only (rejected: dozens of stops per panel); custom key per panel (kept: View > Panels from MG-527 complements F6).
- Test: tests/gui/test_focus_traversal.cpp f6CyclesRegions, canvasesShowFocusOutline.
- Decision: MG-528: named regions in visual order, F6/Shift+F6 commands, item views leave on Tab and navigate with arrows, and the custom canvases draw a 2 px focus outline.
- Informs: MG-528

**S496** Microsoft (2026 (page dated 2026-08-29)). *Expose basic accessibility information (Windows apps)*. Microsoft Learn, Windows apps documentation. No DOI; <https://learn.microsoft.com/en-us/windows/apps/design/accessibility/basic-accessibility-information>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-529 research)).

- Claim (sections 'Accessible name', 'Role and value' (note on repeating role terms), 'Accessible description (optional)', 'Accessible names from dynamic data'): Every element that conveys meaning or supports interaction needs an accessible name; buttons take it from visible text and image-only buttons need an explicit text equivalent of the action. Names must not repeat the role or type, because screen readers append the control type. The name is the short primary identifier; extra context belongs in the description, read on demand. Names produced from dynamic data must be checked after the data is bound.
- Limitations / opposing findings: WinUI/XAML guidance; Qt Widgets reach UI Automation through Qt's own bridge. No measurement of comprehension.
- Provenance / licence: Official documentation paraphrased; nothing copied.
- Design hypothesis: Short, unique, type-free names plus descriptions for context make each control identifiable by ear.
- Alternatives: Keep fixed captions as names (rejected: hides the status); put everything in the name (rejected: long, repetitive announcements).
- Test: tests/gui/test_accessible_naming.cpp plantedDefectsAreReported, windowScanHasNoDefects, statusLabelsSpeakTheirText, trackRowsAreSpoken.
- Decision: MG-529: the scan requires a non-empty, letter-bearing name that does not end with the control type; status captions move to the description so the live text is the name; track rows get spoken descriptions built from the song data.
- Informs: MG-529


**S497** The Qt Company (living page (Qt 6.11)). *QWidget Class: accessibleName and accessibleDescription (Qt 6)*. Qt documentation. No DOI; <https://doc.qt.io/qt-6/qwidget.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-529 research); only the accessibleName, accessibleDescription and focusPolicy entries were read).

- Claim (Property Documentation: accessibleName, accessibleDescription): accessibleName is the primary name assistive technology announces and must be set when the widget shows no text; it is empty by default. accessibleDescription conveys what the widget does, adds context to a short name and falls back to the tool tip when empty.
- Limitations / opposing findings: Property reference; how Qt combines the property with visible text for each widget type is defined by QAccessible interfaces, which the scan reads directly instead of assuming.
- Provenance / licence: Qt documentation (GFDL) paraphrased; nothing copied.
- Design hypothesis: Reading the exposed name rather than the property avoids false passes and false failures.
- Alternatives: Property-only checks as in the MG-119 smoke (kept as a subset).
- Test: tests/gui/test_accessible_naming.cpp plantedDefectsAreReported (label.hidden); tests/gui/test_studio.cpp accessibilitySmoke.
- Decision: MG-529: an explicit accessibleName on a text label replaces its text, so the label naming policy moves captions into accessibleDescription; the scan judges QAccessibleInterface::text(Name), the value actually exposed.
- Informs: MG-529
### Round 3 layered editing sources (MG-411..MG-415)

Added 2026-11-30 for layered multi-track rendering, ghost notes, focus mode, explicit multi-track editing and overlap selection; feature notes: docs/lab/engineering/rounds/round3/research/.

**S501** Apple Inc. (2018 (Logic Pro X 10.4 help, still published)). *Logic Pro User Guide: View multiple MIDI regions in the Piano Roll Editor*. Apple Logic Pro User Guide (official help). No DOI; <https://help.apple.com/logicpro/mac/10.4/en.lproj/lgcpa8ff98b7.html>. Accessed 2026-11-30; verification: official page (Read-only fetch of the help page on 2026-11-30 (MG-411); the current support.apple.com page lists the same topic but its body did not render to automated retrieval.).

- Claim (Page 'View multiple MIDI regions in the Piano Roll Editor' (whole page: showing several regions, help tag, region start lines, single-region view)): Notes from several MIDI regions can be shown at once in the Piano Roll (by selecting several regions or by link modes for a folder or project); notes from different regions can be selected and edited together; a help tag reports the number of selected events and the number of regions they come from; each region's start is marked by a vertical line in the region colour; double-clicking a note temporarily shows only that note's region.
- Method: Vendor product documentation (behaviour description).
- Limitations / opposing findings: Version 10.4 help page; the current guide body was not retrievable automatically; product documentation of one commercial DAW, not usability evidence; no UI copied.
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Design hypothesis: Musicians expect several tracks' notes in one roll with per-track colour identity, and a visible count of how many notes from how many tracks an action affects.
- Alternatives: One roll per track; merged roll without track identity.
- Test: core.pianoroll_multitrack (every visible track drawn with identity; layer order); MG-414 scope summary counts notes per track.
- Decision: The layered roll draws all visible tracks together with track identity recoverable for every drawn note; bulk edits show the number of notes and tracks in scope (MG-414).
- Informs: MG-411, MG-414

**S500** Image-Line Software (2026 (FL Studio online manual, current)). *FL Studio Online Manual: Piano roll (Ghost Notes, Ghost Note Menu, Editable ghosts option)*. FL Studio Online Manual (official). No DOI; <https://www.image-line.com/fl-studio-learning/fl-studio-online-manual/html/pianoroll.htm>. Accessed 2026-11-30; verification: official page (Read-only fetch of the manual page on 2026-11-30 (MG-412).).

- Claim (Sections 'Piano roll Controls', 'Using the Piano roll', 'Ghost Notes', 'Ghost Note Menu (Icon)'): The piano roll shows ghost notes from other channels of the pattern and from overlapping pattern clips; in-pattern ghosts are drawn as solid blocks and out-of-pattern ghosts as open blocks; a toolbar control chooses which channels, tracks or clips show ghosts (show all/none); a dedicated gesture on a ghost note switches to the channel that owns it; an 'Editable ghosts' option, off unless chosen, lets ghost notes be edited like normal notes.
- Method: Vendor product documentation (behaviour description).
- Limitations / opposing findings: Product documentation of one commercial DAW; describes behaviour, not usability evidence; no UI copied; the editable-ghosts option is a counter-example to our focus rule and is recorded as a rejected alternative.
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Design hypothesis: Context notes from other tracks help orientation, but editing them should require an explicit choice; a quick way to identify (and switch to) a ghost's track reduces mode errors.
- Alternatives: Editable ghosts in focus mode (rejected: violates MG-412 acceptance); hiding ghosts entirely (that is layer visibility, MG-409).
- Test: core.pianoroll_ghosts: focus hit tests never return context candidates; inspection marks ghosts context and not editable; ghost outline pass and dimming option.
- Decision: Ghosts are context only in focus mode (never editable hit-test candidates); an inspection hit test identifies a ghost's track; dimming is optional with a visibility floor; outlines are drawn after all ghost fills so overlaps stay distinguishable.
- Informs: MG-412, MG-413

**S502** The Qt Company (2026 (Qt 6 documentation, current)). *QUndoCommand Class (Qt 6): command compression (id, mergeWith) and pushing commands*. Qt documentation. No DOI; <https://doc.qt.io/qt-6/qundocommand.html>. Accessed 2026-11-30; verification: official page (Read-only fetch of the class reference on 2026-11-30 (MG-413).).

- Claim (Detailed Description (command compression, macros, stack ownership); Member Function Documentation: id(), mergeWith(), isObsolete()): Undo commands represent single user actions pushed onto an undo stack that owns them; pushing after an undo discards the undone commands; consecutive commands with the same non-negative id may be merged by mergeWith so that undoing the merged command equals undoing both; several commands can be grouped as a macro; obsolete commands are removed on push.
- Method: Vendor API documentation.
- Limitations / opposing findings: Describes Qt's undo framework mechanics, not a usability finding; MidiGenesis uses its own snapshot undo (StudioDocument/UndoHistory) and later the workspace revision path.
- Provenance / licence: Cited and paraphrased only; no documentation text or code copied.
- Design hypothesis: An edit should be recorded once per completed user action; continuous pointer movement belongs to transient view state, not to the undo history, so no merging of per-move commands is needed.
- Alternatives: Write on every mouse move and merge undo commands (rejected: document writes per pointer event, violates the Round 3 rule).
- Test: core.pianoroll_focus (50 moves -> one edit result); test_layered_roll_focus (one document change and one undo step per drag; exact undo).
- Decision: The gesture controller keeps drag state transient and emits one NoteEdit on release; the sink applies it as one undoable document step labelled with the action and counts.
- Informs: MG-413, MG-414

**S504** Page Laubheimer (Nielsen Norman Group) (2019). *Modes in User Interfaces: When They Help and When They Hurt Users*. nngroup.com article. No DOI; <https://www.nngroup.com/articles/modes/>. Accessed 2026-11-30; verification: official page (Read-only fetch of the article on 2026-11-30 (MG-413).).

- Claim (Sections Definition; Common Mode Errors and Usability Problems; Discoverability Problems and Modes; Summary (recommendations on mode indicators, labels, constructive messages, quasimodes)): A mode makes the same input produce different results depending on system state; mode slips happen when users lose track of the active mode; recommendations include at least two visible indicators of the active mode, clear naming and labels, avoiding modes where errors are costly, constructive messages when input seems intended for another mode, sparing use of confirmations, and quasimodes (held keys) as a way to avoid slips at some cost in discoverability.
- Method: Practitioner guidance article synthesising usability observations.
- Limitations / opposing findings: Expert guidance, not a controlled study of music editors; recommendations are general.
- Provenance / licence: Cited and paraphrased only.
- Design hypothesis: Focus and multi-track editing are modes; showing the mode and scope in text and visuals, and explaining refused input, reduces edits applied to the wrong tracks.
- Alternatives: Silent refusal of input on context notes; implicit multi-track editing by selection.
- Test: test_layered_roll_focus: status/accessible text names the mode and active track; context click yields a message naming the owning track. MG-414: scope summary shown before bulk edits.
- Decision: The roll states the mode and target tracks as text in addition to the visual foreground/ghost cue; refused gestures explain why and how to proceed; multi-track editing requires an explicit switch and a shown scope.
- Informs: MG-413, MG-414

**S505** Page Laubheimer (Nielsen Norman Group) (2015). *Preventing User Errors: Avoiding Conscious Mistakes*. nngroup.com article. No DOI; <https://www.nngroup.com/articles/user-mistakes/>. Accessed 2026-11-30; verification: official page (Read-only fetch of the article on 2026-11-30 (MG-414).).

- Claim (Sections The 2 Gulfs; Preview Results; Preventing Both Mistakes and Slips (Remove Memory Burdens, Confirm Before Destructive Actions, Support Undo, Warn Before Errors Are Made)): Mistakes arise when the user's mental model does not match the system and users cannot see how actions change state; recommended remedies include previewing results before committing, confirming consequential or destructive actions with specifically labelled controls while avoiding overuse of confirmations (which trains users to dismiss them), supporting undo as a safety net, and warning before errors are made.
- Method: Practitioner guidance article synthesising usability observations.
- Limitations / opposing findings: Expert guidance, not a controlled study of music editors; it does not prescribe how often a scope confirmation should be requested.
- Provenance / licence: Cited and paraphrased only.
- Design hypothesis: Showing the multi-track scope (tracks in and out, with reasons) and confirming it once per scope before the first bulk edit, plus exact undo, reduces unintended edits to other tracks without confirmation fatigue.
- Alternatives: Confirm every bulk edit (confirmation fatigue); no confirmation and rely on undo only (scope not visible before acting).
- Test: core.pianoroll_multiedit (unconfirmed bulk edits refused; confirmation bound to scope token; exact undo); test_layered_roll_multiedit (banner text, Enter confirms, undo exact).
- Decision: Multi-track mode shows a scope description at all times; the first edit touching more than one track requires confirming the current scope; any scope change requires re-confirmation; every applied edit is one exact undo step.
- Informs: MG-414, MG-415, MG-438

**S503** W3C Web Accessibility Initiative (ARIA Authoring Practices Task Force) (2024 (APG, current)). *WAI-ARIA Authoring Practices Guide: Listbox Pattern (Keyboard Interaction)*. W3C WAI ARIA Authoring Practices Guide. No DOI; <https://www.w3.org/WAI/ARIA/apg/patterns/listbox/>. Accessed 2026-11-30; verification: official page (Read-only fetch of the pattern page on 2026-11-30 (MG-415).).

- Claim (Section Keyboard Interaction: single-select listbox (focus on entry, Down/Up Arrow, Home/End, type-ahead, selection follows focus)): For a single-select listbox, focus enters on the selected option or the first option; Down/Up Arrow move focus to the next/previous option; Home/End (optional, recommended for longer lists) move to the first/last option; type-ahead is recommended; selection may optionally follow focus, which can help in some situations and hurt accessibility in others.
- Method: Normative-style authoring guidance from the W3C accessibility working group.
- Limitations / opposing findings: Web (ARIA) guidance applied to a native desktop list as a design target, not a conformance claim; no screen-reader test was performed for this feature.
- Provenance / licence: Cited and paraphrased only.
- Design hypothesis: A pick list for overlapping notes that follows the familiar listbox keyboard model (arrows, Home/End, Enter to choose, Escape to cancel) is operable without a mouse and predictable for keyboard and assistive-technology users.
- Alternatives: Context menu (modal popup); selection following focus (would change the note selection while browsing the list).
- Test: core.pianoroll_overlap (cycling with wrap, first/last, accept/cancel); test_layered_roll_overlap (keyboard-only workflow on the widget, focus return).
- Decision: The overlap pick list is a focusable single-select list named 'Overlapping notes'; arrows and Tab cycle (with wrap), Home/End jump, Enter picks, Escape cancels; selection does not follow focus - the note selection changes only on Enter or click.
- Informs: MG-415

### Round 3 provider ledger, audit and transcript sources (MG-485, MG-490..MG-493)

**S530** SQLite project (D. R. Hipp et al.) (living document). *Partial Indexes*. sqlite.org. No DOI; <https://www.sqlite.org/partialindex.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-485 research)).

- Claim (Sections 2 (Creating Partial Indexes), 2.1 (Unique Partial Indexes), 4 (Supported Versions)): A partial index is a CREATE INDEX with a WHERE clause that indexes only the rows for which the expression is true; a UNIQUE partial index enforces uniqueness only among those rows. Partial indexes exist since SQLite 3.8.0; the WHERE expression may not use subqueries, other tables, non-deterministic functions or bound parameters.
- Limitations / opposing findings: Living document; describes the engine, not the MidiGenesis schema. Files with partial indexes cannot be read by SQLite before 3.8.0 (the workspace already requires 3.37.0).
- Provenance / licence: SQLite documentation (public domain) paraphrased; nothing copied.
- Design hypothesis: Uniqueness enforced by the engine survives bugs in any single code path and concurrent writers.
- Alternatives: Application-only uniqueness (kept as well, for the in-memory store); a separate table per budget kind (rejected: duplicates the limit columns).
- Test: tests/scripts/test_workspace_schema.py test_provider_budget_constraints (duplicate session label, duplicate role budget).
- Decision: MG-485: migration 0002 enforces one session budget per session label (UNIQUE partial index WHERE kind = 'session') and one role budget per role in a session (UNIQUE partial index WHERE kind = 'role') in the database itself, in addition to the ledger's own checks.
- Informs: MG-485


**S531** Anthropic (living document). *Rate limits (Claude Platform documentation)*. platform.claude.com. No DOI; <https://platform.claude.com/docs/en/api/rate-limits>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-485 and MG-493 research)).

- Claim (About rate limits; Spend limits (Reaching your spend cap, Setting your own spend limit); Rate limits; Response headers (retry-after)): Organizations have monthly spend limits and rate limits measured in requests, input tokens and output tokens per minute; exceeding a rate limit returns HTTP 429, with a retry-after header when there is one; reaching the tier spend cap also returns 429 (rate_limit_error, error_code enforced_spend_limit_reached) without retry-after, and retrying fails until access resumes; a user-set spend limit returns 400; output-token limits count actual tokens, not max_tokens.
- Limitations / opposing findings: Living vendor document about the Claude API only; local OpenAI-compatible servers have their own (or no) limits. Provider-side limits are enforced after the fact and per organization, not per MidiGenesis session.
- Provenance / licence: Vendor documentation paraphrased; nothing copied.
- Design hypothesis: A conservative local reservation in the dimensions the provider meters keeps the musician's own limit binding even though the provider enforces its limits only per organization and after the fact.
- Alternatives: Relying on provider limits alone (rejected: they are organization-wide and monthly, not the musician's per-session ceiling); reserving expected rather than worst-case output (rejected: admits overspend under concurrency).
- Test: tests/core_standalone/provider_budget_check.cpp checkConcurrentSessionLimit and checkRoleAndDimensions.
- Decision: MG-485: the workspace ledger counts the same three dimensions (requests, input tokens, output tokens) plus user-priced cost, and reserves the worst case (max output tokens) locally before sending so a local limit cannot be crossed by racing calls. MG-493: rate-limit (429), spend (429 spend cap or 400 user limit) and overload conditions pause the work for a manual decision; no automatic retry, account switch or remote fallback.
- Informs: MG-485, MG-493


**S532** OWASP Foundation, Cheat Sheet Series contributors (living document). *Logging Cheat Sheet (OWASP Cheat Sheet Series)*. cheatsheetseries.owasp.org. No DOI; <https://cheatsheetseries.owasp.org/cheatsheets/Logging_Cheat_Sheet.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-490 research)).

- Claim (Design, implementation, and testing: Event attributes; Data to exclude. Deployment and operation: Protection. Attacks on Logs: Integrity): Application event logs should record when, where, who and what for each event (timestamps and an interaction identifier, application and code location, identity, event type and description). Session identifiers, access tokens, passwords, encryption keys and sensitive personal data should usually not be logged directly; remove, mask, hash or encrypt them instead. Logs at rest need protection against tampering and deletion, and access to them should be restricted.
- Limitations / opposing findings: General web-application guidance, not specific to AI provider calls or desktop applications; a local database file is not tamper-proof against a user with file access.
- Provenance / licence: OWASP content (CC BY-SA) paraphrased; nothing copied.
- Design hypothesis: Fingerprints plus identity fields give durable provenance for every AI contribution without retaining anything sensitive.
- Alternatives: Storing redacted request and answer text in the audit (rejected: that is a transcript, opt-in and encrypted under MG-491); keeping audit only in memory (rejected: lost on restart).
- Test: tests/core_standalone/provider_audit_check.cpp (no marker text, validation refusals); tests/workspace_qt/test_provider_audit_sqlite.cpp (no marker bytes in the database files).
- Decision: MG-490: the workspace audit row records when (created_at), where (provider, kind, model, profile id), who (session label, role) and what (outcome, failure code, usage, fingerprints) for each provider exchange. Prompts, answers, tool arguments, keys, e-mail and paths are never stored; content is represented only by SHA-256 fingerprints. Rows are append-only through the application, with RESTRICT foreign keys.
- Informs: MG-490


**S533** Microsoft (living document). *CryptUnprotectData function (dpapi.h)*. learn.microsoft.com (Win32 API reference). No DOI; <https://learn.microsoft.com/en-us/windows/win32/api/dpapi/nf-dpapi-cryptunprotectdata>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-491 research)).

- Claim (Parameters (pOptionalEntropy, dwFlags), Return value, Remarks): CryptUnprotectData decrypts a DATA_BLOB and checks its integrity; usually only a user with the same logon credentials, on the same computer, can decrypt. If optional entropy was used to encrypt, the same entropy must be supplied to decrypt. It returns FALSE on failure. CRYPTPROTECT_UI_FORBIDDEN makes any UI requirement fail instead of prompting. The output buffer must be freed with LocalFree and sensitive data cleared with SecureZeroMemory. Tampering may be reported with varying error codes, and in some cases the call may succeed with corrupted output, so an application-level integrity check is advised.
- Limitations / opposing findings: Living vendor reference; the prompt-structure flow is deprecated (not used here). Behaviour across roaming profiles and domain recovery is described only on the CryptProtectData page (S454).
- Provenance / licence: Microsoft documentation paraphrased; nothing copied.
- Design hypothesis: Integrity checks above DPAPI turn the documented 'may succeed with corrupted output' case into a clean refusal.
- Alternatives: Relying on DPAPI's own MAC only (rejected per the vendor's remark); a custom key in Credential Manager (rejected: more key management for no gain on one local user).
- Test: tests/qt/test_transcript_dpapi.cpp dpapiRoundTripAndForeignContexts; tests/core_standalone/transcript_vault_check.cpp (scheme, integrity, format).
- Decision: MG-491: DpapiTranscriptCipher passes an application entropy and CRYPTPROTECT_UI_FORBIDDEN, zeroes and frees output buffers, and treats any failure as an error that yields no text. The vault stores the ciphertext SHA-256 and checks it before decrypting, and requires a magic header and valid JSON after decrypting.
- Informs: MG-491


**S534** SQLite project (D. R. Hipp et al.) (living document). *PRAGMA secure_delete (SQLite pragma statements)*. sqlite.org. No DOI; <https://www.sqlite.org/pragma.html#pragma_secure_delete>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-491 research)).

- Claim (PRAGMA secure_delete): With secure_delete on, SQLite overwrites deleted content with zeros; the default is normally off, which leaves forensic traces. Applications that want no traces should enable it before deleting or updating, or run VACUUM afterwards. FAST mode zeroes b-tree pages but can leave traces on freelist pages. The setting does not scrub virtual-table shadow tables.
- Limitations / opposing findings: Living document; the section does not discuss WAL frames or backups, so copies there are treated as residual risk.
- Provenance / licence: SQLite documentation (public domain) paraphrased; nothing copied.
- Design hypothesis: With secure_delete on, a deleted transcript's ciphertext no longer appears in the closed database file.
- Alternatives: VACUUM after each deletion (rejected: rewrites the whole file); FAST mode (rejected: freelist traces).
- Test: tests/qt/test_transcript_dpapi.cpp vaultOnWorkspaceFile (ciphertext slice absent from the files after delete and close).
- Decision: MG-491: the workspace adapter enables secure_delete = ON on every connection and reads it back; deleting a transcript also overwrites its ciphertext with zeros before removing the row. Residual copies in not-yet-checkpointed WAL frames, backups and exports are documented limits.
- Informs: MG-491

### Round 3 workspace bridge sources (MG-327..MG-331)

**S520** Martin Fowler (with David Rice) (2002 (catalog page, living)). *Optimistic Offline Lock (Patterns of Enterprise Application Architecture catalog)*. martinfowler.com, P of EAA catalog. No DOI; <https://martinfowler.com/eaaCatalog/optimisticOfflineLock.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-327 research); the catalog page summary only, not the book chapter.).

- Claim (Catalog entry summary (the page has no subsections; chapter 16 of the book is referenced, not read)): Concurrent business transactions that span several system transactions risk lost updates; the pattern validates before commit that no other session changed the data, rolls back on conflict, and keeps the business transaction consistent when validation and update run in one system transaction; it suits low-conflict workloads, unlike a pessimistic lock.
- Limitations / opposing findings: Catalog summary only; no version-field mechanics or conflict-rate data on the page; written for enterprise database applications, not music editing.
- Provenance / licence: Paraphrased from the public catalog page; nothing copied or committed.
- Design hypothesis: Every studio gesture and every approval carries the revision token it was prepared against and is validated inside the single write transaction, so a moved head is refused instead of overwritten.
- Alternatives: Last writer wins (rejected: silent overwrite); pessimistic per-edit locking (rejected: the project lock already admits one writer process).
- Test: tests/core_standalone/workspace_document_bridge_check.cpp checkSharedStaleAndLockTable
- Decision: MG-327: the document bridge passes the observed or proposal base token unchanged to compare-and-commit; stale requests are refused with ws.service.stale and the head is unchanged.
- Informs: MG-327, MG-366

**S521** The Qt Company (living document (Qt 6)). *QUndoStack Class (Qt 6)*. doc.qt.io. No DOI; <https://doc.qt.io/qt-6/qundostack.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-327 research).).

- Claim (Detailed Description; 'Clean State'; push(); cleanIndex()): An undo stack holds command objects and an index of the next command to redo; push executes the command and, when commands were undone before, deletes them so the new command is on top; a clean index marks the saved state and may become unreachable after such deletion.
- Limitations / opposing findings: Describes Qt's in-memory command stack; it does not address persistent or append-only history.
- Provenance / licence: Qt documentation paraphrased; nothing copied or committed.
- Design hypothesis: Keep the familiar undo/redo semantics (a new edit clears redo) while the persistent workspace history stays append-only: undo and redo append versions equal to their targets.
- Alternatives: Move the branch head back (rejected: rewrites history); keep QUndoStack of score copies (rejected: a second mutable authority).
- Test: tests/core_standalone/workspace_document_bridge_check.cpp checkUndoRedo
- Decision: MG-327: DocumentBridge keeps in-session undo and redo lists of revision ids; undo/redo commit restore versions of kinds undo and redo; a new edit clears redo.
- Informs: MG-327

**S523** R. Fielding, M. Nottingham, J. Reschke (IETF) (2022). *RFC 9110 HTTP Semantics, section 13.1.1 If-Match*. IETF RFC 9110. No DOI; <https://www.rfc-editor.org/rfc/rfc9110.html#name-if-match>. Accessed 2026-11-30; verification: full text (Read-only fetch of the RFC text on 2026-11-30 (MG-327/MG-329 research); section 13.1.1 read.).

- Claim (Section 13.1.1 If-Match; Section 13.2.2 precedence): If-Match makes a state-changing request conditional on the current representation's entity tag so parallel agents do not overwrite each other's changes (lost updates); the server must use strong comparison and must not perform the method when the condition is false, typically answering 412.
- Limitations / opposing findings: HTTP semantics for web resources; the workspace is local and uses revision tokens and content hashes rather than entity tags. Same document as S084 (DOI 10.17487/RFC9110), registered separately for a different section.
- Provenance / licence: IETF RFC text paraphrased; nothing copied.
- Design hypothesis: A precondition on the exact revision (and for workbench acceptance on the exact preview content hash) prevents lost updates and guarantees that what was previewed is what is accepted.
- Alternatives: Weak comparison by score similarity (rejected: a changed version must block the request).
- Test: tests/core_standalone/workspace_document_bridge_check.cpp; tests/core_standalone/workspace_workbench_bridge_check.cpp
- Decision: MG-327/MG-329: approvals and acceptances are conditional on the base token (strong equality); on mismatch nothing is written.
- Informs: MG-327, MG-329

**S522** Microsoft (LSP maintainers) (2022 (3.17, living page)). *Language Server Protocol Specification 3.17, Text Document Synchronization*. microsoft.github.io/language-server-protocol. No DOI; <https://microsoft.github.io/language-server-protocol/specifications/lsp/3.17/specification/>. Accessed 2026-11-30; verification: official page (Two read-only fetches of the specification page on 2026-11-30 (MG-328 research).).

- Claim (VersionedTextDocumentIdentifier; Text Document Synchronization: DidOpenTextDocument, DidSaveTextDocument notifications): A versioned text document identifier carries a version that increases after each change including undo and redo; once a document is opened its content is managed by the client and the server must not read the document's content from its URI; a separate save notification marks the saved state.
- Limitations / opposing findings: Editor-to-language-server protocol; it does not address compiling music or persistent histories; MidiGenesis implements no LSP.
- Provenance / licence: Specification paraphrased; nothing copied or committed.
- Design hypothesis: Keeping the editor's unsaved text as a draft owned by the editor, separate from the accepted plan, avoids confusing work in progress with the plan the song was compiled from.
- Alternatives: Compile on each change (destructive and noisy); store the editor text as the accepted plan (loses the distinction).
- Test: tests/core_standalone/workspace_plan_bridge_check.cpp checkDrafts; tests/gui/test_mgl_workspace.cpp
- Decision: MG-328: editor source is saved only as a checkpoint draft (mg.studio.drafts/1, key mgl.source); the accepted plan changes only through an explicit compile.
- Informs: MG-328

**S524** The Qt Company (living document (Qt 6)). *Model/View Programming (Qt 6)*. doc.qt.io. No DOI; <https://doc.qt.io/qt-6/model-view-programming.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-330 research).).

- Claim (Introduction to Model/View Programming; 'The model/view architecture'; 'Using models and views'): Qt's model/view architecture separates how data is stored from how it is presented: a model is the interface to the data source, views obtain data through it, several views can share one model and are kept consistent through signals.
- Limitations / opposing findings: Describes Qt item models and views; the composer session uses a QObject service with a change signal rather than a QAbstractItemModel.
- Provenance / licence: Qt documentation paraphrased; nothing copied or committed.
- Design hypothesis: Moving session state out of the panel into a service that outlives views lets panels be closed, recreated or duplicated without losing tasks or proposals.
- Alternatives: Keep state in the panel and hide instead of destroy (state still dies with the panel and cannot survive a workspace reopen).
- Test: tests/gui/test_session_workspace.cpp panelRecreationKeepsSession
- Decision: MG-330: ComposerSessionService owns the coordinator, state, run and status; ComposerSessionPanel is a view connected to its updated() signal.
- Informs: MG-330

**S525** Model Context Protocol project (Linux Foundation) (2026 (revision 2026-07-28)). *Model Context Protocol specification 2026-07-28: Server Tools*. modelcontextprotocol.io specification. No DOI; <https://modelcontextprotocol.io/specification/2026-07-28/server/tools>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-331 research).).

- Claim ('User Interaction Model' warning; 'Stateful Tools' (authorization, opacity); 'Security Considerations'): Tools are model-controlled, so a human should be able to deny invocations and confirm operations; a state handle is a name, not a capability, and authorization must be validated on every call; servers must validate all tool inputs, implement access controls, rate limit invocations and sanitize outputs.
- Limitations / opposing findings: Protocol guidance for MCP servers and clients; it does not prescribe MidiGenesis' grant model or music storage.
- Provenance / licence: Specification paraphrased; nothing copied or committed.
- Design hypothesis: An assistant connected over MCP should only read and submit candidates through validated, closed inputs, with the host binding its identity and the person approving in the studio.
- Alternatives: Exposing approve or commit tools to the assistant (removes the human from the loop); accepting caller-supplied identity (impersonation).
- Test: tests/core_standalone/mcp_song_workspace_check.cpp
- Decision: MG-331: song.read/info/history (score.read) and song.propose (candidate.write, draft-branch candidate only); no approve/commit/lock tools; identity bound by the host; closed input schemas; existing audit and quotas apply.
- Informs: MG-331

### Round 3 playback sources (MG-517..MG-520)

**S540** European Broadcasting Union (EBU), PLOUD drafting group (2023). *Loudness Metering: 'EBU Mode' metering to supplement EBU R 128 loudness normalization (Tech 3341 v4)*. EBU Tech 3341, Geneva, November 2023. No DOI; <https://tech.ebu.ch/docs/tech/tech3341.pdf>. Accessed 2026-11-30; verification: full text (One read-only fetch of the public PDF on 2026-11-30 (MG-517 research); sections 2.1-2.9 read; the PDF was not committed).

- Claim (Section 2.2 Integration - times and methods, meter ballistics; 2.8 Display requirements; 2.9 Calibration and Table 1): Momentary loudness uses a 0.4 s sliding window and short-term loudness a 3 s window. The update rate for live meters must be at least 10 Hz. No further attack or release slowdown is applied in EBU Mode, and a meter using other parameters must say clearly that EBU Mode is not in effect. Calibration uses a 1 kHz stereo sine at -18 dBFS peak.
- Limitations / opposing findings: Specifies loudness (LUFS) meters; the MidiGenesis meters are sample peak/RMS level meters and do not claim EBU Mode compliance.
- Provenance / licence: EBU technical publication, paraphrased; nothing copied or committed.
- Design hypothesis: No ballistics means every shown value was measured; a 10 Hz refresh meets the live-meter update rate.
- Alternatives: LUFS meter (deferred); decaying peak ballistics (rejected: values that were never measured).
- Test: tests/unit/test_meters.cpp stemsEqualIndependentOracle, logicalModeIsLabelled
- Decision: MG-517: meters show measured peak/RMS per 50 ms window without ballistics, refresh at 10 Hz while playing, and the label says 'peak/RMS dBFS (not loudness)'.
- Informs: MG-517


**S541** Ableton AG (living document). *Live 12 Reference Manual, 38 Computer Audio Resources and Strategies (38.1.4 Track Freeze)*. ableton.com. No DOI; <https://www.ableton.com/en/manual/computer-audio-resources-and-strategies/>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-518 research)).

- Claim (Section 38.1.4 Track Freeze): Freezing renders a sample file for each clip of a track so playback reads the files instead of recomputing devices; while frozen, device and clip settings that would change the rendered sound are locked; unfreezing returns to real-time computation; freeze files are stored in the project folder (or a temporary folder for unsaved sets).
- Limitations / opposing findings: Describes a product feature, not a cache algorithm; Live locks edits instead of invalidating.
- Provenance / licence: Manual text paraphrased; no UI or code copied.
- Design hypothesis: Keying by content makes reuse safe without restricting editing.
- Alternatives: Freeze-style locking (rejected: blocks editing); time-based expiry (rejected: can serve stale audio).
- Test: tests/unit/test_render_cache.cpp keyCoversEverySoundInput, invalidationByScopePrefixAndInstrument
- Decision: MG-518: rendered audio is reused only while everything that changes the sound is identical; instead of locking edits, the key includes the score content hash, instrument and settings, so an edit simply misses and the old entry is dropped.
- Informs: MG-518


**S542** The Qt Company (living document). *QCache Class (Qt Core, Qt 6)*. doc.qt.io. No DOI; <https://doc.qt.io/qt-6/qcache.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-518 research)).

- Claim (Detailed Description; insert(), setMaxCost(), totalCost()): QCache bounds a cache by a total cost: each insert carries a cost roughly proportional to memory, and when the total exceeds maxCost objects are deleted starting with the least recently accessed; an object whose cost exceeds maxCost is not kept; the class is reentrant, not thread-safe.
- Limitations / opposing findings: Qt container; the Qt-free core cannot use it, so the design is reimplemented with standard containers.
- Provenance / licence: Qt documentation paraphrased; no code copied.
- Design hypothesis: A byte bound with LRU eviction keeps memory predictable for long songs.
- Alternatives: Entry-count bound (rejected: one long render can be hundreds of MB).
- Test: tests/unit/test_render_cache.cpp boundedByBytesWithLru, invalidOrUnnamedNeverCached
- Decision: MG-518: the render cache is bounded by bytes (cost = sample bytes), evicts least recently used entries, refuses entries larger than the bound, and guards its state with a mutex because the streaming worker (MG-519) reads it.
- Informs: MG-518


**S543** Microsoft (2024). *Low Latency Audio (Windows drivers)*. learn.microsoft.com. No DOI; <https://learn.microsoft.com/en-us/windows-hardware/drivers/audio/low-latency-audio>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-519 research)).

- Claim (Terminology; Windows audio stack; FAQ (low latency trade-offs)): Render latency is the delay from an application submitting a buffer until it is heard. Shared-mode streams default to about 10 ms engine buffers; smaller buffers lower latency but cost power and are only needed by applications that require them; glitches come from interruptions of the audio streaming path.
- Limitations / opposing findings: Driver-level guidance; MidiGenesis preview uses Qt Multimedia shared-mode defaults and does not tune engine periods.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied.
- Design hypothesis: Separating render-ahead latency from device latency keeps the measurement honest without a device.
- Alternatives: Claiming end-to-end latency (rejected: needs a loopback measurement on a real device, owner-pending).
- Test: tests/unit/test_chunked_render.cpp latencyMeasuredAndMemoryBounded
- Decision: MG-519: preview start latency is measured as the time until the first chunk is ready (offline render latency), reported separately from device render latency, which is not measured or claimed.
- Informs: MG-519

### Round 3 piano roll navigation sources (MG-416..MG-420)

Added 2026-11-30 for the piano keyboard, grid and snap, zoom and pan, selection tools and note creation; feature notes: docs/lab/engineering/rounds/round3/research/.

**S560** Ableton AG (2026 (Live 12 manual, current)). *Live 12 Reference Manual: Editing MIDI, 10.1 The MIDI Note Editor Layout and 10.4.2 Previewing Notes*. Ableton Live 12 Reference Manual (official). No DOI; <https://www.ableton.com/en/manual/editing-midi/>. Accessed 2026-11-30; verification: official page (Read-only fetch of the manual chapter on 2026-11-30 (MG-416); sections 10.1 and 10.4.2 read.)

- Claim (10.1 The MIDI Note Editor Layout (note ruler, piano ruler, octave range); 10.4.2 Previewing Notes): The vertical axis of the MIDI editor is a note ruler labelled by octave over the range C-2 to C8 that includes a piano keyboard representation (piano ruler); with the Preview switch on, clicking a key of the piano ruler plays that pitch, and notes are heard as they are added, selected or moved.
- Method: Vendor product documentation (behaviour description).
- Limitations / opposing findings: One commercial DAW's documented behaviour, not usability evidence; the C-2..C8 octave labelling implies a middle-C-as-C3 convention that differs from scientific pitch notation; no UI copied.
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Design hypothesis: A keyboard aligned with the pitch rows, labelled by octave and playable for preview, lets musicians identify and hear pitches before editing; because products label middle C differently, the convention must be visible and switchable.
- Alternatives: Pitch numbers only (no keyboard); fixed single octave convention; no preview.
- Test: core.pianoroll_keyboard (labels, layout alignment, audition state machine); core.pianoroll_keyboard_oracle (independent labels); test_layered_roll_keyboard.
- Decision: The layered roll gets a 128-key keyboard sharing the roll's vertical mapping, labelled with a selectable middle-C convention (C4 default, C3, C5) and playable through a replaceable audition output with a guaranteed note-off.
- Informs: MG-416

**S561** The Qt Company (2025 (Qt 6 documentation, current)). *QKeyEvent Class (Qt 6): isAutoRepeat*. Qt 6 reference documentation. No DOI; <https://doc.qt.io/qt-6/qkeyevent.html>. Accessed 2026-11-30; verification: official page (Read-only fetch of the class page on 2026-11-30 (MG-416).)

- Claim (Member Function Documentation: QKeyEvent::isAutoRepeat(); constructor autorep argument; Detailed Description): Key events go to the widget with keyboard focus when keys are pressed or released; isAutoRepeat() reports whether an event comes from an auto-repeating key rather than the initial press, and may be indeterminate for compressed events.
- Method: Official API reference documentation.
- Limitations / opposing findings: API documentation; does not state whether auto-repeat also produces release events on every platform, so the design must tolerate repeated press/release pairs.
- Provenance / licence: Cited and paraphrased only.
- Design hypothesis: Ignoring auto-repeated presses (and their paired releases) of the audition key prevents retriggering, so holding Space produces exactly one note-on and one note-off.
- Alternatives: Retrigger on every repeat (audible stutter, many note-ons); timer-based debouncing (latency, timing dependent).
- Test: test_layered_roll_keyboard (auto-repeated Space press/release sends nothing extra).
- Decision: Space press with isAutoRepeat() false starts audition; auto-repeated press and release events are ignored; the non-repeat release stops it.
- Informs: MG-416

**S562** Ableton AG (2026 (Live 12 manual, current)). *Live 12 Reference Manual: 6.10 Using the Editing Grid; Editing MIDI 10.2.1 Grid Snapping, 10.5.5 Changing Note Length, 10.5.11 Quantizing Notes*. Ableton Live 12 Reference Manual (official). No DOI; <https://www.ableton.com/en/manual/arrangement-view/>. Accessed 2026-11-30; verification: official page (Read-only fetches of the Arrangement View (6.10) and Editing MIDI (10.2.1, 10.5.5, 10.5.11; https://www.ableton.com/en/manual/editing-midi/) chapters on 2026-11-30 (MG-417).)

- Claim (6.10 Using the Editing Grid; 10.2.1 Grid Snapping; 10.5.5 Changing Note Length; 10.5.11 Quantizing Notes): The editing grid is zoom-adaptive or fixed; shortcuts narrow or widen it (doubling or halving line density) and toggle triplet mode and snapping; holding a modifier while editing bypasses snapping (or enables it temporarily when the grid is off); edits move freely up to the first grid line and then snap, keeping the note's original offset from the grid; note lengths snap the same way; quantizing chooses a grid value, whether starts and/or ends snap and an amount that moves notes only part of the way.
- Method: Vendor product documentation (behaviour description).
- Limitations / opposing findings: One commercial DAW's documented behaviour, not usability evidence; offset-keeping magnet snapping is a design alternative this feature does not adopt (absolute snapping is used for exactness and predictability); no UI copied.
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Design hypothesis: Musicians expect a selectable grid value with triplets, a snapping toggle, a temporary per-gesture override modifier and a quantize with start/end/strength options; showing the effect before applying it prevents surprises.
- Alternatives: Magnet snapping that keeps the offset; zoom-adaptive grid only; quantize applied immediately without preview.
- Test: core.pianoroll_snap (exact positions, idempotent snapping, drift, override, quantize preview and edit); test_layered_roll_snap (Alt override, snapped drag, quantize preview then apply as one undo step).
- Decision: The roll offers bar, beat and note-value grids (1/1..1/64, dotted, tuplets) per bar of the variable meter; snapping is absolute to the nearest exact grid position, toggled globally and inverted by Alt for one gesture; quantize shows a read-only preview (count and overlay) before one undoable edit.
- Informs: MG-417

**S563** Fender Musical Instruments Corporation (2025 (online manual, current)). *Fender Studio Pro Manual: The Grid (Quantize Panel, Rhythmic Values, Swing, Quantize Note Starts/Ends)*. Fender Studio Pro reference manual (official). No DOI; <https://fenderstudiopromanual.fender.com/en/Content/Editing_Topics/The_Grid.htm>. Accessed 2026-11-30; verification: official page (Read-only fetch of the manual page on 2026-11-30 (MG-417).)

- Claim (The Grid; Quantize Panel; Rhythmic Values; Quantize Note Starts; Quantize Note Ends; Quantize Range): In bar timebase the grid follows the quantize value, from whole notes to 64th notes, with straight, triplet (3 in the space of 2), quintuplet (5 in the space of 4) and septuplet (7 in the space of 8) groupings; quantize strength for note starts defaults to 100 percent (fully onto the grid) and lower values move notes partway; a separate end strength lengthens or shortens notes; a range limits which notes are quantized.
- Method: Vendor product documentation (behaviour description).
- Limitations / opposing findings: One commercial DAW's documented behaviour; swing and range are not adopted in this feature; no UI copied.
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Design hypothesis: General tuplet grids (n in the space of m) and separate start/end quantize with a strength percentage cover common editing needs; exact integer positions require computing each tuplet position from its index rather than by repeated addition.
- Alternatives: Triplets only; float-based positions; strength fixed at 100 percent.
- Test: core.pianoroll_snap (5:4 and 7:8 tuplets, 7:4 with non-integer steps, strength rounding, start/end options).
- Decision: Grid divisions accept any tuplet n:m with 1..15 and dotted values; quantize options are starts, ends and strength 1..100 percent (rounded toward the grid).
- Informs: MG-417

**S564** Ableton AG (2026 (Live 12 manual, current)). *Live 12 Reference Manual: Editing MIDI, 10.2 Zooming and Navigating in the MIDI Note Editor*. Ableton Live 12 Reference Manual (official). No DOI; <https://www.ableton.com/en/manual/editing-midi/>. Accessed 2026-11-30; verification: official page (Read-only fetch of the manual chapter on 2026-11-30 (MG-418); section 10.2 read.)

- Claim (10.2 Zooming and Navigating in the MIDI Note Editor): Dragging in the time ruler zooms and scrolls; Ctrl (Win) with the scroll wheel changes time zoom and Alt (Win) with the wheel changes key-track height; scrolling over the note ruler changes the visible octaves; double-clicking a ruler zooms to the selection (or to the clip's notes when nothing is selected); Page Up/Down scrolls an octave, +/- zoom around the time selection, Z zooms to the selection and X zooms out to the whole clip.
- Method: Vendor product documentation (behaviour description).
- Limitations / opposing findings: One commercial DAW's documented behaviour, not usability evidence; the anchor point of wheel zoom is not stated; no UI copied.
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Design hypothesis: Familiar wheel modifiers (Ctrl: time zoom, Alt: row height) plus keyboard zoom and fit commands make navigation transferable from common DAWs; anchoring zoom at the pointer keeps the musician's target in place.
- Alternatives: Zoom buttons only; zoom around the view centre; Ctrl+wheel for vertical zoom.
- Test: core.pianoroll_navigation (anchored zoom invariants, pan round trips, wheel accumulation, fits); test_layered_roll_navigation at several display scale factors.
- Decision: Wheel: plain scrolls vertically, Shift horizontally, Ctrl zooms time at the pointer, Alt zooms rows at the pointer; keys: Ctrl+=/- time zoom, Ctrl+Shift+=/- row zoom, Z fit selection, X fit song, Page Up/Down one octave.
- Informs: MG-418

**S565** The Qt Company (2025 (Qt 6 documentation, current)). *QWheelEvent Class (Qt 6): angleDelta, pixelDelta, position*. Qt 6 reference documentation. No DOI; <https://doc.qt.io/qt-6/qwheelevent.html>. Accessed 2026-11-30; verification: official page (Read-only fetch of the class page on 2026-11-30 (MG-418).)

- Claim (Property Documentation: angleDelta, pixelDelta; Member Function Documentation: angleDelta(), position()): angleDelta reports wheel rotation in eighths of a degree, with most mice stepping 15 degrees (120 units); finer-resolution wheels send smaller deltas, which an application can accumulate until a full step or apply proportionally; pixelDelta is only provided on some platforms and is unreliable on X11; position reports the cursor position within the window at the time of the event.
- Method: Official API reference documentation.
- Limitations / opposing findings: API documentation; it does not prescribe zoom or scroll amounts; pixelDelta is not used here because Windows wheels report angle deltas.
- Provenance / licence: Cited and paraphrased only.
- Design hypothesis: Accumulating angle deltas (zoom steps per full 120 units, scroll proportional with remainders kept) gives the same result for notched and high-resolution wheels.
- Alternatives: Act on every event (fast drift on high-resolution wheels); use pixelDelta (not available on Windows mice).
- Test: core.pianoroll_navigation (8 x 15 units equals 1 x 120 units for every action).
- Decision: WheelNavigator accumulates angleDelta per action; zoom moves one ladder step per 120 units; scrolling moves 3 rows (vertical) or 48 logical pixels (horizontal) per 120 units with remainders kept.
- Informs: MG-418

**S566** Ableton AG (2026 (Live 12 manual, current)). *Live 12 Reference Manual: Editing MIDI, 10.5.2 Selecting Notes and Timespan*. Ableton Live 12 Reference Manual (official). No DOI; <https://www.ableton.com/en/manual/editing-midi/>. Accessed 2026-11-30; verification: official page (Read-only fetch of the manual chapter on 2026-11-30 (MG-419); section 10.5.2 read.)

- Claim (10.5.2 Selecting Notes and Timespan): Clicking a note selects it; dragging over notes or an empty area selects the notes inside the dragged area or timespan; Shift adds notes and Shift-click on a selected note removes it; Shift-clicking a key of the piano ruler selects all notes of that key; with the keyboard, Ctrl with Up/Down selects the nearest note and adding Shift extends the selection, Ctrl+A selects all and Escape deselects; Shift with Left/Right selects a timespan.
- Method: Vendor product documentation (behaviour description).
- Limitations / opposing findings: One commercial DAW's documented behaviour, not usability evidence; it uses Shift for both adding and removing, unlike the Windows Ctrl toggle convention adopted here; no UI copied.
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Design hypothesis: Rectangle (marquee) and timespan selection, key-row selection, keyboard note stepping with extend, select all and Escape to clear cover the common selection tasks with mouse and keyboard equivalents.
- Alternatives: Click-only selection; free-form lasso polygon only.
- Test: core.pianoroll_selection (rectangle/range/key-row selection, modifiers, keyboard stepping, clear; mouse-keyboard equivalence); test_layered_roll_selection.
- Decision: Selection tools: rectangle drag on empty space, time range (Alt drag) and pitch-row selection, Shift extend / Ctrl toggle, Ctrl+Up/Down/Left/Right nearest-note stepping (Shift extends), Ctrl+A, Escape clears; all restricted to the edit scope.
- Informs: MG-419

**S567** Microsoft (2025 (page updated 2025-03-11; Windows 7 era guidance)). *Windows Desktop Design Guidelines: List Views (Usage patterns; Multiple-selection lists)*. Microsoft Learn, Win32 UX guide. No DOI; <https://learn.microsoft.com/en-us/windows/win32/uxguide/ctrl-list-views>. Accessed 2026-11-30; verification: official page (Read-only fetch of the guideline page on 2026-11-30 (MG-419).)

- Claim (Usage patterns (extended selection mode); Guidelines: Multiple-selection lists): Extended selection lets users extend a selection by dragging, with Shift+click for contiguous ranges and Ctrl+click for non-adjacent items; the guide recommends displaying the number of selected items (or a more meaningful selection metric), which both gives feedback and shows that multiple selection is supported; it also warns that a standard multiple selection is easy to clear by accident.
- Method: Platform design guidelines (expert guidance).
- Limitations / opposing findings: Written for Windows 7 list controls and not updated since; guidance for lists applied by analogy to a piano roll; not usability evidence for music editors.
- Provenance / licence: Cited and paraphrased only.
- Design hypothesis: Following the Windows modifier convention (Shift extends, Ctrl toggles) and always showing the selection count (notes and tracks) makes multi-note selection predictable and visible.
- Alternatives: Shift toggles (some DAWs); selection count only in a status bar on demand.
- Test: core.pianoroll_selection (Shift extends, Ctrl toggles, selection summary text); test_layered_roll_selection (visible count updates for mouse and keyboard paths).
- Decision: Shift extends (adds the rectangle or range), Ctrl toggles; the roll always shows 'N notes selected in M tracks' (accessible description and status), and clearing requires an explicit Escape or click on empty space.
- Informs: MG-419

**S568** Ableton AG (2026 (Live 12 manual, current)). *Live 12 Reference Manual: Editing MIDI, 10.4.1 Draw Mode*. Ableton Live 12 Reference Manual (official). No DOI; <https://www.ableton.com/en/manual/editing-midi/>. Accessed 2026-11-30; verification: official page (Read-only fetch of the manual chapter on 2026-11-30 (MG-420); section 10.4.1 read.)

- Claim (10.4.1 Draw Mode): Draw Mode is toggled with a key (B) or a button; in Draw Mode clicking and dragging in the note editor adds notes and clicking an existing note deletes it; a modifier switches between free melodic drawing and pitch-locked drawing.
- Method: Vendor product documentation (behaviour description).
- Limitations / opposing findings: One commercial DAW's documented behaviour; the default length and velocity of new notes are not stated; deleting by clicking in draw mode is not adopted here (deletion stays an explicit command); no UI copied.
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Design hypothesis: A dedicated, visibly indicated draw mode with a keyboard toggle separates note creation from selection, so a click on empty space in normal mode never creates notes by accident.
- Alternatives: Double-click to create in selection mode; a draw modifier key held during clicks.
- Test: core.pianoroll_create (draw gesture produces one Create edit on release, none on cancel, refused on locked/hidden/inactive tracks); test_layered_roll_create.
- Decision: The roll has a Draw tool toggled by B (and a setter), shown in the mode text; in Draw mode a press on empty space of the active track's lane starts a note, dragging sets its length on the grid, release submits one Create edit through the EditSink; Escape cancels.
- Informs: MG-420

**S569** Apple Inc. (2016 (Logic Pro X 10.2.1 help, still published)). *Logic Pro X User Guide: Add notes in the Piano Roll Editor*. Apple Logic Pro User Guide (official help). No DOI; <https://help.apple.com/logicpro/mac/10.2.1/en.lproj/lgcpa904cb3a.html>. Accessed 2026-11-30; verification: official page (Read-only fetch of the help page on 2026-11-30 (MG-420).)

- Claim (Page 'Add notes in the Piano Roll Editor' (Pencil tool; default note values; setting length by dragging)): Clicking with the Pencil tool places a note whose start follows the snap setting (a modifier places it at the exact click position); a new note takes the length, velocity and channel of the last created or edited note, with project defaults of 240 ticks, velocity 80 and channel 1; dragging after the click sets the length while a help tag shows it.
- Method: Vendor product documentation (behaviour description).
- Limitations / opposing findings: Older (10.2.1) help page of one commercial DAW; current pages may differ; not usability evidence; no UI copied.
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Design hypothesis: New notes that start on the snapped grid position, default to the current grid length and the last used velocity, and can be lengthened by dragging, reduce corrections after drawing.
- Alternatives: Fixed length and velocity; free (unsnapped) placement by default.
- Test: core.pianoroll_create (snapped start, grid-length default, drag length, last-used velocity, override modifier places exactly).
- Decision: Default length = one grid step of the current division at the start position (snap on) or one beat (snap off); default velocity = the last velocity the musician set or used on the active track's notes (falls back to 100); Alt places and sizes without snapping.
- Informs: MG-420

### Round 3 workspace integration sources (MG-332..MG-336)

**S590** Microsoft (living document (updated 2025)). *MoveFileExW function (winbase.h)*. Microsoft Learn, Win32 API reference. No DOI; <https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-movefileexw>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-332 research)).

- Claim (Parameters, dwFlags table (MOVEFILE_REPLACE_EXISTING, MOVEFILE_COPY_ALLOWED, MOVEFILE_WRITE_THROUGH)): With the replace-existing flag, renaming onto an existing file name replaces that file (subject to access rights); a move to another volume needs the copy-allowed flag and is then performed as a copy followed by a delete; the write-through flag makes the call wait until the move is on disk.
- Limitations / opposing findings: Reference page; it does not state crash atomicity of a same-volume rename, so the export only relies on writing a complete temporary sibling before the rename.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied.
- Design hypothesis: An interrupted export never leaves a truncated target file and never touches the workspace.
- Alternatives: Direct write to the target (rejected: torn file on failure); copy-allowed cross-volume temporary (rejected: becomes copy plus delete).
- Test: tests/workspace_qt/test_ws_cli.cpp exportRefusals, exportMgprojRoundtripsScoreHash
- Decision: MG-332: exports are written to a temporary sibling in the target folder (same volume) and renamed onto the target; an existing target is replaced only with --overwrite, and nothing is written inside the workspace directory.
- Informs: MG-332

**S591** SQLite project (D. R. Hipp et al.) (living document). *Write-Ahead Logging, section 5 Read-Only Databases*. sqlite.org. No DOI; <https://www.sqlite.org/wal.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-332 research); section 5 read.).

- Claim (Section 5, Read-Only Databases): Since SQLite 3.22.0 a WAL-mode database can be read without write permission when the -shm and -wal files already exist and are readable, or the directory is writable so SQLite can create them, or the immutable parameter is used; the page still recommends switching to a rollback journal before placing a database on read-only media.
- Limitations / opposing findings: Describes engine behaviour, not Qt's QSQLITE options; companion files may be created next to the database by a read-only connection.
- Provenance / licence: SQLite documentation (public domain) paraphrased; nothing copied.
- Design hypothesis: Read-only inspection never changes the database or lock file, also while another session writes.
- Alternatives: Open writable with the lock (rejected: would block the studio from becoming the writer); copy the database first (rejected: copying a live WAL database is unsafe).
- Test: tests/workspace_qt/test_ws_cli.cpp readCommandsLeaveFilesUnchanged, readsWorkWhileHeldAndLeaveFilesUnchanged
- Decision: MG-332: inspect, validate and export open the workspace database read-only without the project lock; the user guide states that SQLite may create the -wal/-shm companion files while the database file and the lock file stay byte-identical.
- Informs: MG-332

**S592** P. Bryan (ed.), K. Zyp, M. Nottingham (ed.) (IETF) (2013). *RFC 6901 JavaScript Object Notation (JSON) Pointer*. IETF RFC 6901 (Standards Track). No DOI; <https://www.rfc-editor.org/rfc/rfc6901.html>. Accessed 2026-11-30; verification: full text (Read-only fetch of the RFC text on 2026-11-30 (MG-333 research); sections 3 and 4 read.).

- Claim (Section 3 Syntax; Section 4 Evaluation): A JSON Pointer is a sequence of reference tokens, each preceded by a slash; a literal tilde in a token is written ~0 and a literal slash ~1 (decoded ~1 first, then ~0); array tokens are zero-based decimal indices without leading zeros.
- Limitations / opposing findings: Defines the path notation only; it says nothing about which fields a MidiGenesis project may hold.
- Provenance / licence: IETF RFC text paraphrased; nothing copied.
- Design hypothesis: A standard, unambiguous path lets the musician and tests locate each dropped field in the original file.
- Alternatives: Dotted paths (rejected: ambiguous for keys containing dots); field names without paths (rejected: not locatable).
- Test: tests/core_standalone/workspace_legacy_import_check.cpp checkDroppedPaths, checkProjectUnknownFieldsAndCorruption
- Decision: MG-333: every project field the v1 score model does not read is reported by its JSON Pointer path (with ~0/~1 escaping), so the musician sees exactly what was not imported.
- Informs: MG-333

**S593** Microsoft (living document (updated 2025)). *Distributed Link Tracking and Object Identifiers*. Microsoft Learn, Win32 file I/O documentation. No DOI; <https://learn.microsoft.com/en-us/windows/win32/fileio/distributed-link-tracking-and-object-identifiers>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-334 research)).

- Claim (Introduction; Object Identifiers; Link Tracking Features): References stored as paths break when a file or a containing folder is renamed or moved; the link tracking service follows moved files by an object identifier that rename, backup and restore keep but copy operations do not; shell shortcuts also use a heuristic search starting four directory levels below the last location, which may not succeed and can be slow.
- Limitations / opposing findings: Describes NTFS link tracking for shortcuts and OLE links, not application libraries; MidiGenesis does not use object identifiers, and copied workspaces keep their identity unlike copied NTFS files.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied.
- Design hypothesis: Identity-based resolution survives moves and renames without ever opening the wrong song.
- Alternatives: Path-keyed library (rejected: breaks on move); heuristic matching by title and size (rejected: could pick the wrong song).
- Test: tests/core_standalone/workspace_library_check.cpp checkResolve; tests/workspace_qt/test_ws_cli.cpp libraryRebuildResolveAndInterrupted
- Decision: MG-334: library entries are keyed by workspace identity, moved workspaces are resolved by identity under the indexed folders (default depth 4), several locations of one identity are reported ambiguous rather than chosen, and a remembered location now holding another identity is rejected.
- Informs: MG-334

**S594** Microsoft (living document (updated 2025)). *GetDiskFreeSpaceExW function (fileapi.h)*. Microsoft Learn, Win32 API reference. No DOI; <https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-getdiskfreespaceexw>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-335 research)).

- Claim (Parameters (lpFreeBytesAvailableToCaller, lpTotalNumberOfFreeBytes); Remarks): The function reports the volume's total free bytes and, separately, the free bytes available to the user of the calling thread; with per-user quotas the latter can be smaller; any directory on the volume may be passed.
- Limitations / opposing findings: Describes the Win32 call; the implementation uses std::filesystem::space, whose 'available' field is the caller's available space on this platform; values can change between check and write.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied.
- Design hypothesis: Refusing saves below a margin of user-available space prevents disk-full failures in the middle of a commit in common cases.
- Alternatives: Total free bytes (rejected: ignores quotas); no pre-check (rejected: only reacts after a failure).
- Test: tests/core_standalone/workspace_health_check.cpp; tests/workspace_qt/test_ws_cli.cpp healthReportAndGuardedWrites
- Decision: MG-335: the save margin (default 64 MiB) is compared with the space available to the user, checked before every write; unknown space is reported but does not refuse saving.
- Informs: MG-335

**S595** SQLite project (D. R. Hipp et al.) (living document). *PRAGMA integrity_check and PRAGMA quick_check (SQLite pragma statements)*. sqlite.org. No DOI; <https://www.sqlite.org/pragma.html#pragma_integrity_check>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-335 research); integrity_check and quick_check sections read.).

- Claim (PRAGMA integrity_check; PRAGMA quick_check): integrity_check scans the database for out-of-order or malformed records, missing pages, missing or extra index entries, UNIQUE/CHECK/NOT NULL violations, freelist problems and unused or doubly used pages, returning 'ok' or one row per problem (default limit 100); it does not find foreign-key violations (foreign_key_check does); quick_check is faster but skips UNIQUE and index-content checks.
- Limitations / opposing findings: A check reports damage it can see; it cannot prove the absence of all corruption, and it does not repair.
- Provenance / licence: SQLite documentation (public domain) paraphrased; nothing copied.
- Design hypothesis: Refusing writes to a database that fails its integrity check avoids making damage worse while keeping intact history readable.
- Alternatives: quick_check before every save (rejected: skips index checks and costs O(N) per save); no check (rejected: writes into damaged files).
- Test: tests/workspace_qt/test_ws_cli.cpp healthReportAndGuardedWrites (damaged copy)
- Decision: MG-335: writing commands run the full check (integrity_check, foreign_key_check and blob re-hash) when they open a workspace and refuse to write when it reports problems or cannot run; health reports the problems; nothing is repaired.
- Informs: MG-335

**S596** Thoughtworks Technology Advisory Board (2017 (Nov 2017 and May 2018 editions)). *Technology Radar: Architectural fitness function*. Thoughtworks Technology Radar (web). No DOI; <https://www.thoughtworks.com/radar/techniques/architectural-fitness-function>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-336 research); the radar entry only, not the cited book.).

- Claim (Technique entry (ring Trial; Nov 2017 and May 2018 editions)): An architectural fitness function, borrowed from evolutionary computing, measures how close a design is to its goals and gives an objective check of architectural characteristics; it can include unit tests, metrics and monitors, and lets architects communicate, verify and maintain those characteristics automatically and continuously.
- Limitations / opposing findings: A short radar blip that points to the book Building Evolutionary Architectures (not read); the entry is no longer on the current edition, so its assessment may be dated.
- Provenance / licence: Thoughtworks web page paraphrased; nothing copied.
- Design hypothesis: Checks that run in every gate keep the one-authority property from eroding as features add front ends.
- Alternatives: Code review only (rejected: not repeatable); runtime tracing of edits (rejected: requires exercising every path).
- Test: tests/scripts/test_arch_check.py (MG-336 cases); tests/scripts/test_edit_paths_check.py; governance.architecture; governance.edit_paths
- Decision: MG-336: the single-authority and boundary properties of the workspace are enforced by automated checks in every gate (architecture rules with ADR 0008 and the edit-path inventory check) instead of review-only conventions.
- Informs: MG-336
### Round 3 durability and crash recovery sources (MG-337..MG-341) (8)

Added 2026-11-30 for the durability policy, atomic revision commit, durable proposal receipt, request intent journal and in-flight uncertainty; Round 3 entries also record design hypothesis, alternatives and test. Feature notes: docs/lab/engineering/rounds/round3/research/.

**S550** SQLite Consortium / D. Richard Hipp (sqlite.org) (living page). *Result and Error Codes*. sqlite.org. No DOI; <https://www.sqlite.org/rescode.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-337 research)).

- Claim (Section 2 Primary Result Codes versus Extended Result Codes; section 6 Result Code Meanings (SQLITE_BUSY, SQLITE_READONLY, SQLITE_IOERR, SQLITE_FULL, SQLITE_CANTOPEN)): Result codes are 32-bit integers whose least significant 8 bits are the primary code and whose higher bits refine it (extended codes); SQLITE_BUSY means a conflicting lock is held by another connection, SQLITE_IOERR an operating-system I/O error, SQLITE_FULL a write failed because the disk is full, SQLITE_CANTOPEN an unopenable file and SQLITE_READONLY a missing write permission.
- Limitations / opposing findings: Living document; Qt Sql exposes the native code as text, so the adapter maps only primary codes; specific extended codes are not distinguished.
- Provenance / licence: SQLite documentation paraphrased; nothing copied or committed.
- Design hypothesis: Typed, stable failure codes let the save status say what failed and what is safe without parsing engine messages.
- Alternatives: Showing raw engine messages (rejected: unstable, may contain paths); a single generic error (rejected: not actionable).
- Test: tests/workspace_qt/test_workspace_durability.cpp faultAtCommitIsSticky; tests/core_standalone/workspace_durability_check.cpp
- Decision: MG-337: save failures are typed by the primary code (low 8 bits) as ws.store.busy, ws.store.io, ws.store.disk_full, ws.store.permission or ws.store.corrupt; any failed commit makes the save status failed and sticky.
- Informs: MG-337

**S551** Microsoft (living document (page dated 2018-12-05)). *FlushFileBuffers function (fileapi.h)*. Microsoft Learn, Win32 API reference. No DOI; <https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-flushfilebuffers>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-337 research)).

- Claim (Remarks): WriteFile normally writes to an operating-system buffer that is written to the device later; FlushFileBuffers writes the buffered data of one file to the device, can be inefficient after every write because of disk caching interactions, and applications needing critical data on persistent media are pointed to unbuffered write-through I/O instead.
- Limitations / opposing findings: Describes the Windows API contract, not what a particular drive's own cache does after acknowledging the flush; no statement about power loss.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied or committed.
- Design hypothesis: Separating process-level evidence from hardware behaviour keeps the saved indicator truthful without overclaiming.
- Alternatives: Claiming zero data loss (rejected: not provable by software tests); adding write-through file flags (rejected: the engine already syncs on commit in FULL mode, S361).
- Test: docs/lab/engineering/rounds/round3/research/mg-337-durability-policy.md limits section; specs/337-mg-337-durability-policy/spec.md assumptions
- Decision: MG-337: durability evidence is limited to process kill and simulated I/O faults; the save status says saved after a verified commit, and no power-cut or hardware guarantee is claimed (consistent with S368).
- Informs: MG-337, MG-338

**S552** Thanumalayan Sankaranarayana Pillai; Vijay Chidambaram; Ramnatthan Alagappan; Samer Al-Kiswany; Andrea C. Arpaci-Dusseau; Remzi H. Arpaci-Dusseau (2014). *All File Systems Are Not Created Equal: On the Complexity of Crafting Crash-Consistent Applications*. 11th USENIX Symposium on Operating Systems Design and Implementation (OSDI '14), pp. 433-448. No DOI; <https://www.usenix.org/conference/osdi14/technical-sessions/presentation/pillai>. Accessed 2026-11-30; verification: abstract (USENIX presentation page with abstract, read-only fetch on 2026-11-30 (MG-337 research)).

- Claim (Abstract): Application update protocols depend on file-system persistence properties that differ widely between file systems; the authors' tools (BOB to probe file systems, ALICE to analyse application protocols) found 60 crash vulnerabilities across eleven widely used applications including databases.
- Limitations / opposing findings: Abstract-level verification; Linux file systems, not NTFS; results date from 2014 and may not reflect current engine versions.
- Provenance / licence: Copyrighted paper; citation and own-words paraphrase only; PDF not downloaded.
- Design hypothesis: A single, well-tested transactional engine with verified settings is safer than hand-written multi-file update protocols (the old .mgproj + journal).
- Alternatives: Own file-based journal (rejected: exactly the protocol class the paper found fragile).
- Test: tests/workspace_qt/test_workspace_durability.cpp; MG-338 fault matrix
- Decision: MG-337/MG-338: MidiGenesis relies on SQLite's commit protocol on a verified mode and tests all-or-nothing behaviour at process level with injected statement faults; it does not claim crash consistency under every file system or power-loss ordering.
- Informs: MG-337, MG-338

**S553** SQLite Consortium / D. Richard Hipp (sqlite.org) (living page). *How SQLite Is Tested*. sqlite.org. No DOI; <https://www.sqlite.org/testing.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-338 research)).

- Claim (Section 3 Anomaly Testing: 3.2 I/O Error Testing; 3.3 Crash Testing): SQLite's anomaly tests simulate I/O errors with a custom VFS that fails after a set number of operations, moving the failure point later on each iteration until the operation completes (once with a single failure, once with persistent failure), then run integrity_check; crash tests simulate power loss in a child process or with a snapshotting VFS and verify that the database is well-formed and that the transaction either completed or was fully rolled back.
- Limitations / opposing findings: Describes the SQLite project's own harness (custom VFS), which Qt's bundled SQLite does not expose to the application; MidiGenesis applies the sweep at statement level in its adapter and does not simulate unsynced-write reordering.
- Provenance / licence: SQLite documentation paraphrased; nothing copied or committed.
- Design hypothesis: An exhaustive statement-level sweep with an independent oracle detects any multi-table write that escaped the transaction.
- Alternatives: Random fault injection (rejected: not exhaustive); a custom VFS (rejected: not reachable through Qt Sql; would need the vendored SQLite of ADR alternative A).
- Test: tests/scripts/test_workspace_fault_oracle.py (governance.workspace_fault_oracle); tests/workspace_qt/test_workspace_atomic.cpp
- Decision: MG-338: fail every statement of one approval commit in turn, before and after execution, on identical workspaces, and require an independent reader to classify each file as exactly the pre- or post-commit state with integrity and foreign-key checks passing. MG-339 adds the child-process kill.
- Informs: MG-338, MG-339

**S554** Microsoft (living document (page dated 2025-12-30)). *TerminateProcess function (processthreadsapi.h)*. Microsoft Learn, Win32 API reference. No DOI; <https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-terminateprocess>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-339 research)).

- Claim (Remarks): TerminateProcess unconditionally makes a process exit: it stops all its threads and requests cancellation of pending I/O, the process cannot prevent it, DLL global state may be left inconsistent (unlike ExitProcess), and when called on another process it is asynchronous, so the caller waits on the process handle to be sure it ended.
- Limitations / opposing findings: Describes process termination only; says nothing about what the file system or drive has persisted, so it models an application crash, not a power cut.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied or committed.
- Design hypothesis: An external, unconditional kill at an exact point reproduces the worst-case application crash without any cleanup code running in the victim.
- Alternatives: abort() or an exception inside the process (rejected: CRT handlers and destructors may run); killing at random times (rejected: not exact).
- Test: tests/workspace_qt/test_workspace_crash.cpp; tests/tools/workspace_crash_child.cpp
- Decision: MG-339/MG-340: crash tests kill a child process with TerminateProcess (via QProcess::kill) at a printed marker and wait for it to finish before reopening the workspace; results are reported as process-kill evidence only.
- Informs: MG-339, MG-340

**S555** The Qt Company (living document (Qt 6)). *QProcess Class (Qt 6)*. doc.qt.io. No DOI; <https://doc.qt.io/qt-6/qprocess.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-339 research)).

- Claim (Public Slots: kill(), terminate(); waitForReadyRead(); readyReadStandardOutput()): QProcess::kill() makes the process exit immediately and uses TerminateProcess on Windows (SIGKILL on Unix), whereas terminate() only posts WM_CLOSE (or SIGTERM) and may not end a console process; waitForReadyRead blocks until output is available.
- Limitations / opposing findings: Living document; describes the wrapper, the termination semantics are those of S554.
- Provenance / licence: Qt documentation paraphrased; nothing copied or committed.
- Design hypothesis: Using kill() guarantees the child runs no shutdown code after the marker.
- Alternatives: terminate() (rejected: a console child without an event loop may ignore it; it is also a graceful path).
- Test: tests/workspace_qt/test_workspace_crash.cpp
- Decision: MG-339/MG-340: the crash test reads the child's READY line with waitForReadyRead and kills it with QProcess::kill (TerminateProcess), never terminate().
- Informs: MG-339, MG-340

**S556** Jayadeba Jena; Sanjay Dalal; Dmitrii Tishkin (IETF HTTPAPI Working Group) (2026 (Internet-Draft dated 2026-11-21)). *The Idempotency-Key HTTP Header Field (draft-ietf-httpapi-idempotency-key-header-09)*. IETF Datatracker, Internet-Draft (work in progress). No DOI; <https://datatracker.ietf.org/doc/draft-ietf-httpapi-idempotency-key-header/>. Accessed 2026-11-30; verification: official page (One read-only fetch of the Datatracker page on 2026-11-30 (MG-340 research)).

- Claim (Section 1 (Introduction); sections 2.1-2.2 (syntax, uniqueness); 2.4 (fingerprint); 2.6-2.7 (behaviour, error scenarios)): POST and PATCH are not idempotent, so a client whose request timed out cannot tell whether it took effect or whether a retry is safe; the draft lets a client send a unique key so the server can recognise retries, answering a completed retry consistently, a concurrent retry with 409 and a key reused for a different payload (when fingerprinted) with 422.
- Limitations / opposing findings: Work in progress, not an RFC; servers must implement it - MidiGenesis does not assume Claude's API or local OpenAI-compatible servers honour it.
- Provenance / licence: IETF Trust document paraphrased; nothing copied or committed.
- Design hypothesis: Separating 'never sent' from 'possibly sent' in durable state is the client-side complement to idempotency keys and avoids silent duplicate charges.
- Alternatives: Rely on provider-side idempotency keys (rejected: not assumed available); automatic retry with backoff after restart (rejected: possible duplicate charges).
- Test: tests/core_standalone/workspace_intent_check.cpp; tests/workspace_qt/test_workspace_crash.cpp
- Decision: MG-340/MG-341: because the providers cannot be assumed to deduplicate, the client side records intent and a dispatch mark durably, never re-dispatches a dispatched attempt, and treats a crash after the mark as an uncertain (possibly billed) outcome that only an explicit user choice may retry as a new attempt.
- Informs: MG-340, MG-341

**S557** Anthropic (living document). *Streaming messages (Claude API documentation)*. platform.claude.com documentation. No DOI; <https://platform.claude.com/docs/en/build-with-claude/streaming>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-341 research)).

- Claim (Event types (flow ending in message_stop); Error events; Content block delta types (Input JSON delta)): A streamed Messages response is a sequence of server-sent events that ends with a message_stop event; the API may send error events such as overloaded_error in the middle of a stream, in which case the SDKs end the stream and raise an error to the reading code; tool-use inputs arrive as partial JSON deltas that are only complete at content_block_stop.
- Limitations / opposing findings: Living document; describes Claude's API only - local OpenAI-compatible servers (LM Studio) have their own streaming behaviour; does not say whether an interrupted request was billed.
- Provenance / licence: Anthropic documentation paraphrased; nothing copied or committed.
- Design hypothesis: Distinguishing an incomplete response from 'no response known' and 'never sent' gives the musician an honest picture of possible charges.
- Alternatives: Treat partial responses as failures without charge (rejected: may hide a billed request); keep partial content as a candidate (rejected: unvalidated musical output is never saved as a result).
- Test: tests/core_standalone/workspace_inflight_check.cpp
- Decision: MG-341: a response that ends without its completion marker (or with an error event) is recorded as response_incomplete - possibly charged, never saved - and offered to the person as Retry (with acknowledgement for billable endpoints) or Abandon; nothing is resent automatically.
- Informs: MG-341

**S580** Anthropic (living document). *Tool use with Claude (section: Pricing)*. platform.claude.com documentation. No DOI; <https://platform.claude.com/docs/en/agents-and-tools/tool-use/overview>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-361 research)).

- Claim (Pricing): Tool use requests are billed on all input tokens, which include the tools parameter (tool names, descriptions and schemas), the tool_use and tool_result blocks, and an automatically added tool-use system prompt whose size depends on the model.
- Limitations / opposing findings: Living vendor page; token counts per tool are not given and vary by model; says nothing about local models.
- Provenance / licence: Anthropic documentation paraphrased; nothing copied.
- Design hypothesis: Keeping the offered definitions small bounds the per-request token overhead of tool use for Claude roles.
- Alternatives: Offer the whole registry on every request (rejected: definition tokens on every call); a server-side tool search (rejected for now: not available for the local Qwen path and adds a second mechanism).
- Test: tests/unit/test_role_context.cpp; tests/unit/test_mcp_role_tools.cpp; tests/core_standalone/role_tools_check.cpp (core.role_tools)
- Decision: MG-361: each role is offered a small curated tool subset (at most 12 tools), never the whole registry, because every offered definition is sent and billed on every request of the tool loop.
- Informs: MG-361


**S581** Anthropic (living document). *Tool search tool*. platform.claude.com documentation. No DOI; <https://platform.claude.com/docs/en/agents-and-tools/tool-use/tool-search-tool>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-361 research)).

- Claim (Introduction (context bloat; tool selection accuracy); Limits and best practices): Loading every tool definition up front causes context bloat, and the vendor reports that tool selection accuracy degrades once more than about 30 to 50 tools are available; it recommends loading only the few tools a request needs.
- Limitations / opposing findings: Vendor statement without a published method or dataset in the page; concerns Claude models, not local models.
- Provenance / licence: Anthropic documentation paraphrased; nothing copied.
- Design hypothesis: Small role-specific sets keep tool selection accurate and focused on the role's musical task.
- Alternatives: Deferred loading with tool search (rejected for now: Claude-only server tool, not usable for local Qwen).
- Test: tests/unit/test_role_context.cpp; tests/unit/test_mcp_role_tools.cpp; tests/core_standalone/role_tools_check.cpp (core.role_tools)
- Decision: MG-361: per-role sets are capped at 12 tools, well below the range where the vendor reports degradation; the cap is checked by validation.
- Informs: MG-361


**S582** Anthropic (living document). *Structured outputs (sections: JSON Schema limitations; Schema complexity limits)*. platform.claude.com documentation. No DOI; <https://platform.claude.com/docs/en/build-with-claude/structured-outputs>. Accessed 2026-11-30; verification: official page (Two read-only page fetches on 2026-11-30 (MG-361 research)).

- Claim (JSON Schema limitations (Not supported); Schema complexity limits (Explicit limits)): Strict schemas do not support numeric and string bound keywords, oneOf, not, recursion or array constraints beyond minItems 0 or 1, and objects must set additionalProperties to false; per request at most 20 strict tools, 24 optional parameters in total and 16 union-typed parameters are allowed, summed across all strict schemas.
- Limitations / opposing findings: Living vendor page; additional internal grammar-size limits are not quantified; applies to the Claude API, not to local servers.
- Provenance / licence: Anthropic documentation paraphrased; nothing copied.
- Design hypothesis: Projected schemas let roles use strict tool calls without exceeding the documented limits, while the registry's full schema keeps the exact bounds.
- Alternatives: Non-strict tools (rejected: MG-174 requires strict tools); sending registry schemas unchanged (rejected: unsupported keywords).
- Test: tests/unit/test_role_context.cpp; tests/unit/test_mcp_role_tools.cpp; tests/core_standalone/role_tools_check.cpp (core.role_tools)
- Decision: MG-361: the bridge projects each registry input schema to the strict subset (unsupported keywords dropped, additionalProperties false everywhere, only listed optional parameters kept) and validation checks the 20 / 24 / 16 limits per role; full registry validation still runs in the tool handler.
- Informs: MG-361


**S583** Anthropic (living document). *Strict tool use*. platform.claude.com documentation. No DOI; <https://platform.claude.com/docs/en/agents-and-tools/tool-use/strict-tool-use>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-361 research)).

- Claim (Introduction; How it works; Data retention): With strict set on a tool definition, the model's tool inputs are constrained to the input schema and the tool name is always one of the provided tools; the compiled schema is cached for up to 24 hours.
- Limitations / opposing findings: Living vendor page; guarantees hold for the Claude API only.
- Provenance / licence: Anthropic documentation paraphrased; nothing copied.
- Design hypothesis: Constrained tool inputs plus bridge-bound context make a model unable to redirect a tool to another workspace, file or branch.
- Alternatives: Letting the model pass session or project ids (rejected: confused-deputy risk).
- Test: tests/unit/test_role_context.cpp; tests/unit/test_mcp_role_tools.cpp; tests/core_standalone/role_tools_check.cpp (core.role_tools)
- Decision: MG-361: offered tools are strict; schemas carry no identity, path, session or project fields (the bridge binds those), so a schema-valid call cannot name a target the role was not given.
- Informs: MG-361


**S584** LM Studio (living document). *Tool Use (LM Studio OpenAI-compatible API)*. lmstudio.ai documentation. No DOI; <https://lmstudio.ai/docs/developer/openai-compat/tools>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-361 research)).

- Claim (Tool use overview; native versus default support): LM Studio accepts OpenAI-style tool definitions; models with native tool support use their chat template, others get a default system prompt; tool definitions are placed into the prompt, and smaller or untrained models can emit malformed calls that cannot be parsed.
- Limitations / opposing findings: Living product page; no quantitative accuracy data; behavior depends on the loaded model and template.
- Provenance / licence: LM Studio documentation paraphrased; nothing copied.
- Design hypothesis: A short, role-specific tool list leaves more of a local model's context for the music and lowers the chance of malformed or wrong calls.
- Alternatives: A separate, larger tool list for Claude only (rejected for now: two behaviors to test; MG-375 may revisit).
- Test: tests/unit/test_role_context.cpp; tests/unit/test_mcp_role_tools.cpp; tests/core_standalone/role_tools_check.cpp (core.role_tools)
- Decision: MG-361: the same small role sets serve the local Qwen path; malformed or unknown calls are refused by the MG-174 loop and never execute a handler.
- Informs: MG-361


**S585** Model Context Protocol project (2025). *Model Context Protocol specification 2025-06-18: Server features - Tools*. modelcontextprotocol.io. No DOI; <https://modelcontextprotocol.io/specification/2025-06-18/server/tools>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-361 research)).

- Claim (User Interaction Model; Data Types (annotations warning); Security Considerations): The specification recommends a human in the loop who can deny tool invocations, a UI showing which tools are exposed, validation of all tool inputs, treating tool annotations as untrusted, and logging tool usage for audit.
- Limitations / opposing findings: Normative for MCP clients and servers; this is the 2025-06-18 revision (S525 cites the newer 2026-07-28 revision of the same page, used by MG-331); the in-app bridge reuses the tool registry but not the transport.
- Provenance / licence: Specification paraphrased; nothing copied.
- Design hypothesis: Recording exposed tools and staging every change keeps the person in control of what a role could do and did.
- Alternatives: Trusting tool annotations for classification (rejected: the specification says they are untrusted).
- Test: tests/unit/test_role_context.cpp; tests/unit/test_mcp_role_tools.cpp; tests/core_standalone/role_tools_check.cpp (core.role_tools)
- Decision: MG-361: tools are classified from the registry's own side-effect and capability metadata (never from free-text annotations), every input is validated twice (offered strict schema, full registry schema), the exposed tool names are recorded per task, and propose results become staged proposals that only the person approves.
- Informs: MG-361


**S586** V. Paramanayakam, A. Karatzas, I. Anagnostopoulos, D. Stamoulis (2024). *Less is More: Optimizing Function Calling for LLM Execution on Edge Devices*. arXiv 2411.15399 (accepted at DATE 2025). No DOI; <https://arxiv.org/abs/2411.15399>. Accessed 2026-11-30; verification: abstract (Read-only fetch of the arXiv abstract page on 2026-11-30 (MG-361 research)).

- Claim (Abstract): Offering a model fewer, dynamically selected tools improved function-calling success on edge hardware and reduced execution time (up to about 70 percent) and power (up to about 40 percent), without fine-tuning.
- Limitations / opposing findings: Abstract only; general function-calling benchmarks, not music; hardware and model set differ from a local 27B Qwen server.
- Provenance / licence: Abstract paraphrased; nothing copied.
- Design hypothesis: Role-specific subsets improve tool-call success for the local model compared with the full registry.
- Alternatives: Full registry with a larger local context window (rejected for now; MG-375 can compare).
- Test: MG-375 (planned comparison of plan-only and tool-use variants); here only the structural bounds are tested.
- Decision: MG-361: supports curated per-role subsets for the local model path; the benefit for MidiGenesis is not claimed and is measured by MG-375.
- Informs: MG-361

**S610** Ableton AG (2026 (Live 12 manual, current)). *Live 12 Reference Manual: Editing MIDI, 10.5.4 Moving Notes and 10.5.5 Changing Note Length*. Ableton Live 12 Reference Manual (official). No DOI; <https://www.ableton.com/en/manual/editing-midi/>. Accessed 2026-11-30; verification: official page (Read-only fetch of the manual chapter on 2026-11-30 (MG-421); sections 10.5.4 and 10.5.5 read.)

- Claim (10.5.4 Moving Notes; 10.5.5 Changing Note Length): Notes move in time or pitch by dragging or with arrow keys, snapping to the grid unless it is off, with a modifier for unsnapped nudges; length changes by dragging either the left or the right edge of a note, snapping once the edge passes a grid line unless a modifier is held, and Shift with the arrow keys lengthens or shortens selected notes by the grid. The section does not document an axis-constraint modifier or cancelling a drag in progress.
- Method: Vendor product documentation (behaviour description).
- Limitations / opposing findings: One commercial DAW's documented behaviour; no usability evidence; Shift+arrows already nudge in this roll, so the keyboard mapping differs; drag cancellation is not described (undo only); no UI copied.
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Design hypothesis: Giving every note a start handle and an end handle that snap like the move, plus a keyboard equivalent per edge, lets musicians fix either boundary without moving the note.
- Alternatives: End handle only (status quo); a separate trim tool; Shift+arrows for resizing (conflicts with the existing nudge keys).
- Test: core.pianoroll_move (hit-part pixel oracle, start-handle end-fixed property, keyboard edges equal one-step drags); test_layered_roll_move.
- Decision: Notes at least 8 px wide get 4 px start and end handles (narrower notes keep the existing end-handle rule); start-handle drags change start and length with the end fixed, snapped for the pressed note; Alt+Shift+Left/Right resize the end and Alt+Ctrl+Left/Right the start by one grid step (one beat without snapping); Escape and focus loss cancel a drag without any write.
- Informs: MG-421

**S611** Apple Inc. (2016 (Logic Pro X 10.2.1 help, still published)). *Logic Pro X User Guide: Move notes in the Piano Roll Editor*. Apple Logic Pro User Guide (official help). No DOI; <https://help.apple.com/logicpro/mac/10.2.1/en.lproj/lgcpa905f117.html>. Accessed 2026-11-30; verification: official page (Read-only fetch of the help page on 2026-11-30 (MG-421).)

- Claim (Page 'Move notes in the Piano Roll Editor' (Limit Dragging to One Direction; help tag while dragging)): Dragging notes shows a help tag with the time position and the signed pitch change; an editing preference limits dragging to one direction, chosen by the direction in which the drag starts and kept until the mouse button is released, to avoid accidental transposition or timing changes; finer movement is available with modifiers.
- Method: Vendor product documentation (behaviour description).
- Limitations / opposing findings: Older (10.2.1) help page of one commercial DAW; the lock to the first direction needs a release to change axis; not usability evidence; no UI copied.
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Design hypothesis: An axis constraint while dragging prevents accidental transposition when moving in time (and vice versa), and a live text of the change lets the musician confirm the result before release.
- Alternatives: A persistent preference locking to the first direction until release; no constraint (status quo).
- Test: core.pianoroll_move (>= 2,000 constrained drags change only the dominant axis and equal the free move on it; descriptions); test_layered_roll_move (Shift drag, status and accessible text).
- Decision: Shift held during a move drag constrains it to the axis with the larger pixel displacement since the press (ties: time), re-evaluated on every move so the musician can switch without releasing; the status line and accessible description state the operation, count and signed amounts, with 'time only' or 'pitch only'.
- Informs: MG-421

**S612** Ableton AG (2026 (Live 12 manual, current)). *Live 12 Reference Manual: Editing MIDI, 10.5.1 Editing Notes (copy-drag, cut/copy/paste) and 10.7.2 Duplicate Time*. Ableton Live 12 Reference Manual (official). No DOI; <https://www.ableton.com/en/manual/editing-midi/>. Accessed 2026-11-30; verification: official page (Read-only fetch of the manual chapter on 2026-11-30 (MG-422); sections 10.5.1, 10.5.4 and 10.7.2 read.)

- Claim (10.5.1 Editing Notes; 10.5.4 Moving Notes (copy modifier); 10.7.2 Time commands (Duplicate Time)): Holding a modifier while dragging selected notes copies them (also when pressed after the drag started); copy and paste place pasted notes at the insert marker; Ctrl+D with a loop brace duplicates the notes inside it after the brace; a Duplicate Time command copies a selected time span with its notes.
- Method: Vendor product documentation (behaviour description).
- Limitations / opposing findings: One commercial DAW's documented behaviour; the insert marker is a concept this roll does not have yet; behaviour across several tracks at once is not described; no UI copied.
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Design hypothesis: A keyboard duplicate that places the copy directly after the selected material, and a paste at an explicit destination, let musicians repeat phrases without retyping or dragging.
- Alternatives: Copy-drag only; paste at an exact tick under the pointer; duplicate by exact span length (ignores bar alignment under meter changes).
- Test: core.pianoroll_clipboard (duplicate into the next bar, paste at any bar, randomized timing/ID/undo checks); test_layered_roll_clipboard (Ctrl+D, Ctrl+C, Ctrl+V).
- Decision: Ctrl+D duplicates the selection into the bar after its last bar (same tracks, same in-bar offset); Ctrl+C copies an in-memory snapshot; Ctrl+V pastes at the bar under the pointer or after the previous paste; copy-drag is left for later.
- Informs: MG-422

**S613** Apple Inc. (2016 (Logic Pro X 10.2.1 help, still published)). *Logic Pro X User Guide: Copy notes in the Piano Roll Editor*. Apple Logic Pro User Guide (official help). No DOI; <https://help.apple.com/logicpro/mac/10.2.1/en.lproj/lgcpa917aaef.html>. Accessed 2026-11-30; verification: official page (Read-only fetch of the help page on 2026-11-30 (MG-422).)

- Claim (Page 'Copy notes in the Piano Roll Editor' (Option-drag; Clipboard copy and paste; Copy MIDI Events dialog: mode, destination, number of copies, target track)): Notes can be copied by modifier-drag or through the clipboard, where paste inserts them at the playhead keeping their pitch; a Copy MIDI Events function copies a source range to an explicit destination position, a chosen number of times, into the track selected beforehand, with merge, replace or insert modes.
- Method: Vendor product documentation (behaviour description).
- Limitations / opposing findings: Older (10.2.1) help page of one commercial DAW; replace/insert modes and the playhead are not adopted here; not usability evidence; no UI copied.
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Design hypothesis: Making the destination position and the destination track explicit (rather than inferred) prevents notes landing in the wrong track, especially with locked or context tracks visible.
- Alternatives: Paste into the currently active track only; infer the target from the pointer row.
- Test: core.pianoroll_clipboard (same-track, active-track and explicit mappings; unmapped and out-of-scope refusals; lock at apply); test_layered_roll_clipboard (Ctrl+Shift+V, explicit mapping API).
- Decision: Pastes use an explicit TrackMapping (same tracks by default, Ctrl+Shift+V into the active track, or per-track pairs); a source track without a usable target refuses the whole paste with pianoroll.paste_unmapped_track; pasting merges (overlaps allowed), never replaces.
- Informs: MG-422

**S614** Ableton AG (2026 (Live 12 manual, current)). *Live 12 Reference Manual: Editing MIDI, 10.5.12 Editing Velocities*. Ableton Live 12 Reference Manual (official). No DOI; <https://www.ableton.com/en/manual/editing-midi/>. Accessed 2026-11-30; verification: official page (Read-only fetch of the manual chapter on 2026-11-30 (MG-423); section 10.5.12 read.)

- Claim (10.5.12 Editing Velocities (Velocity Editor markers, multi-selection, keyboard steps, Ramp Start/Ramp End, drawing)): Velocities are edited in a lane below the notes by dragging markers vertically, with the value shown while dragging; several selected markers move together and dragging a group to the minimum or maximum then back sets a shared value; values can be typed or stepped with keys; Ramp Start and Ramp End set the first and last selected notes with the notes in between spaced evenly; drawing can set velocities along a straight line.
- Method: Vendor product documentation (behaviour description).
- Limitations / opposing findings: One commercial DAW's documented behaviour; even spacing in the manual is by note order, whereas this roll interpolates by start time; the 1..127 range is implied rather than stated; no usability evidence; no UI copied.
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Design hypothesis: A velocity lane aligned with the note grid, with group drags, a ramp gesture and keyboard steps, lets musicians shape dynamics directly instead of one note at a time.
- Alternatives: Velocity only through an inspector field; index-even ramps; velocity encoded only as note colour.
- Test: core.pianoroll_velocity (bars, group/per-note drags, ramps against an independent oracle, keyboard steps and ramp); test_velocity_lane.
- Decision: A velocity lane under the layered roll shows one bar per note at its start; dragging a bar (or the selection) changes velocity with a live description; Shift-drag draws a time-linear ramp and R ramps first-to-last; Up/Down step by 1 (Shift 10); each gesture or key is one VelocityValues edit.
- Informs: MG-423

**S615** Apple Inc. (2016 (Logic Pro X 10.2.1 help, still published)). *Logic Pro X User Guide: Edit note velocity in the Piano Roll Editor*. Apple Logic Pro User Guide (official help). No DOI; <https://help.apple.com/logicpro/mac/10.2.1/en.lproj/lgcpa8fee137.html>. Accessed 2026-11-30; verification: official page (Read-only fetch of the help page on 2026-11-30 (MG-423).)

- Claim (Page 'Edit note velocity in the Piano Roll Editor' (Velocity slider and tool; help tag; MIDI Out; multiple notes; Option and Option-Shift)): Velocity is changed by a slider or by dragging vertically over a note with the Velocity tool; a help tag shows the value while dragging and the note is heard as it changes when MIDI out is active; with several notes the velocity differences are kept and editing stops when any note reaches the lowest or highest value; a modifier lets each note continue to its own limit, another sets all to the same value.
- Method: Vendor product documentation (behaviour description).
- Limitations / opposing findings: Older (10.2.1) help page of one commercial DAW; states a 0..127 range whereas the song model uses 1..127 (0 is a note-off in MIDI); not usability evidence; no UI copied.
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Design hypothesis: Keeping relative velocities by default protects a phrase's internal dynamics, an explicit modifier for per-note limits avoids silent flattening, and hearing the note while the value changes helps choose a level by ear.
- Alternatives: Always clamp per note (loses shape silently); no audition while editing.
- Test: core.pianoroll_velocity (group drags stop at a limit, per-note mode clamps, audition re-trigger sequences); test_velocity_lane (Alt per-note drag, recording audition).
- Decision: Group drags keep differences and stop when a note reaches 1 or 127; Alt continues each note to its own limit; the dragged note is auditioned at its previewed velocity through the roll's audition output, re-sounded on every change, silent at the end.
- Informs: MG-423

**S616** MIDI Association (current web edition (MIDI 1.0 specification tables)). *MIDI 1.0 Control Change Messages (Data Bytes)*. midi.org specification reference (official). No DOI; <https://midi.org/midi-1-0-control-change-messages>. Accessed 2026-11-30; verification: official page (Read-only fetch of the table on 2026-11-30 (MG-424).)

- Claim (Control change table: 0/32 Bank Select, 1 Modulation, 6/38 Data Entry, 11 Expression, 64 Damper Pedal, 96-101 Data Increment/Decrement, NRPN, RPN; 120-127 Channel Mode Messages; RPN 0 Pitch Bend Sensitivity): Controller 64 (damper/sustain) is off for values 63 or lower and on for 64 or higher; controllers 0/32 select banks, 6/38 enter data for the selected RPN/NRPN, 96/97 step it, 98-101 select NRPN/RPN parameters; 120-127 are channel mode messages (all sound off, reset all controllers, local control, all notes off, omni/mono/poly) rather than sound parameters; 1 is modulation and 11 expression.
- Method: Standards body specification table.
- Limitations / opposing findings: Reference table only; receiving instruments may interpret controllers differently; pitch-bend value range follows the 14-bit message format and the export's existing clamp (-8192..8191).
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Design hypothesis: Excluding parameter-selection, data-entry, bank and channel-mode numbers from drawable lanes prevents accidental instrument state changes, and writing sustain only as 0/127 matches how receivers interpret the pedal.
- Alternatives: Allow any controller number (risky); a separate list duplicating the export policy (two authorities).
- Test: core.pianoroll_expression (all 128 numbers equal to the export policy; sustain values 0/127 only); test_expression_lane (reserved controller refused, sustain drawing).
- Decision: Lanes accept controllers 0..119 that exporter::isReservedController does not reserve (0, 6, 32, 38, 96-101 refused; 120-127 out of range); the sustain lane is controller 64 with values thresholded to 0/127.
- Informs: MG-424

**S617** Ableton AG (2026 (Live 12 manual, current)). *Live 12 Reference Manual: Clip Envelopes, 27.4 MIDI Controller Clip Envelopes (with 27.1 and 27.2.2)*. Ableton Live 12 Reference Manual (official). No DOI; <https://www.ableton.com/en/manual/clip-envelopes/>. Accessed 2026-11-30; verification: official page (Read-only fetch of the manual chapter on 2026-11-30 (MG-424); sections 27.4, 27.1 and 27.2.2 read.)

- Claim (27.4 MIDI Controller Clip Envelopes; 27.1 envelope editing (clear envelope); 27.2.2 draw mode with grid steps): MIDI clips have controller envelopes chosen per controller (numbers up to 119, plus pitch bend), created by drawing steps or placing breakpoints, editable for recorded or imported controller data; envelopes can be cleared; envelope drawing follows the editing grid.
- Method: Vendor product documentation (behaviour description).
- Limitations / opposing findings: One commercial DAW's documented behaviour; the chapter does not describe export of controller envelopes or erasing single points; breakpoint editing is not adopted here; no UI copied.
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Design hypothesis: Per-lane controller curves drawn as grid steps over the note timeline, with span erase, let musicians shape sustain, modulation, expression and bend in context with the notes.
- Alternatives: Breakpoint curves with interpolation at playback; per-pixel freehand points.
- Test: core.pianoroll_expression (line drawing on the grid, span replacement oracle, canonical order and export order); test_expression_lane (draw, erase, cancel).
- Decision: Expression lanes draw straight lines as points on the roll's grid (one beat without snapping), replacing the lane's points inside the drawn span; Alt-drag erases a span; every gesture is one edit through the edit sink.
- Informs: MG-424

**S618** Ableton AG (2026 (Live 12 manual, current)). *Live 12 Reference Manual: Editing MIDI, 10.6 Folding and Scales (Scale Mode, Highlight Scale, Fold to Scale)*. Ableton Live 12 Reference Manual (official). No DOI; <https://www.ableton.com/en/manual/editing-midi/>. Accessed 2026-11-30; verification: official page (Read-only fetch of the manual chapter on 2026-11-30 (MG-425); section 10.6 read.)

- Claim (10.6 Folding and Scales: Scale Mode, Highlight Scale (K), Fold to Scale (G)): With a clip scale set, the note editor can highlight the key tracks that belong to the selected scale, with a stronger highlight for the root on the piano ruler, toggled with a key (K) or menu; folding to the scale hides other key tracks except those holding notes; the section describes no chord highlighting.
- Method: Vendor product documentation (behaviour description).
- Limitations / opposing findings: One commercial DAW's documented behaviour; one scale per clip rather than key changes along the timeline; no chord guides; colour cues only as described; no UI copied.
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Design hypothesis: Marking the rows of the scale in force (and its tonic) behind the notes helps musicians place and check pitches, and a single key toggles it without changing any note.
- Alternatives: Fold to scale (hides rows; not adopted); snapping notes to the scale (changes notes; out of scope).
- Test: core.pianoroll_guides (scale regions over key changes vs an independent per-column reference); test_layered_roll_guides (K toggles).
- Decision: The roll draws scale guides for the key in force at each time (initial key, then each key change from its bar) with a dotted pattern and outlined tonic rows, toggled with K; chord guides extend the idea to the song's chord progression (J); both start off and never change notes.
- Informs: MG-425

**S619** W3C Web Accessibility Initiative (2023 (WCAG 2.2 Understanding document, current)). *Understanding Success Criterion 1.4.1: Use of Color (WCAG 2.2)*. W3C WAI Understanding WCAG 2.2 (official). No DOI; <https://www.w3.org/WAI/WCAG22/Understanding/use-of-color.html>. Accessed 2026-11-30; verification: official page (Read-only fetch of the Understanding page on 2026-11-30 (MG-425).)

- Claim (Success Criterion 1.4.1 Use of Color (Level A): intent and sufficient techniques): Colour must not be the only visual means of conveying information, so that people with colour vision deficiencies, partial sight or limited-colour displays can perceive it; sufficient techniques add text, icons, numbers or patterns alongside colour.
- Method: Standards body guidance (accessibility success criterion with techniques).
- Limitations / opposing findings: Web content guidance applied to a native drawing surface by analogy; it does not prescribe specific patterns; not a usability study.
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Design hypothesis: Giving scale and chord marks distinct fill patterns, outlines for the tonic/root and text labels for each region keeps the guides readable without relying on colour.
- Alternatives: Colour tints only; legend-only explanation.
- Test: core.pianoroll_guides (every guide batch patterned or outlined; every visible region labelled); test_layered_roll_guides.
- Decision: Scale guides use a dotted pattern, chord guides a diagonal pattern, tonic and root rows a thick outline, and each region a text label ("Key: C major", chord symbol); the accessible description states the key and chord at the reference position.
- Informs: MG-425
### Round 3 arrangement template sources (MG-442)

**S620** Apple Inc. (2018 (Logic Pro X 10.4 guide, archived help page)). *Logic Pro X User Guide (10.4): Edit arrangement markers*. help.apple.com, Logic Pro X User Guide. No DOI; <https://help.apple.com/logicpro/mac/10.4/en.lproj/lgcpf7c0a3d7.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-442 research); the current support.apple.com version of the same article returned only the guide's table of contents and is not relied on.).

- Claim (Edit arrangement markers: move, copy, replace and delete arrangement markers; note on locked tracks): Moving or copying an arrangement marker moves or copies everything in that section of the project - all regions, markers on every track and automation points; dropping a marker onto another swaps the two sections with their content; deleting or moving a marker closes the gap; locked tracks should be unlocked before editing arrangement markers.
- Limitations / opposing findings: Describes an older Logic Pro version's product behaviour, not an evaluation of usability; MidiGenesis re-arranges into a new alternative instead of editing the project in place.
- Provenance / licence: Apple documentation paraphrased; no text, artwork or UI copied.
- Design hypothesis: Musicians expect section-level rearrangement to carry every track's material, and a lock to stop it rather than be silently bypassed.
- Alternatives: Notes-only rearrangement (rejected: harmony and controllers desynchronise); skipping locked tracks silently (rejected: hidden partial result).
- Test: tests/core_standalone/arrangement_templates_check.cpp (placement oracle; lock refusals)
- Decision: MG-442: a template section receives all material owned by its source section (notes, controller events, chords, key context on every track); adaptation fails closed and lists the locks it would break instead of skipping locked tracks.
- Informs: MG-442, MG-443


### Round 3 region lock sources (MG-443)

**S621** Fender Musical Instruments Corporation (2026 (living manual)). *Fender Studio Pro manual: Lock Tracks or Events*. fenderstudiopromanual.fender.com. No DOI; <https://fenderstudiopromanual.fender.com/en/Content/Editing_Topics/Lock_Track_Lock_Event.htm>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-443 research).).

- Claim (Track Lock; Event Lock (Time Lock, Edit Lock); how locks are shown; what remains allowed on a locked track): A locked track blocks adding, deleting, recording and pasting events and arranger moves, while mute, solo, reorder, colour and rename stay allowed; event locks separately block moving in time (time lock) and changing contents (edit lock); locks are shown with small icons; locking is recorded in undo history.
- Limitations / opposing findings: Describes one product's behaviour, not a usability evaluation; MidiGenesis protects time ranges rather than whole events and uses one strict lock per region.
- Provenance / licence: Fender documentation paraphrased; no text, artwork or UI copied.
- Design hypothesis: Musicians expect a lock to block content changes but not playback or mixing, and to see it with a non-colour cue.
- Alternatives: Separate time and edit locks per region (deferred); hiding or muting locked material (rejected: locks are about protection, not visibility).
- Test: tests/core_standalone/region_locks_check.cpp (boundary matrix); tests/gui/test_region_lock_panel.cpp
- Decision: MG-443: a region lock refuses any change to protected material (add, delete, move, resize, alter) inside an exact range, leaves visibility and mixing untouched, is shown with a lock glyph and text (not colour alone), and adding or removing it is one undo step by the person.
- Informs: MG-443


### Round 3 agent overlay sources (MG-444)

**S622** Katie Sherwin, Nielsen Norman Group (2014). *Progress Indicators Make a Slow System Less Insufferable*. nngroup.com. No DOI; <https://www.nngroup.com/articles/progress-indicators/>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-444 research).).

- Claim (Wait-Animation Progress Indicators (looped vs percent-done); Conclusion): Percent-done indicators suit long waits, and a count of processed items (for example 3 of 50) helps users judge progress when step durations vary; inaccurate time estimates damage credibility, and indicators that race ahead then stall frustrate users.
- Limitations / opposing findings: About waiting for system operations, not about AI task status; guidance, not experimental evidence.
- Provenance / licence: Article paraphrased; nothing copied.
- Design hypothesis: Exact counts and stored states keep the overlay credible where an estimated percentage would mislead.
- Alternatives: Per-task percentage or estimated remaining time (rejected: no measured basis; violates the acceptance gate).
- Test: tests/core_standalone/agent_overlay_check.cpp (no '%' in any text; counts equal hand-computed values)
- Decision: MG-444: the agent overlay shows stored status words and exact counts (proposals, candidates, notes added/removed/changed) and never a percentage, progress bar or time estimate, because agent work has no measured duration.
- Informs: MG-444


### Round 3 timeline comparison sources (MG-445)

**S623** Michael Gleicher (University of Wisconsin-Madison Graphics Group) (2025). *Considerations for Visualizing Comparison*. pages.graphics.cs.wisc.edu (Visualization Snacks). No DOI; <https://pages.graphics.cs.wisc.edu/VisSnacks/papers/comparison>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-445 research); the 2011 journal article (DOI 10.1177/1473871611416549) returned HTTP 403 and is not relied on.).

- Claim (Discussion of the three comparative design categories): Comparison designs fall into juxtaposition (separate views with their own coordinate systems), superposition (items overlaid in one shared coordinate system) and explicit encoding (the relationship computed and shown directly); the author notes the categories are loosely defined and the underlying concepts matter more than the labels.
- Limitations / opposing findings: A summary page, not the peer-reviewed article; no task-performance data for timeline comparison.
- Provenance / licence: Paraphrased; nothing copied.
- Design hypothesis: Combining juxtaposition with explicit encoding lets the musician see where and what changed without editing either version.
- Alternatives: Text-only diff (rejected: no spatial overview); overlay only (rejected: dense tracks occlude each other).
- Test: tests/gui/test_timeline_compare_panel.cpp (synchronized viewports, overlay); tests/core_standalone/timeline_compare_check.cpp
- Decision: MG-445: offer side by side (juxtaposition on one shared tick axis with synchronized scroll and zoom), overlay (the after timeline with differences drawn in the same coordinates) and an explicit text list of differences in both modes.
- Informs: MG-445


### Round 3 arrangement integration sources (MG-446)

**S624** Luc Moreau, Paolo Missier (eds.), W3C Provenance Working Group (2013). *PROV-DM: The PROV Data Model*. W3C Recommendation, 30 April 2013. No DOI; <https://www.w3.org/TR/prov-dm/>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-446 research); sections 2.1.1-2.1.3 read.).

- Claim (Section 2.1 (overview): 2.1.1 entity, activity, generation; 2.1.2 derivation; 2.1.3 agent, attribution, association): Provenance is described with entities (things), activities (that act on entities over time) and agents (bearing responsibility); generation links an entity to the activity that produced it, derivation links an entity to a pre-existing entity, and attribution ascribes an entity to an agent.
- Limitations / opposing findings: A data model, not a requirement for version control; MidiGenesis stores author, reason, parents and fork points in its own schema and does not export PROV.
- Provenance / licence: W3C document paraphrased; nothing copied.
- Design hypothesis: Checking who made which version from which version proves provenance better than branch names alone.
- Alternatives: Branch-name checks only (rejected: names do not prove authorship or derivation).
- Test: tests/core_standalone/arrangement_integration_check.cpp (provenance after restart); tests/gui/test_arrangement_integration.cpp
- Decision: MG-446: branch provenance is checked after restart as generation (each version's commit), attribution (author: the person or agent:<role>) and derivation (the alternative's fork point and the candidate's parent).
- Informs: MG-446


**S650** Git project (living document). *git-merge-base: find as good common ancestors as possible for a merge*. Git reference manual (git-scm.com). No DOI; <https://git-scm.com/docs/git-merge-base>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-377 research); DESCRIPTION, OPERATION MODES and DISCUSSION read.).

- Claim (DESCRIPTION; OPERATION MODES (--is-ancestor); DISCUSSION (criss-cross example)): A merge base is a best common ancestor of two commits: a common ancestor is better than another when the other is its ancestor, and a pair can have several best common ancestors after criss-cross merges, in which case the plain command does not specify which one it prints; --is-ancestor tests whether one commit is an ancestor of another.
- Limitations / opposing findings: Describes Git's text-file history, not structured music versions; it does not prescribe how to choose among several best common ancestors.
- Provenance / licence: Git documentation paraphrased; nothing copied.
- Design hypothesis: A unique, deterministic common ancestor is enough for version diff fixtures and avoids unspecified choices.
- Alternatives: Return every best common ancestor now (deferred: no consumer yet); pick by creation time (rejected: clocks may be equal or skewed).
- Test: core.workspace_revision_graph_standalone checkNavigation (hand-computed oracle)
- Decision: MG-377: the revision graph answers isAncestor (a version is its own ancestor) and a deterministic nearest common ancestor (the common ancestor with the highest sequence); richer merge-base rules for criss-cross histories are left to MG-384/MG-385.
- Informs: MG-377

**S651** SQLite project (D. R. Hipp et al.) (living document). *Atomic Commit In SQLite*. sqlite.org. No DOI; <https://www.sqlite.org/atomiccommit.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-377 research); sections 1-4 and 9 read.).

- Claim (Sections 1 (Introduction), 2 (Hardware Assumptions), 3 (Single File Commit), 4 (Rollback), 9 (Things That Can Go Wrong)): SQLite makes the changes of one transaction appear all or nothing even when the operating system crashes or power fails during the commit, under stated assumptions about sector writes, working flush calls, file deletion and locking; broken locking, flushes that do not reach the disk and removed hot journals can defeat it.
- Limitations / opposing findings: The article describes the rollback-journal mode; the workspace uses WAL mode, whose mechanism differs. Guarantees depend on hardware and file system honesty and are not tested here.
- Provenance / licence: SQLite documentation (public domain) paraphrased; nothing copied.
- Design hypothesis: One transaction per commit gives atomic head updates without a second recovery mechanism.
- Alternatives: Write the head in a separate step with a repair pass on open (rejected: a window where the head names a missing version).
- Test: core.workspace_revision_graph_standalone checkAtomicHead; test_workspace_versions graphGuardAndReopen
- Decision: MG-377: a new version, its parent links, the branch head change and its event stay in one write transaction, so the head moves atomically; storage additionally refuses head moves that are not forward. Power-loss behaviour is not claimed beyond the engine's documented assumptions.
- Informs: MG-377

**S652** S. Chacon and B. Straub (2014 (2nd edition, online)). *Pro Git, section 10.2 Git Internals - Git Objects*. git-scm.com book. No DOI; <https://git-scm.com/book/en/v2/Git-Internals-Git-Objects>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-377 research); Git Objects, Tree Objects, Commit Objects and Object Storage read.).

- Claim (Section 10.2: Git Objects (introduction), Commit Objects, Object Storage): Git is a content-addressable store: an object's name is the hash of a type header plus its content, so equal content has the same name and changed content a new one; commit objects name a top-level tree and their parent commits, forming the history graph.
- Limitations / opposing findings: Immutability and deduplication follow from the design but are not stated in these words; Git uses SHA-1 while the workspace uses SHA-256 over canonical bytes.
- Provenance / licence: Pro Git is CC BY-NC-SA 3.0; paraphrased, nothing copied.
- Design hypothesis: Content addressing makes silent alteration of a stored version detectable and lets alternatives share unchanged material.
- Alternatives: Store a mutable current score plus a change log (rejected: rewrites possible, no content identity).
- Test: core.workspace_revision_graph_standalone checkDamagedRecordSets (content); core.workspace_branch_creation_standalone (shared blobs)
- Decision: MG-377: revision nodes are immutable records named by the content hash of their canonical envelope with ordered parent links; the graph check recomputes every component hash and compares it with the record. MG-381: a new branch only adds a head that names an existing version, so all content blobs stay shared.
- Informs: MG-377, MG-381

**S653** L. Moreau and P. Missier (eds.), W3C Provenance Working Group (2013 (Recommendation of 30 April 2013)). *PROV-DM: The PROV Data Model (W3C Recommendation)*. W3C Technical Report. No DOI; <https://www.w3.org/TR/prov-dm/>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-378 research); sections 2.1 and 5.1-5.3 read (the first two thirds of the page).).

- Claim (Sections 2.1.1-2.1.3 (overview); 5.1.3 Generation; 5.2.1 Derivation; 5.3.1 Agent types; 5.3.2 Attribution; 5.3.3 Association; 5.3.4 Delegation): Provenance is modelled with entities, activities that generate or use them, and agents that bear responsibility; generation, derivation (an update yielding a new entity), attribution of an entity to an agent and association of an agent with an activity are distinct relations, and agents may be persons, organizations or software agents, possibly acting on behalf of another agent.
- Limitations / opposing findings: A general provenance vocabulary, not a music or version-control standard; MidiGenesis does not emit PROV serializations, it borrows the distinctions. The last third of the page was not read.
- Provenance / licence: W3C document (W3C document licence) paraphrased; nothing copied.
- Design hypothesis: Separating attribution (who), activity (operation) and derivation (base and result) lets every accepted change be traced without a raw provider transcript.
- Alternatives: Free-text author strings only (rejected: not machine-checkable); store the provider transcript as provenance (rejected: transcripts are optional, off by default and private).
- Test: core.workspace_revision_metadata_standalone
- Decision: MG-378: every version records who is responsible (author type person/agent/system and role), the operation that produced it, what it was derived from (base revision and hash) and its result hash; a provider profile and model are recorded only as the software agent an agent role acted through, never as the author, and never with credentials or transcripts.
- Informs: MG-378

**S654** Free Software Foundation (living document). *GNU Emacs Manual, section Undo*. gnu.org (GNU Emacs Manual). No DOI; <https://www.gnu.org/software/emacs/manual/html_node/emacs/Undo.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-379 research); the Undo node only.).

- Claim (Undo node: undo, undo-only, undo-redo, undo-limit / undo-strong-limit / undo-outer-limit): Emacs records undo as changes in the buffer's history: undo commands themselves become undoable once another command breaks the sequence, undo-only continues undoing without redoing, undo-redo undoes previous undos, and the record is bounded by byte limits.
- Limitations / opposing findings: A text editor's in-memory undo of one buffer, not a persistent multi-user song history; its limits discard old records, which the workspace history never does.
- Provenance / licence: GNU Emacs Manual (GNU FDL) paraphrased; nothing copied.
- Design hypothesis: Append-only undo keeps every state recoverable while explicit undo/redo stacks preserve the expected redo behaviour.
- Alternatives: Emacs-style undo of undos without a redo stack (rejected: unfamiliar to musicians used to DAW undo/redo); moving the branch head back (rejected: rewrites history).
- Test: core.workspace_persistent_undo_standalone; test_workspace_versions undoAfterReopen
- Decision: MG-379: undo and redo append versions (undo is itself history), while the familiar linear undo/redo semantics are kept as explicit stacks whose state is derived from durable per-version records, so they survive a restart; a new change clears redo as in common editors.
- Informs: MG-379

**S655** Git project (living document). *git-tag: create, list, delete or verify tags*. Git reference manual (git-scm.com). No DOI; <https://git-scm.com/docs/git-tag>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-380 research); DESCRIPTION and DISCUSSION (On Re-tagging) read.).

- Claim (DESCRIPTION; DISCUSSION - On Re-tagging): A tag is a reference that names a specific object, usually a commit; lightweight tags are plain names while annotated tags store tagger, date and message; the manual advises against moving a tag others may have seen and recommends a new name instead.
- Limitations / opposing findings: Git tags are shared references in distributed repositories; a local song workspace has a single owner, so the re-tagging social problem is weaker.
- Provenance / licence: Git documentation paraphrased; nothing copied.
- Design hypothesis: Names that always resolve to the same verified content are trustworthy reference points for restore and comparison.
- Alternatives: Mutable labels that follow the branch head (rejected: a name could silently change meaning); names stored only in view preferences (rejected: not part of history, lost in exports).
- Test: core.workspace_named_versions_standalone
- Decision: MG-380: a named version is a bookmark naming one immutable revision together with its content hash; a name is never silently moved to other content - renaming or re-pointing is an explicit remove-then-name recorded in history.
- Informs: MG-380

**S657** Git project (living document). *git-check-ref-format: ensures that a reference name is well formed*. Git reference manual (git-scm.com). No DOI; <https://git-scm.com/docs/git-check-ref-format>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-380 research); the numbered rules in DESCRIPTION read.).

- Claim (DESCRIPTION, rules 1-10): Reference names follow explicit rules: no ASCII control characters, no space, tilde, caret, colon, question mark, asterisk, open bracket or backslash, no consecutive dots or slashes, no leading or trailing slash, no trailing dot and no '@{' sequence.
- Limitations / opposing findings: The rules protect Git's revision syntax and file-system storage of refs; musicians' version names need readable Unicode and spaces, so only the control-character and length aspects carry over.
- Provenance / licence: Git documentation paraphrased; nothing copied.
- Design hypothesis: A small, explicit validity rule avoids confusable or invisible names without forcing technical naming on musicians.
- Alternatives: Git ref rules verbatim (rejected: forbid spaces and readable names); no rule (rejected: control characters and invisible duplicates).
- Test: core.workspace_named_versions_standalone (name validation)
- Decision: MG-380: version names are 1..128 bytes of valid UTF-8 without control characters, trimmed of surrounding spaces and unique ignoring ASCII case; spaces and non-ASCII letters are allowed because names are labels, never file names or query syntax.
- Informs: MG-380
### Round 3 MIDI device, recording, export and playback accessibility sources (MG-521..MG-525)

**S600** Microsoft (2024). *midiInOpen function (mmeapi.h)*. learn.microsoft.com. No DOI; <https://learn.microsoft.com/en-us/windows/win32/api/mmeapi/nf-mmeapi-midiinopen>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-521 research)).

- Claim (Parameters (fdwOpen: CALLBACK_FUNCTION); Return value; Remarks): midiInOpen opens one input device by an index from 0 to midiInGetNumDevs minus one. With CALLBACK_FUNCTION the driver calls a procedure with MIM_OPEN, MIM_CLOSE, MIM_DATA, MIM_ERROR and related messages. Opening a device that is already in use fails with MMSYSERR_ALLOCATED, and an index out of range fails with MMSYSERR_BADDEVICEID.
- Limitations / opposing findings: Device indices are not stable identities: they can change when devices are added or removed, so the adapter matches by name. The page does not say which thread the callback runs on or what it may call.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied.
- Design hypothesis: Re-resolving by name before every open avoids opening the wrong device after hot-plug.
- Alternatives: Remembering the index only (rejected: indices shift).
- Test: tests/gui/test_midi_input.cpp deviceSelectionAndErrors
- Decision: MG-521: the WinMM adapter opens by index after re-resolving the remembered device name. Busy and out-of-range errors become user-facing reasons (midi.device_busy, midi.device_missing). The callback only copies the message and posts it to the service thread.
- Informs: MG-521

**S601** Microsoft (2021). *MIM_DATA message (Mmsystem.h)*. learn.microsoft.com. No DOI; <https://learn.microsoft.com/en-us/windows/win32/multimedia/mim-data>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-521 research)).

- Claim (Parameters (dwMidiMessage, dwTimestamp); Remarks): dwParam1 packs the status byte in the lowest byte and the two data bytes above it. dwParam2 is the time the driver received the message, in milliseconds from zero at midiInStart. Input from a port has running status expanded, so every message carries its status byte. System-exclusive data does not arrive as MIM_DATA.
- Limitations / opposing findings: Millisecond resolution only. The page says nothing about clock drift relative to other clocks.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied.
- Design hypothesis: Driver timestamps keep the timing of a take independent of event-loop delays.
- Alternatives: Stamping on arrival in the Qt thread (rejected: adds event-loop jitter).
- Test: tests/unit/test_midi_live.cpp decodesPackedShortMessages; tests/unit/test_midi_recording.cpp
- Decision: MG-521/522: the decoder reads status and data bytes from the packed value. Recording uses the driver timestamp (ms since start) as the take clock, so capture timing does not depend on the UI thread. System-exclusive data is ignored.
- Informs: MG-521, MG-522

**S602** Microsoft (living page). *Windows MIDI Services overview*. microsoft.github.io/MIDI. No DOI; <https://microsoft.github.io/MIDI/overview>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-521 research)).

- Claim (Changes from the past; Backwards compatibility; SDK Reference for Software Developers): Windows MIDI Services reroutes the existing WinMM and WinRT MIDI 1.0 APIs through the new MIDI service instead of straight to device drivers. As a result, WinMM applications no longer lock ports, can share them with other clients, and can reach ports created from MIDI 2.0 endpoints at the MIDI 1.0 level. New capabilities such as scheduled messages and virtual devices need the new SDK.
- Limitations / opposing findings: The SDK is not part of the installed Windows 10.0.26100 SDK; only the older WinRT Windows.Devices.Midi headers are present. Port-sharing behaviour depends on the service being installed on the machine.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied.
- Design hypothesis: WinMM keeps a single native path on every supported Windows build and gains port sharing where the service is installed.
- Alternatives: Windows MIDI Services App SDK (not installed; needs a separate SDK and runtime); WinRT Windows.Devices.Midi (rejected: needs app/COM apartment set-up and offers no extra value for MIDI 1.0).
- Test: docs/lab/engineering/rounds/round3/research/mg-521-midi-input.md (API decision)
- Decision: MG-521/523: the adapters use WinMM (mmeapi.h, Winmm.lib). This works with and without Windows MIDI Services, and the new SDK is recorded as unavailable. No MIDI 2.0 features are claimed.
- Informs: MG-521, MG-523

**S605** Ableton (2024). *Live 12 Reference Manual, 10.5.11 Quantizing Notes*. ableton.com. No DOI; <https://www.ableton.com/en/manual/editing-midi/>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-522 research)).

- Claim (10 Editing MIDI; 10.5.11 Quantizing Notes): Notes can be quantized while recording, by snapping to the grid, or with a quantize tool. The tool sets the grid value and whether note starts and ends move, and an Amount control moves notes only a percentage of the way toward the grid, so the result does not have to sound strictly quantized.
- Limitations / opposing findings: Product manual; describes one DAW's behaviour, not a standard.
- Provenance / licence: Ableton documentation paraphrased; nothing copied.
- Design hypothesis: Quantizing as a preview with a strength control keeps the timing of the performance under the musician's control.
- Alternatives: Always quantizing on input (rejected: destroys the performance and cannot be undone before committing).
- Test: tests/unit/test_midi_recording.cpp quantizePreviewDoesNotMutate
- Decision: MG-522: the take review shows a quantize preview (grid and strength in percent, starts only) alongside the raw take. The user keeps either the raw or the quantized notes, and the preview never edits the song.
- Informs: MG-522

**S603** Microsoft (2024). *midiOutShortMsg function (mmeapi.h)*. learn.microsoft.com. No DOI; <https://learn.microsoft.com/en-us/windows/win32/api/mmeapi/nf-mmeapi-midioutshortmsg>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-523 research)).

- Claim (Parameters (dwMsg packing); Return value; Remarks): A short message is packed with the status byte in the lowest byte and the data bytes above it. The call may not return until the message has been sent. It can fail with MIDIERR_NOTREADY when the hardware is busy, or MMSYSERR_INVALHANDLE when the handle is invalid.
- Limitations / opposing findings: Synchronous send with no timestamped scheduling, so timing comes from the caller's clock.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied.
- Design hypothesis: Caller-side scheduling with a monotonic clock is testable through a mock clock and a mock port.
- Alternatives: midiStream* buffered output (deferred: harder to stop instantly and to test).
- Test: tests/gui/test_midi_output.cpp
- Decision: MG-523: the output scheduler sends messages from the service thread at their due time, using a monotonic clock. Send failures are reported, and an invalid handle is treated as device loss followed by a safe stop.
- Informs: MG-523

**S604** Microsoft (2024). *midiOutReset function (mmeapi.h)*. learn.microsoft.com. No DOI; <https://learn.microsoft.com/en-us/windows/win32/api/mmeapi/nf-mmeapi-midioutreset>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-523 research)).

- Claim (Remarks): midiOutReset turns off every note on every channel. It does this by sending a note-off for each note on each channel and switching the sustain controller off on each channel. Pending system-exclusive buffers are returned without an EOX byte.
- Limitations / opposing findings: It does not reset other controllers or programs.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied.
- Design hypothesis: Explicit messages make the reset observable on the mock port; midiOutReset is a backstop on real hardware.
- Alternatives: midiOutReset alone (rejected: not observable in mock tests and leaves controllers set).
- Test: tests/gui/test_midi_output.cpp safeResetSilencesEveryChannel
- Decision: MG-523: a safe reset first sends explicit note-offs for the notes the scheduler knows are sounding. It then sends sustain off, All Notes Off (CC 123), All Sound Off (CC 120) and Reset All Controllers (CC 121) on all 16 channels, and on the real device it finishes with midiOutReset.
- Informs: MG-523

**S606** Microsoft (2020). *Confirmations (Windows desktop design guidelines)*. learn.microsoft.com. No DOI; <https://learn.microsoft.com/en-us/windows/win32/uxguide/mess-confirm>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-524 research)).

- Claim (Design concepts (Provide all the information); Guidelines: Commit buttons, Default values): Confirm only actions with significant or unintended consequences that cannot easily be undone, and give enough information to decide, such as which files are affected. Use Yes/No or specific commit buttons rather than OK/Cancel. For risky actions, make the safe choice (do not proceed) the default.
- Limitations / opposing findings: Written for Windows 7; Microsoft notes that the presentation is dated, although the principles still apply.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied.
- Design hypothesis: Naming the affected files and defaulting to the safe choice prevents accidental overwrites without adding needless dialogs.
- Alternatives: Always confirming (rejected: routine confirmations train people to click through them).
- Test: tests/gui/test_export_assistant.cpp overwriteNeedsExplicitConfirmation
- Decision: MG-524: overwriting existing files requires a confirmation that names the files to be replaced, with buttons labelled 'Replace files' and 'Cancel' and Cancel as the default. An empty or new target folder needs no confirmation.
- Informs: MG-524

**S607** Microsoft (2020). *Wizards (Windows desktop design guidelines)*. learn.microsoft.com. No DOI; <https://learn.microsoft.com/en-us/windows/win32/uxguide/win-wizards>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-524 research)).

- Claim (Is this the right user interface?; Guidelines: Commit buttons, Wizard pages (Commit pages, Summary pages)): Use a wizard only for a multi-step task, and prefer a single dialog when the choices need not be made in order. The commit button should name the action (for example, Print) rather than Next or Finish. A summary before committing is justified when the action is not obvious from the input or carries risk.
- Limitations / opposing findings: Written for Windows 7 (dated presentation).
- Provenance / licence: Microsoft documentation paraphrased; nothing copied.
- Design hypothesis: A single dialog showing the file plan fits a task whose choices are independent of each other.
- Alternatives: Multi-page QWizard (rejected: the choices are independent and not sequential).
- Test: tests/gui/test_export_assistant.cpp planListsEveryFile
- Decision: MG-524: the export assistant is one dialog rather than a multi-page wizard. It lists the items to export, the target folder, and a plan of every file that will be written, and its commit button is labelled 'Export'.
- Informs: MG-524

**S608** W3C WAI (2023). *Understanding SC 4.1.3: Status Messages (WCAG 2.2)*. w3.org. No DOI; <https://www.w3.org/WAI/WCAG22/Understanding/status-messages.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-525 research)).

- Claim (Intent; Examples (status message examples)): A status message reports the result of an action, a waiting state, progress or errors without changing the context. It must be programmatically identifiable so that assistive technology can present it without the message taking focus. Progress updates and result counts are typical examples.
- Limitations / opposing findings: Web guidance; desktop applications apply it by analogy through the platform accessibility API.
- Provenance / licence: W3C WAI documentation paraphrased; nothing copied.
- Design hypothesis: Announcing transport changes without moving focus keeps keyboard users in place while still informing them.
- Alternatives: Moving focus to the transport on play (rejected: changes context); announcing every tick (rejected: too verbose).
- Test: tests/gui/test_playback_accessibility.cpp
- Decision: MG-525: the transport status is a named, focus-less status label (role StatusBar). It reports state, position, track and loop to assistive technology through name and description change events, sent on state changes and at most once per second while playing. Updates never move the focus.
- Informs: MG-525

**S609** The Qt Company (living page). *QAccessible Class (Qt 6)*. doc.qt.io. No DOI; <https://doc.qt.io/qt-6/qaccessible.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-525 research)).

- Claim (updateAccessibility(); enum Event (NameChanged, DescriptionChanged, Alert); enum Role (StatusBar)): Servers call updateAccessibility to tell clients about changes, and should check isActive first to skip costly notifications. NameChanged and DescriptionChanged events report property changes. StatusBar is a role for status bars.
- Limitations / opposing findings: The class page does not say how each screen reader announces these events.
- Provenance / licence: The Qt Company documentation paraphrased; nothing copied.
- Design hypothesis: Change events tied to real changes let a screen reader report status without chatter.
- Alternatives: Custom live-region emulation (not available in Qt Widgets).
- Test: tests/gui/test_playback_accessibility.cpp
- Decision: MG-525: the status label sends DescriptionChanged with QAccessible::updateAccessibility only when the text has changed, and does not change focus.
- Informs: MG-525
### Round 3 saving and recovery sources (MG-342..MG-346)

Added 2026-11-30 for manual edit autosave, periodic checkpoints, WAL maintenance, graceful shutdown and startup recovery; Round 3 entries also record design hypothesis, alternatives and test. Feature notes: docs/lab/engineering/rounds/round3/research/.

**S640** The Qt Company (living document (Qt 6)). *QTimer Class (Qt 6)*. Qt 6 documentation (doc.qt.io). No DOI; <https://doc.qt.io/qt-6/qtimer.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-342 research)).

- Claim (Detailed Description; Accuracy and Timer Resolution; start(); singleShot and timerType properties): A single-shot timer fires once; calling start() on a running timer stops and restarts it; the default coarse timer type may wake up early by up to 5% of the interval, and any timer can fire late when the system is busy (then timeout is emitted once).
- Limitations / opposing findings: Describes Qt's event-loop timers only; says nothing about storage. Timer wake-ups are approximate, so they cannot be the authority for when a deadline passed.
- Provenance / licence: Qt documentation paraphrased; nothing copied or committed.
- Design hypothesis: Driving the debounce from a restartable single-shot timer while the core decides due-ness from a monotonic clock makes the save time deterministic in tests and correct even when the timer wakes early.
- Alternatives: A dedicated sleeping thread (rejected: the attached store is owned by the GUI thread); trusting the timer wake-up as the deadline (rejected: coarse timers may fire early).
- Test: tests/core_standalone/workspace_autosave_check.cpp checkSingleEditDebounce; tests/gui/test_studio_autosave.cpp debouncedStoreAndBadge
- Decision: MG-342: EditAutosave takes caller-supplied milliseconds and stores only when its deadline passed; the studio re-arms a single-shot QTimer at the deadline and re-checks on every wake-up.
- Informs: MG-342, MG-343

**S641** Microsoft (living document). *What is AutoSave? (Microsoft 365 support)*. Microsoft Support (support.microsoft.com). No DOI; <https://support.microsoft.com/en-us/office/what-is-autosave-6d6bd723-ebfd-4e40-b5f6-ae6e8088f7a5>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-342 research)).

- Claim (What is AutoSave?; How often does it save / version history notes; Why is AutoSave disabled?): AutoSave in Word, Excel and PowerPoint saves a cloud-stored file automatically every few seconds while editing; version history adds a version at the first change and then roughly every 10 minutes; the page describes the on/off switch but no saved/saving status indicator.
- Limitations / opposing findings: Product help page for cloud-stored documents; no usability evidence about how users perceive save status; the 'few seconds' interval is not specified exactly.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied or committed.
- Design hypothesis: Saving finished edits within seconds without a Save command is an established expectation, and separating frequent saves from coarser history versions keeps history useful; an explicit status badge fills the indicator gap the page leaves open.
- Alternatives: Manual save only (rejected: section 5 item 4 requires automatic commit); a version per keystroke (rejected: floods history).
- Test: tests/core_standalone/workspace_autosave_check.cpp checkBurstAndMaxDelay and badge oracle
- Decision: MG-342: completed edits are stored after a 500 ms pause (2 s cap), bursts coalesce into one version, and the badge always states clean / unsaved / saving / saved (version N) / failed.
- Informs: MG-342

**S642** Microsoft (living document). *Help protect your files in case of a crash (Microsoft 365 support)*. Microsoft Support (support.microsoft.com). No DOI; <https://support.microsoft.com/en-us/office/collab-files/help-protect-your-files-in-case-of-a-crash>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-343 research)).

- Claim (Set AutoRecover interval; Tip (choosing an interval); Important (not a substitute for saving); Learn more (Document Recovery)): Office apps can save AutoRecover information every x minutes (File > Options > Save); a shorter interval limits how much work can be lost (the page suggests 5 or 10 minutes) while a longer one may make the app slightly faster; AutoRecover does not replace saving; after a crash a Document Recovery pane offers the recovered files.
- Limitations / opposing findings: Product help for document editors with minute-scale intervals; no measured loss or performance data; recovery copies are separate files, not checkpoints inside one database.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied or committed.
- Design hypothesis: Periodic recovery copies bound the loss of unfinished work to one interval while real saves stay event-driven; small text drafts make a seconds-scale interval affordable.
- Alternatives: Minute-scale intervals as in Office (rejected: section 5 sets 10 s); writing on every keystroke (rejected: write storms, no benefit).
- Test: tests/core_standalone/workspace_checkpoint_check.cpp checkTimer; tests/gui/test_studio_checkpoint.cpp
- Decision: MG-343: drafts and session data are checkpointed every 10 s while dirty (2..60 s configurable), at stage changes and at close; versions and AI results never wait for this timer.
- Informs: MG-343

**S643** The Qt Company (living document (Qt 6)). *QElapsedTimer Class (Qt 6)*. Qt 6 documentation (doc.qt.io). No DOI; <https://doc.qt.io/qt-6/qelapsedtimer.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-343 research)).

- Claim (Detailed Description; Reference Clocks; ClockType; isMonotonic()): QElapsedTimer uses the platform's monotonic reference clock (steady_clock since Qt 6.6; QueryPerformanceCounter on Windows), so elapsed times are unaffected by system time changes; values are comparable only within the same clock and must not be stored or sent elsewhere.
- Limitations / opposing findings: On Windows the reference may exclude sleep time; values are process-local and meaningless after a restart.
- Provenance / licence: Qt documentation paraphrased; nothing copied or committed.
- Design hypothesis: Scheduling checkpoints and autosave deadlines on a monotonic clock avoids missed or doubled writes when the wall clock changes; durable timestamps stay UTC (MG-318).
- Alternatives: Wall-clock time for deadlines (rejected: jumps with time changes); storing elapsed values (rejected: not comparable across runs).
- Test: tests/gui/test_studio_checkpoint.cpp (real elapsed time); core checks use simulated milliseconds
- Decision: MG-343: the studio passes QElapsedTimer milliseconds to the Qt-free schedulers; only UTC times are stored in checkpoints.
- Informs: MG-343

**S644** SQLite Consortium / D. Richard Hipp (sqlite.org) (living page). *Checkpoint a database (sqlite3_wal_checkpoint_v2)*. sqlite.org C/C++ interface reference. No DOI; <https://www.sqlite.org/c3ref/wal_checkpoint_v2.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-344 research)).

- Claim (Checkpoint modes (SQLITE_CHECKPOINT_PASSIVE, FULL, RESTART, TRUNCATE); output parameters pnLog/pnCkpt; SQLITE_BUSY cases): PASSIVE folds as many journal frames as possible without waiting for readers or writers and never calls the busy handler; FULL, RESTART and TRUNCATE wait (through the busy handler) for the writer lock and for readers, block new writers while pending, and TRUNCATE also resets the journal file to zero bytes; when the busy handler gives up they fold what they can and return busy; the log and checkpointed frame counts report progress.
- Limitations / opposing findings: Describes the engine contract only; says nothing about storage hardware or power loss; the pragma form returns the same three values as a row.
- Provenance / licence: SQLite documentation (public domain) paraphrased; nothing copied or committed.
- Design hypothesis: A passive fold that never waits plus a reset fold limited to a 50 ms busy timeout on a separate connection keeps the journal bounded without ever stalling the studio's writes; a partial fold is reported as deferred rather than as an error.
- Alternatives: FULL or RESTART folds (rejected: block writers while waiting for readers); relying only on the engine's automatic passive fold (rejected: never resets the file after a long reader).
- Test: tests/workspace_qt/test_workspace_journal.cpp; tests/core_standalone/workspace_journal_maintenance_check.cpp
- Decision: MG-344: passive fold from 4 MiB, reset fold from 64 MiB with a 50 ms busy timeout on the maintenance connection; busy or partial folds are deferred; maintenance never touches the save status.
- Informs: MG-344

**S645** SQLite Consortium / D. Richard Hipp (sqlite.org) (living page). *PRAGMA journal_size_limit and PRAGMA wal_checkpoint (SQLite pragma statements)*. sqlite.org. No DOI; <https://www.sqlite.org/pragma.html#pragma_journal_size_limit>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-344 research)).

- Claim (PRAGMA journal_size_limit; PRAGMA wal_checkpoint; PRAGMA wal_autocheckpoint): journal_size_limit caps the size of a leftover journal or write-ahead log file after a commit or log reset (default: no limit); wal_checkpoint(mode) runs a fold with PASSIVE/FULL/RESTART/TRUNCATE semantics and returns one row (busy flag, frames in the log, frames folded); wal_autocheckpoint sets the engine's automatic passive fold threshold (default 1000 pages).
- Limitations / opposing findings: Living page; the limit applies per connection and only to the named database; values must be read back to know they took effect.
- Provenance / licence: SQLite documentation (public domain) paraphrased; nothing copied or committed.
- Design hypothesis: Setting and reading back a 64 MiB journal size limit at every writable open bounds the file kept after a reset without changing durability settings.
- Alternatives: Leaving the default unlimited size (rejected: a reset leaves a large file behind); a zero limit (rejected: needless file truncation on every reset).
- Test: tests/workspace_qt/test_workspace_journal.cpp readOnlyAndPragma
- Decision: MG-344: journal_size_limit = 67108864 read back at writable opens (ws.store.pragma otherwise); folds use the pragma form outside transactions.
- Informs: MG-344

**S646** Microsoft (living document (page dated 2018-05-31)). *WM_QUERYENDSESSION message (WinUser.h)*. Microsoft Learn, Win32 API reference. No DOI; <https://learn.microsoft.com/en-us/windows/win32/shutdown/wm-queryendsession>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-345 research)).

- Claim (Return value; Remarks): Sent when the user ends the session or a shutdown function is called; applications should respect the user's intent, answer immediately and defer cleanup to WM_ENDSESSION; prompting at shutdown is not recommended, and after about five seconds Windows shows the applications that block shutdown.
- Limitations / opposing findings: Windows message contract only; says nothing about how quickly a particular application can save; Qt translates it into its own session-management signals.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied or committed.
- Design hypothesis: Running the same close sequence without any prompt at session end keeps data safe without blocking the user's logoff.
- Alternatives: Prompting on logoff (rejected: discouraged and may be cut off); doing nothing at session end (rejected: pending edits and the close record would be lost).
- Test: tests/core_standalone/workspace_shutdown_check.cpp (the non-interactive sequence); the real logoff path is not exercised by automation
- Decision: MG-345: QGuiApplication::commitDataRequest runs StudioDocument::shutdown without prompts; window close stays interactive only when a save failed.
- Informs: MG-345

**S647** The Qt Company (living document (Qt 6)). *QGuiApplication Class (Qt 6): session management, commitDataRequest*. Qt 6 documentation (doc.qt.io). No DOI; <https://doc.qt.io/qt-6/qguiapplication.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-345 research)).

- Claim (Detailed Description: Session management; commitDataRequest(); saveStateRequest(); isSavingSession()): Session management lets an application shut down gracefully when the user logs out; commitDataRequest asks the application to commit its data (typically save open files), must not exit the application, allows no user interaction without the session manager's permission, and should be connected with a direct connection.
- Limitations / opposing findings: Behaviour depends on the platform session manager; on Windows it is driven by the end-session messages (S646).
- Provenance / licence: Qt documentation paraphrased; nothing copied or committed.
- Design hypothesis: Hooking commitDataRequest to the Qt-free shutdown sequence gives the same guarantees at logoff as at a normal close, without dialogs.
- Alternatives: Saving only in closeEvent (rejected: not every session end closes windows normally); a separate logoff code path (rejected: two close sequences to keep consistent).
- Test: tests/gui/test_studio_shutdown.cpp exercises StudioDocument::shutdown, which the signal handler calls
- Decision: MG-345: MainWindow connects commitDataRequest (direct connection) to the document's shutdown with the composer run cancelled first.
- Informs: MG-345

**S648** Microsoft (living document (page dated 2018-05-31)). *Application Recovery and Restart (Win32)*. Microsoft Learn, Win32 documentation. No DOI; <https://learn.microsoft.com/en-us/windows/win32/recovery/application-recovery-and-restart-portal>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-346 research)).

- Claim (Purpose): Application Recovery and Restart lets an application save data and state before it exits because of an unhandled exception or because it stopped responding, and optionally be restarted; it can also restart applications closed by installers or update reboots.
- Limitations / opposing findings: Overview page; the facility runs only for exceptions and hangs reported by Windows Error Reporting, not for a killed process or power loss.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied or committed.
- Design hypothesis: Because crash-time saving is not guaranteed (kills, power loss), startup recovery must judge the previous session from markers written during normal work.
- Alternatives: Registering a crash-time recovery callback as the primary signal (rejected: does not run on kills or power loss).
- Test: tests/core_standalone/workspace_recovery_check.cpp (simulated stop without the close sequence)
- Decision: MG-346: the scan classifies clean / interrupted / dirty from the MG-343 session-start and MG-345 close checkpoints and from task states; no crash-time code is relied upon.
- Informs: MG-346

**S649** Microsoft (living document (page dated 2018-05-31)). *Registering for Application Recovery (Win32)*. Microsoft Learn, Win32 documentation. No DOI; <https://learn.microsoft.com/en-us/windows/win32/recovery/registering-for-application-recovery>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-346 research)).

- Claim (Recovering when an application experiences an unhandled exception or stops responding; Saving data and application state when application is being closed due to a software update): A recovery callback registered with RegisterApplicationRecoveryCallback is called before the application exits after an unhandled exception or a hang; it must report progress within the ping interval or be terminated; the page advises saving temporary copies of data and state periodically during normal work to shorten recovery; on update-driven shutdowns the application has about five seconds per end-session message.
- Limitations / opposing findings: Windows-specific; time-limited; not invoked for process termination or power loss.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied or committed.
- Design hypothesis: Periodic durable state (MG-342 versions, MG-343 checkpoints) plus a startup scan gives the same recovery without depending on crash-time callbacks.
- Alternatives: Saving everything in a crash callback (rejected: time-limited and not always called).
- Test: tests/core_standalone/workspace_recovery_check.cpp; tests/gui/test_studio_recovery.cpp
- Decision: MG-346: Recover reopens the last stored version, drafts, proposals and next task without contacting any provider; the default action records only recovery marks and deletes nothing.
- Informs: MG-346

### Round 3 layered piano roll completion sources (MG-426..MG-431)

**S660** The MIDI Association (MIDI Manufacturers Association) (1991 (GM1, RP-003); web page current). *General MIDI Level 1 (GM1) specification page*. midi.org specifications. No DOI; <https://midi.org/general-midi-level-1>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-426 research); the page describes the specification and links the RP-003 PDF, which was not downloaded or read.)

- Claim (General MIDI Level 1 page (overview and specification download link)): General MIDI Level 1 is the MIDI association's baseline specification for interoperable instrument sounds and note mapping across GM devices; the full sound set and percussion key map are in the linked RP-003 document.
- Method: Standards body web page (overview).
- Limitations / opposing findings: The overview page itself does not list the percussion key map; the names used here were verified through S661; the RP-003 PDF was not read.
- Provenance / licence: Cited and paraphrased only; the 47 percussion names are factual identifiers; no document text copied.
- Design hypothesis: Naming rows with the GM1 percussion map matches what any GM synthesizer plays on the percussion channel, so names and sounds agree.
- Alternatives: GM2 extended map; vendor kit maps; user-defined maps (later features).
- Test: core.pianoroll_drums; core.pianoroll_drums_oracle
- Decision: MG-426: drum lanes use the GM1 percussion key map (notes 35..81) and treat only channel 10 (zero-based 9) as percussion.
- Informs: MG-426

**S661** Jeffrey Hass (Indiana University Jacobs School of Music) (living document (Introduction to Computer Music, current edition)). *MIDI Chapter Three: Non-code MIDI Extensions (General MIDI)*. cmtext.com, Introduction to Computer Music (Indiana University). No DOI; <https://cmtext.com/MIDI/chapter3_non-code_MIDI_extensions.php>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-426 research); the General MIDI section and its percussion table were read.)

- Claim (Section 9 Non-code MIDI Extensions, General MIDI (GM), percussion table): The General MIDI section lists the percussion key map of 47 sounds on notes 35 (Acoustic Bass Drum) to 81 (Open Triangle), for example 36 Bass Drum 1, 38 Acoustic Snare and 42 Closed Hi Hat, played on channel 10.
- Method: University course text reproducing the GM1 table (secondary source).
- Limitations / opposing findings: Secondary reproduction of the standard; spelling of a few names varies between reproductions (e.g. hyphenation of Hi-Hat); the table here is taken as the spelling of record.
- Provenance / licence: Cited; the 47 names are factual identifiers of the standard, written into an independent oracle table; no prose copied.
- Design hypothesis: An independent oracle table written from a second source catches typos in the implementation's table.
- Alternatives: Rely on the implementation table only (rejected: no oracle).
- Test: core.pianoroll_drums (committed oracle tests/fixtures/pianoroll/gm_percussion_oracle.txt); core.pianoroll_drums_oracle
- Decision: MG-426: lane labels use these exact 47 names; other notes read 'Note N'.
- Informs: MG-426

**S662** The Qt Company (living document (Qt 6 documentation, current)). *Qt Namespace (Qt 6): Qt::BrushStyle enum*. Qt 6 reference documentation. No DOI; <https://doc.qt.io/qt-6/qt.html#BrushStyle-enum>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-427 research); the BrushStyle enum section was read.)

- Claim (Qt namespace, enum Qt::BrushStyle): QPainter fills shapes with brush patterns beyond solid colour: dense dot patterns of decreasing density, horizontal, vertical and crossing lines, backward and forward diagonal lines and crossing diagonals, gradients and textures.
- Method: Toolkit API reference.
- Limitations / opposing findings: Describes the available patterns, not their legibility at small sizes or for users with low vision; legibility is not evaluated here.
- Provenance / licence: Cited and paraphrased only; no documentation text copied.
- Design hypothesis: Distinct fill patterns (diagonal, cross-hatch, dots) plus outline styles let the overlay distinguish added, removed and changed notes without relying on colour.
- Alternatives: Colour-only overlay (fails the non-colour rule); text-only badges (lost when notes are small).
- Test: core.pianoroll_proposal (pattern and outline per change kind); test_layered_roll_proposal (real raster paint)
- Decision: MG-427: added = diagonal hatch + thick outline + '+', removed = cross-hatch + dashed outline + 'x', changed = dashed outline at the old place and dots + thick outline at the new place + '~', all in the track colour.
- Informs: MG-427

**S663** Microsoft (living document (no update date shown)). *Track changes in Word*. Microsoft Support (Office). No DOI; <https://support.microsoft.com/en-us/office/track-changes-in-word-197ba630-0f5f-4a8e-9a77-3712475e806a>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-427 research).)

- Claim (Page 'Track changes in Word' (markup views; accept or reject changes)): Tracked changes mark insertions with underlining and deletions with strikethrough (colour distinguishes authors), offer views with full markup, simple markup, no markup and the original, and let the reviewer step through and accept or reject each change or all of them.
- Method: Vendor product documentation (behaviour description) from a text domain, used as an analogy.
- Limitations / opposing findings: Word processing, not music editing; no usability evidence; the analogy covers marking and review, not musical semantics.
- Provenance / licence: Cited and paraphrased only; no text or UI assets copied.
- Design hypothesis: Marking additions and removals with distinct non-colour decorations over the unchanged original, plus a step-through list of changes, lets musicians review a proposal before accepting it.
- Alternatives: Side-by-side before/after only (comparison phase MG-497..); showing only the candidate (hides what is removed).
- Test: core.pianoroll_proposal (textual diff fixture, order); test_layered_roll_proposal (accessible summary and lines, stale removal)
- Decision: MG-427: the overlay shows changes over the current song read-only with a textual change list; accept/reject stays with the approval path.
- Informs: MG-427

**S664** Ableton AG (living document (Live 12 manual, current)). *Live 12 Reference Manual: Arrangement View, 6.2 Navigation and Zooming (Follow), 6.3 Transport and Playback, 6.6 The Arrangement Loop*. Ableton Live 12 Reference Manual (official). No DOI; <https://www.ableton.com/en/manual/arrangement-view/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-428 research); sections 6.2, 6.3 and 6.6 read (the same chapter page is registered as S570 for other sections).)

- Claim (Sections 6.2 Navigation and Zooming (Follow), 6.3 Transport and Playback, 6.6 The Arrangement Loop): Follow scrolls the arrangement to keep the song position in view; it pauses when the user edits, scrolls the view horizontally or clicks the ruler, and resumes when playback is stopped or restarted or when the user clicks in the arrangement or scrub area; clicking sets a new play position; a loop brace defines the looped region.
- Method: Vendor product documentation (behaviour description).
- Limitations / opposing findings: One commercial DAW; continuous versus paged scrolling is not specified in the read text; no usability evidence; no UI copied.
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Design hypothesis: Suspending follow on manual horizontal navigation and resuming it on an explicit action, a seek or a new playback start avoids fighting the musician while keeping the playhead in view by default.
- Alternatives: Always follow (fights manual scrolling); timed automatic resume (surprising).
- Test: core.pianoroll_playhead (follow simulation and resume rules); test_layered_roll_playhead (Shift+wheel suspends, F resumes)
- Decision: MG-428: follow is on by default and pages the view; manual horizontal scroll, zoom, page or fit while playing suspends it; F, a seek or a playback start resumes it; G and Shift+double-click seek; Ctrl+L loops the selection.
- Informs: MG-428

**S665** Apple Inc. (2016 (Logic Pro X 10.2.1 help, still published)). *Logic Pro X User Guide: Control how windows change as the playhead moves (Catch, Scroll in Play)*. Apple Logic Pro User Guide (official help). No DOI; <https://help.apple.com/logicpro/mac/10.2.1/en.lproj/lgcp5cbf1727.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-428 research).)

- Claim (Page 'Control how windows change as the playhead moves' (Catch modes; Scroll in Play)): Catch makes a window's visible section follow the playhead during playback; with Catch off the display stays put when the playhead passes the edge; preferences can turn Catch on automatically when playback starts or the playhead is moved; Scroll in Play keeps the playhead centred while the content scrolls.
- Method: Vendor product documentation (behaviour description).
- Limitations / opposing findings: Older (10.2.1) help page of one commercial DAW; does not state what turns Catch off; no usability evidence; no UI copied.
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Design hypothesis: Re-arming follow when playback starts or the playhead is moved (seek) matches the common expectation that the view catches up with new playback.
- Alternatives: Centred continuous scrolling (Scroll in Play) - more repaint and harder reading while editing; not adopted as default.
- Test: core.pianoroll_playhead (resume on playback start and seek, jump into view)
- Decision: MG-428: playback start and seek re-arm follow and bring an off-screen playhead into view; paging, not centred continuous scrolling, is the default.
- Informs: MG-428

**S666** Microsoft (living document (page updated 2025-07-01)). *GetSystemMetrics function (winuser.h): SM_REMOTESESSION and SM_REMOTECONTROL*. Microsoft Learn, Win32 API reference. No DOI; <https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getsystemmetrics>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-429 research); the SM_REMOTESESSION and SM_REMOTECONTROL rows were read.)

- Claim (nIndex table rows SM_REMOTESESSION (0x1000) and SM_REMOTECONTROL (0x2001)): GetSystemMetrics(SM_REMOTESESSION) returns nonzero when the calling process belongs to a Terminal Services client session and zero for the console session; SM_REMOTECONTROL reports whether the session is being remotely controlled (shadowed).
- Method: Platform API reference.
- Limitations / opposing findings: Detects Remote Desktop client sessions, not every remoting product (third-party remote control of the console session reports 0); says nothing about GPU availability in such sessions.
- Provenance / licence: Cited and paraphrased only; no documentation text copied.
- Design hypothesis: Refusing the accelerated path in remote client sessions avoids GPU paths that are commonly unavailable or slow there, keeping the predictable raster path.
- Alternatives: Probe GL only (may succeed with a software GL inside the session); ask the user (adds a decision without data).
- Test: core.pianoroll_backend (remote_session reason); test_layered_roll_accel (injected remote probe falls back); real remote desktop run is owner-pending
- Decision: MG-429: probeRendering() sets remoteSession from SM_REMOTESESSION; decideBackend() refuses acceleration there with reason remote_session.
- Informs: MG-429

**S667** The Qt Company (living document (Qt 6 documentation, current)). *Qt for Windows - Graphics Acceleration (dynamic OpenGL loading, software OpenGL fallback)*. Qt 6 documentation. No DOI; <https://doc.qt.io/qt-6/windows-graphics.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-429 research).)

- Claim (Page 'Qt for Windows - Graphics Acceleration' (dynamic loading; software fallback; QT_OPENGL; blocklist)): Qt on Windows loads the OpenGL implementation at run time; when the system opengl32.dll lacks OpenGL 2 or the environment cannot provide a proper OpenGL 2.0, Qt loads opengl32sw.dll, which pre-built packages ship as Mesa llvmpipe (a software rasterizer); QT_OPENGL and application attributes select desktop or software OpenGL, and a driver blocklist can disable desktop OpenGL for specific GPUs.
- Method: Toolkit platform documentation.
- Limitations / opposing findings: Does not discuss remote desktop for the OpenGL path; behaviour of specific drivers is not covered.
- Provenance / licence: Cited and paraphrased only; no documentation text copied.
- Design hypothesis: An OpenGL context backed by llvmpipe or another software rasterizer gives no acceleration, so Auto must treat it as software and keep the raster path.
- Alternatives: Treat any GL context as accelerated (would route the roll through a slower software GL).
- Test: core.pianoroll_backend (software renderer names: llvmpipe, GDI Generic, Basic Render Driver, SwiftShader); roll_render_bench reports the probed renderer
- Decision: MG-429: OpenGL below 2.0 -> gl_too_old; software renderers -> software_renderer for Auto; On may still choose them explicitly.
- Informs: MG-429

**S668** The Qt Company (living document (Qt 6 documentation, current)). *QPainter Class (Qt 6): Performance section*. Qt 6 reference documentation. No DOI; <https://doc.qt.io/qt-6/qpainter.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-430 research); the Performance section was read (the same class page is registered elsewhere for other sections).)

- Claim (QPainter class reference, section Performance (Raster engine; list of fast operations; caching advice)): The raster (software) engine is the default for widgets and is fastest with premultiplied ARGB32 or RGB32 images; Qt guarantees fast paths for simple transforms, solid and two-colour gradient rectangle fills, rectangular clipping and source/source-over composition, recommends benchmarking other operations on the target, and notes that expensive results can be cached.
- Method: Toolkit API reference.
- Limitations / opposing findings: Lists guaranteed-fast operations only; does not quantify costs of patterns, antialiasing or text.
- Provenance / licence: Cited and paraphrased only; no documentation text copied.
- Design hypothesis: Batching solid rectangles per style, culling to the view and caching the note-independent background/grid keep the raster path within frame budgets for large scores.
- Alternatives: Pixmap cache of the grid (raster-only, breaks command equality with the GL path); per-note items (unbounded objects).
- Test: core.pianoroll_stress (brute-force equality, examined fraction, cache equivalence); roll_render_bench (measured raster paint)
- Decision: MG-430: bounded GridCache (16 entries, LRU) of the background and grid commands; frame preparation and raster paint are measured on this host and compared to the design targets, not assumed.
- Informs: MG-430

**S669** Alexander V. Alekseyenko, Christopher J. Lee (2007). *Nested Containment List (NCList): a new algorithm for accelerating interval query of genome alignment and interval databases*. Bioinformatics 23(11), 1386-1393. DOI 10.1093/bioinformatics/btl647; <https://doi.org/10.1093/bioinformatics/btl647>. Accessed 2026-12-01; verification: abstract (Read-only fetch of the publisher article page on 2026-12-01 (MG-430 research); abstract and citation read, full text not read.)

- Claim (Abstract (method, complexity claim, comparison)): Storing intervals sorted by start in nested sublists makes the intervals overlapping a query contiguous so a scan can stop at the first non-overlapping one; the authors report O(n + log N) query time and large speedups over binning and R-tree indexing for genome interval databases.
- Method: Algorithm paper with benchmarks on genome databases.
- Limitations / opposing findings: Genomics workloads, not music; interval trees are only related work there; this project uses a simpler static start-sorted index with block summaries and pitch bands, not NCList itself.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: A start-sorted static index bounded by the longest interval (here per pitch band) gives output-sensitive range queries without per-node pointers, adequate for an immutable scene rebuilt per song change.
- Alternatives: Centred interval tree; NCList; R-tree; uniform binning.
- Test: core.pianoroll_stress (examined <= 6% of notes and <= 2x the notes found per view; equality with brute force); core.pianoroll_scene (index oracle)
- Decision: MG-430: the per-track index is partitioned into 16 pitch bands, each start-sorted with block maximum ends and its own longest duration; note and track IDs get hash indexes.
- Informs: MG-430

### Round 3 studio shell sources (MG-392..MG-396)

**S670** Martin Fowler (2004). *Presentation Model*. martinfowler.com, Development of Further Patterns of Enterprise Application Architecture (author's site). No DOI; <https://martinfowler.com/eaaDev/PresentationModel.html>. Accessed 2026-12-01; verification: official page (Read-only fetch of the article on 2026-12-01 (MG-392).)

- Claim (Whole article: How it Works; When to Use It): A presentation model pulls the state and behaviour of a view (control contents, enablement, selection) into a model class so the view becomes a simple projection; views synchronise with it in coarse-grained updates while the domain model keeps the underlying data; drawbacks are repetitive synchronisation code and coupling.
- Method: Practitioner design-pattern description (architecture essay).
- Limitations / opposing findings: Pattern description, not an empirical study; written for form-based enterprise UIs; does not address multiple workspaces or revision tokens.
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Design hypothesis: A Qt-free presentation model that holds view state and a reference to the one song owner lets every workspace show the same revision and makes that property testable without widgets.
- Alternatives: Each workspace observing the document directly; a full immutable copy of the song per publish.
- Test: core.shell_presentation (five-view revision oracle); test_shell_presentation.
- Decision: mg::shell::PresentationModel keeps the revision token, a non-owning song reference, the read state of each workspace view and the workspace/level view state; it never copies music.
- Informs: MG-392

**S671** The Qt Company (2026 (Qt 6 documentation, current)). *QAction Class (Qt 6 documentation)*. Qt 6 documentation (official). No DOI; <https://doc.qt.io/qt-6/qaction.html>. Accessed 2026-12-01; verification: official page (Read-only fetch of the class page on 2026-12-01 (MG-392).)

- Claim (Detailed Description): One QAction represents a command that can be inserted in menus, toolbars and keyboard shortcuts so it behaves the same whichever interface triggers it; the action keeps its text, shortcut and checked state in sync wherever it appears.
- Method: Vendor API documentation.
- Limitations / opposing findings: Describes widget-level actions only; says nothing about revision checks, read-only songs or command logs.
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Design hypothesis: Routing every entry point of a command through one dispatcher keyed by the action's object name keeps behaviour and refusals identical from menu, shortcut, button and command search.
- Alternatives: Separate slots per widget (current state for most actions).
- Test: core.shell_presentation (refusal table x five sources); test_shell_presentation (undo via menu and button identical).
- Decision: mg::shell::CommandDispatcher registers commands by the existing action object names; Undo and Redo dispatch through it from the menu actions.
- Informs: MG-392

**S672** Evan Sunwall (Nielsen Norman Group) (2024 (reviewed 2026)). *Tabs, Used Right*. Nielsen Norman Group articles (official). No DOI; <https://www.nngroup.com/articles/tabs-used-right/>. Accessed 2026-12-01; verification: official page (Read-only fetch of the article on 2026-12-01 (MG-393).)

- Claim (Guidelines on when to use tabs, indicating the selected tab, labels and single-row layout): Tabs suit a small number of clearly grouped views that users do not need to compare at once; the selected tab should be shown with more than one cue; labels should be one or two plain words; tabs should stay in one row directly above the panel they control.
- Method: Practitioner usability guidelines drawn from NN/g research and reviews.
- Limitations / opposing findings: Web and app guidance, not a study of DAW workspaces; no task data for this studio.
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Design hypothesis: Five one-word workspace tabs in one row under the header, with the current tab marked by selection, bold text and its accessible state, make switching a single interaction.
- Alternatives: A drop-down workspace selector; separate windows per workspace.
- Test: test_workspace_switcher (one click or one key switches; accessible names; persisted selection).
- Decision: The shell shows Compose, Edit, Arrange, Analyze and History as a single-row tab bar with one-word labels and Ctrl+1..Ctrl+5 keys.
- Informs: MG-393

**S673** The Qt Company (2026 (Qt 6 documentation, current)). *QTabBar Class (Qt 6 documentation)*. Qt 6 documentation (official). No DOI; <https://doc.qt.io/qt-6/qtabbar.html>. Accessed 2026-12-01; verification: official page (Read-only fetch of the class page on 2026-12-01 (MG-393).)

- Claim (Detailed Description; currentChanged; setTabData; setAccessibleTabName): QTabBar emits currentChanged with the new index whenever the current tab changes, stores per-tab data, supports an accessible name per tab and mnemonic keyboard navigation.
- Method: Vendor API documentation.
- Limitations / opposing findings: API behaviour only; the page does not state whether the bar owns page widgets (it does not hold pages, unlike QTabWidget).
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Design hypothesis: A bare tab bar bound to the shared view state (not a tab widget that owns pages) keeps the workspace selection in one place and lets page widgets stay owned by the shell.
- Alternatives: QTabWidget owning the workspace pages.
- Test: test_workspace_switcher (tab data equals workspace id; accessible tab names).
- Decision: The switcher is a QTabBar whose tab data is the workspace id; currentChanged sets the shared model's workspace; pages live in a separate stacked widget.
- Informs: MG-393

**S674** Raluca Budiu (Nielsen Norman Group) (2017). *Wizards: Definition and Design Recommendations*. Nielsen Norman Group articles (official). No DOI; <https://www.nngroup.com/articles/wizards/>. Accessed 2026-12-01; verification: official page (Read-only fetch of the article on 2026-12-01 (MG-394).)

- Claim (Recommendations: when to use wizards, showing steps, naming the next step): Wizards help novices with infrequent processes but add clicks for repeated use, block other work when modal and make resumption hard; show the steps with the current one highlighted and label the next action by name rather than a generic Next.
- Method: Practitioner usability guidelines drawn from NN/g research and reviews.
- Limitations / opposing findings: General guidance without a step-count limit; not specific to music software; no measurement for this studio.
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Design hypothesis: A non-modal Simple-mode page that names the single next action (Create song, Listen, Open in Edit) keeps the first song within three primary actions without blocking the rest of the studio.
- Alternatives: The modal composition wizard (Generate > Compose) as the only route.
- Test: ux.studio2_first_song (MG-314 harness: primary actions <= 3); test_simple_mode (next action per state).
- Decision: Simple mode is an inline page with prompt, settings, actual job state and a next-action button labelled by its action; the modal wizard stays available for advanced options.
- Informs: MG-394

**S675** Kate Kaplan (Nielsen Norman Group) (2021). *Designing Empty States in Complex Applications: 3 Guidelines*. Nielsen Norman Group articles (official). No DOI; <https://www.nngroup.com/articles/empty-state-interface-design/>. Accessed 2026-12-01; verification: official page (Read-only fetch of the article on 2026-12-01 (MG-394).)

- Claim (Guidelines 1-3: communicate system status, increase learnability, provide direct pathways): Empty states should say what state the system is in, teach briefly in context how to fill the area, and offer direct pathways (buttons or links) to start the key task.
- Method: Practitioner usability guidelines drawn from NN/g research and reviews.
- Limitations / opposing findings: Guidance, not an experiment; examples are business applications, not music tools.
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Design hypothesis: An empty song opens on a Compose page that states that the song is empty, shows one sentence of guidance and offers the prompt and Create song directly.
- Alternatives: An empty piano roll with no guidance.
- Test: test_simple_mode (empty-song state text and next action).
- Decision: When the song has no notes the Simple Compose page shows its state, a short instruction and the prompt with Create song as the primary action.
- Informs: MG-394

**S676** The Qt Company (2026 (Qt 6 documentation, current)). *QDockWidget Class (Qt 6 documentation)*. Qt 6 documentation (official). No DOI; <https://doc.qt.io/qt-6/qdockwidget.html>. Accessed 2026-12-01; verification: official page (Read-only fetch of the class page on 2026-12-01 (MG-395).)

- Claim (Detailed Description; features; toggleViewAction): Dock widgets can be docked in a main window's areas or floated, their features control moving, floating and closing, and toggleViewAction returns a checkable action to show or close the dock.
- Method: Vendor API documentation.
- Limitations / opposing findings: The fetched page does not describe saveState/restoreState; layout persistence relies on the QMainWindow documentation (S383).
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Design hypothesis: Keeping every existing panel as the same dock object and only changing its visibility per workspace and level keeps every function reachable and lets the musician rearrange panels.
- Alternatives: Rebuilding panels per workspace (duplicated state).
- Test: test_professional_mode (every dock reachable; layouts saved per workspace and level; no new document on switch).
- Decision: Professional mode shows track manager, arrangement, roll, inspector and analysis docks per workspace; layouts are saved per workspace and level; View > Panels still opens any dock.
- Informs: MG-395

**S677** Amy Schade (Nielsen Norman Group) (2016). *Customization vs. Personalization in the User Experience*. Nielsen Norman Group articles (official). No DOI; <https://www.nngroup.com/articles/customization-personalization/>. Accessed 2026-12-01; verification: official page (Read-only fetch of the article on 2026-12-01 (MG-395).)

- Claim (Customization: user control, interaction cost; build on a good base design): Customization lets users configure layout and content themselves, which gives control but costs effort; many users do not customise, so customization should build on a well-designed default rather than repair a weak one.
- Method: Practitioner usability guidance drawn from NN/g research.
- Limitations / opposing findings: General guidance; no data about professional music users; no statement on defaults for DAWs.
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Design hypothesis: A complete default professional layout per workspace, with optional saved changes and a reset, serves musicians who never rearrange panels as well as those who do.
- Alternatives: An empty layout the user must assemble; a single fixed layout.
- Test: test_professional_mode (default layout per workspace; saved layout restored; reset restores the default).
- Decision: Each workspace has a default professional layout; Save layout stores the current arrangement for the current workspace and level; Reset layout returns to the default.
- Informs: MG-395

**S678** Ableton AG (2026 (Live 12 manual, current)). *Live 12 Reference Manual: Live Concepts, 3.1 The Control Bar and 3.6 Arrangement and Session*. Ableton Live 12 Reference Manual (official). No DOI; <https://www.ableton.com/en/live-manual/12/live-concepts/>. Accessed 2026-12-01; verification: official page (Read-only fetch of the manual chapter on 2026-12-01 (MG-396); sections 3.1 and 3.6 read.)

- Claim (3.1 The Control Bar; 3.6 Arrangement and Session): A single control bar holds the transport, tempo and view selector; switching between the two main views during playback changes only the interface, not what is playing.
- Method: Vendor product documentation (behaviour description).
- Limitations / opposing findings: One commercial DAW's documented behaviour; no study of usability; no UI copied.
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Design hypothesis: One transport in the global header, shared by all workspaces, keeps playback running and the position, loop, tempo, key and meter visible across workspace switches.
- Alternatives: A transport per workspace page; transport only in a menu.
- Test: test_global_transport (switching workspaces keeps play state and position; one transport object).
- Decision: The shell header holds one transport bar (play/pause, stop, return to start, loop, position, tempo, key, meter) bound to the single TransportService; workspace switches never stop or reset it.
- Informs: MG-396

**S679** W3C Web Accessibility Initiative (2023 (WCAG 2.2 Understanding document, current)). *Understanding Success Criterion 1.4.2: Audio Control (WCAG 2.2)*. W3C WAI Understanding WCAG 2.2 (official). No DOI; <https://www.w3.org/WAI/WCAG22/Understanding/audio-control.html>. Accessed 2026-12-01; verification: official page (Read-only fetch of the Understanding page on 2026-12-01 (MG-396).)

- Claim (Success Criterion 1.4.2 Audio Control (Level A): intent): Audio that plays automatically for more than three seconds must be pausable or stoppable, or have its own volume control, so that it does not interfere with screen-reader speech.
- Method: Standards body guidance (accessibility success criterion).
- Limitations / opposing findings: Web content guidance applied to a desktop application by analogy; it does not prescribe transport design.
- Provenance / licence: Cited and paraphrased only; no text, artwork or UI assets copied.
- Design hypothesis: Playback never starts by itself on workspace switch or reopen, and Stop and Play/Pause stay reachable by key and button in every workspace.
- Alternatives: Auto-play after generation (rejected).
- Test: test_global_transport (no playback after switching or composing; Space and period work in every workspace).
- Decision: The global transport starts only on an explicit Play; Stop and Play/Pause are in the header of every workspace with keys and accessible names.
- Informs: MG-396

**S656** Git project (living document). *git-branch: list, create, or delete branches*. Git reference manual (git-scm.com). No DOI; <https://git-scm.com/docs/git-branch>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-381 research); DESCRIPTION and OPTIONS (-f, --track) read.).

- Claim (DESCRIPTION (second synopsis form); OPTIONS -f/--force): Creating a branch makes a new branch head that points at the current commit or at a given start point (a branch, a commit or a tag) without switching to it; an existing branch is only reset with an explicit force option.
- Limitations / opposing findings: Git branches are references in a repository of text files; the page does not state explicitly that other branches are untouched (it follows from adding only a new reference).
- Provenance / licence: Git documentation paraphrased; nothing copied.
- Design hypothesis: Branch creation that only adds a pointer cannot damage the source and costs no content storage.
- Alternatives: Copy the version's content into new blobs (rejected: duplicates storage, no shared identity); allow forced reset of an existing branch (rejected: would move a head sideways).
- Test: core.workspace_branch_creation_standalone; test_workspace_versions branchFromRetainedRevision
- Decision: MG-381: an alternative is created from any retained revision, named version or branch head by adding only a branch record whose head and fork point name that revision; the source branch head, its versions and all content blobs are unchanged, and an existing branch name is refused (no force reset).
- Informs: MG-381
### Round 3 session mode sources (MG-367)

**S680** Eric Horvitz (1999). *Principles of Mixed-Initiative User Interfaces*. Proceedings of CHI '99, ACM SIGCHI Conference on Human Factors in Computing Systems, Pittsburgh, PA. DOI 10.1145/302979.303030; <https://erichorvitz.com/chi99horvitz.pdf>. Accessed 2026-12-01; verification: full text (One read-only fetch of the author's PDF on 2026-12-01 (MG-367 research); pages 1-2 read (the twelve critical factors).).

- Claim (Section 'Principles for mixed-initiative UI', critical factors (6) efficient direct invocation and termination, (7) minimizing the cost of poor guesses, (9) agent-user collaboration to refine results): Automated services coupled with direct manipulation work best when users can directly invoke or terminate the service, when poor guesses are cheap to reject, and when users can complete or refine what the agent produced.
- Limitations / opposing findings: Written for a scheduling assistant in 1999; no measurement of approval workflows; the principles are design heuristics, not quantified effects.
- Provenance / licence: Author's copy paraphrased; nothing copied.
- Design hypothesis: Approve / reject / revise with no canonical write on reject keeps the cost of a poor agent guess at one decision.
- Alternatives: Auto-apply with undo (rejected: the canonical version would change before the person decided).
- Test: tests/unit/test_guided_mode.cpp (three-candidate scenario); tests/core_standalone/guided_mode_check.cpp
- Decision: MG-367: every proposed patch is approved, rejected or sent back for revision by the person; a rejection writes nothing. MG-370/MG-371: pause and cancel are direct, immediate controls (factor 6).
- Informs: MG-367, MG-370, MG-371

**S681** Raja Parasuraman, Thomas B. Sheridan, Christopher D. Wickens (2000). *A model for types and levels of human interaction with automation*. IEEE Transactions on Systems, Man, and Cybernetics, Part A: Systems and Humans 30(3), 286-297. DOI 10.1109/3468.844354; <https://doi.org/10.1109/3468.844354>. Accessed 2026-12-01; verification: bibliographic record (Bibliographic records and a research-index synopsis read on 2026-12-01 (MG-367 research); the publisher page returned no readable content and the full text was not read.).

- Claim (Model overview (as summarized by the bibliographic record): four functions - information acquisition, information analysis, decision/action selection, action implementation - each automatable at levels from fully manual to fully automatic): Automation can be applied separately to acquiring information, analysing it, selecting a decision and implementing the action, each at its own level from manual to fully automatic.
- Limitations / opposing findings: Only the bibliographic record and a synopsis were read; level definitions and the paper's evaluative criteria are not relied on.
- Provenance / licence: Bibliographic facts only; nothing copied.
- Design hypothesis: Separating 'generate a candidate' (automated) from 'select and implement the canonical change' (the person) gives three modes with one invariant: main changes only by the person.
- Alternatives: One global automation switch (rejected: it cannot express collaborative staging on a protected draft).
- Test: tests/unit/test_guided_mode.cpp; MG-368/MG-369 mode tests
- Decision: MG-367/MG-368/MG-369: the three session modes differ in who selects and implements a canonical change: guided keeps selection and implementation with the person for every patch; collaborative automates staging on a draft but not promotion; autonomous automates the whole draft but never promotion to main.
- Informs: MG-367, MG-368, MG-369

### Round 3 session mode sources (MG-368)

**S682** GitHub (living document). *About protected branches*. GitHub Docs. No DOI; <https://docs.github.com/en/repositories/configuring-branches-and-merges-in-your-repository/managing-protected-branches/about-protected-branches>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-368 research); sections on required reviews and push restrictions read.).

- Claim (Sections 'Require pull request reviews before merging' and 'Restrict who can push to matching branches'): A protected branch can require a number of approving reviews before a merge, a reviewer's request for changes blocks the merge until resolved, and pushes can be restricted to named people.
- Limitations / opposing findings: Describes source-code collaboration on a hosted service, not music editing; MidiGenesis applies only the protection pattern (draft work, explicit approved merge).
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Treating main like a protected branch with required approval keeps every canonical change attributable to the person.
- Alternatives: Auto-merge after the last milestone (rejected: the merge is a separate decision in autocreator.md section 6).
- Test: tests/unit/test_collaborative_mode.cpp; tests/core_standalone/collaborative_mode_check.cpp
- Decision: MG-368: main is protected during collaborative sessions - agents write only the session's draft, and the merge into main requires every milestone approved and the person's explicit compare-and-commit merge.
- Informs: MG-368

### Round 3 session mode sources (MG-369)

**S683** Erik Schluntz, Barry Zhang (Anthropic) (2024). *Building effective agents*. Anthropic Engineering, 19 December 2024. No DOI; <https://www.anthropic.com/engineering/building-effective-agents>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-369 research); section 'Agents' read.).

- Claim (Section 'Agents' (under 'Building blocks, workflows, and agents')): Agents commonly include stopping conditions such as a maximum number of iterations to keep control, may pause at checkpoints for human feedback, cost more and can compound errors when autonomous, and should be tested in sandboxed environments with guardrails.
- Limitations / opposing findings: General guidance for LLM agents, not music software; no numeric limits are recommended.
- Provenance / licence: Article paraphrased; nothing copied.
- Design hypothesis: Explicit stopping conditions plus a sandboxed draft keep an autonomous run bounded and reviewable.
- Alternatives: Unbounded runs with after-the-fact review (rejected: no unauthorized spending).
- Test: tests/unit/test_autonomous_mode.cpp; tests/core_standalone/autonomous_mode_check.cpp
- Decision: MG-369: autonomous sessions need an explicit start with request, time and cost limits checked before every request, run on an isolated draft, save progress, and are promoted to main only by the person.
- Informs: MG-369

### Round 3 session mode sources (MG-370)

**S684** Hector Garcia-Molina, Kenneth Salem (1987). *Sagas*. Proceedings of the 1987 ACM SIGMOD International Conference on Management of Data, pages 249-259. DOI 10.1145/38713.38742; <https://www.cs.cornell.edu/andru/cs711/2002fa/reading/sagas.pdf>. Accessed 2026-12-01; verification: full text (One read-only fetch of a course-hosted copy on 2026-12-01 (MG-370 research); pages 249-250 (abstract, section 1 and the start of section 2) read; DOI confirmed by bibliographic records.).

- Claim (Abstract; section 1 Introduction (pages 249-250)): A long-lived transaction can be written as a sequence of transactions that commit individually and may interleave with others; the system guarantees that either all of them complete or compensating transactions amend a partial execution.
- Limitations / opposing findings: Only the first two pages were read; compensation design and recovery details later in the paper are not relied on. MidiGenesis never compensates automatically; the person decides.
- Provenance / licence: Paper paraphrased; nothing copied; the PDF is not stored in the repository.
- Design hypothesis: Committing per task and resuming forward avoids both lost work and duplicate work after a pause or crash.
- Alternatives: Abort running steps on pause and redo them later (rejected: loses work and may duplicate charges).
- Test: tests/unit/test_pause_resume.cpp; tests/workspace_qt/test_pause_resume_sqlite.cpp
- Decision: MG-370: a session is a sequence of individually committed task steps; pause waits for running steps to commit and resume continues forward from the committed state, never re-running completed steps or resending unknown requests.
- Informs: MG-370

### Round 3 session mode sources (MG-371)

**S685** Microsoft (2026). *Cancellation in Managed Threads*. Microsoft Learn, .NET documentation (updated 2026). No DOI; <https://learn.microsoft.com/en-us/dotnet/standard/threading/cancellation-in-managed-threads>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-371 research); introduction and the listening sections read.).

- Claim (Introduction; 'Operation Cancellation Versus Object Cancellation'; 'Listening by Polling'; 'Listening by Registering a Callback'; 'Listening by Using a Wait Handle'): A token source issues one cancellation request to every copy of its token; listeners respond by polling, by registered callbacks (which should be fast and are used to unblock operations such as web requests) or by waiting on a handle; a cancelled token cannot be reset.
- Limitations / opposing findings: .NET API documentation; MidiGenesis uses the equivalent C++20 standard facilities (S686), not .NET.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Cooperative cancellation with three listening styles stops every worker promptly without forcing unsafe termination.
- Alternatives: A bare atomic flag (rejected: waits do not wake and providers are not told).
- Test: tests/unit/test_cancellation.cpp
- Decision: MG-371: one cancellation signal per session run reaches providers by callback, stream consumers by polling between events and waiting workers by an interruptible wait.
- Informs: MG-371

**S686** cppreference.com contributors (living document). *std::stop_token*. cppreference.com, C++ reference (thread support library). No DOI; <https://en.cppreference.com/w/cpp/thread/stop_token>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-371 research); page overview, member functions and notes read.).

- Claim (Page overview; member functions stop_requested and stop_possible; notes on std::stop_callback and condition_variable_any interruptible waits): C++20 provides std::stop_token as a thread-safe view of a stop state owned by std::stop_source; std::stop_callback runs a function when a stop is requested; the token interrupts condition_variable_any waits.
- Limitations / opposing findings: A reference site, not the ISO standard text; behaviour relied on is limited to the documented basics, exercised by tests on MSVC.
- Provenance / licence: Reference paraphrased; nothing copied.
- Design hypothesis: Standard primitives give a thread-safe, prompt signal without custom synchronization code.
- Alternatives: A custom mutex and flag class (rejected: more code, same semantics).
- Test: tests/unit/test_cancellation.cpp (wait ends within 1 s of cancel)
- Decision: MG-371: the cancellation signal is built on std::stop_source, std::stop_token and std::stop_callback; waits use condition_variable_any with the token.
- Informs: MG-371

### Round 3 accessible arrangement sources (MG-531)

**S690** W3C Web Accessibility Initiative (AG Working Group) (2024). *Understanding Success Criterion 2.1.1: Keyboard (WCAG 2.2)*. W3C WAI, Understanding WCAG 2.2. No DOI; <https://www.w3.org/WAI/WCAG22/Understanding/keyboard.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-531 research); Success Criterion and Intent sections read.).

- Claim (Success Criterion text with Note 1 (path-dependent exception); Intent section): All functionality should be operable through a keyboard interface without requiring specific timings for individual keystrokes; the keyboard should be able to perform the same or comparable actions as the pointer, except where the function depends on the path of the pointer's movement rather than its end points.
- Limitations / opposing findings: Web guidance applied to a desktop application as a design target (WCAG2ICT, S336, informs the transfer); passing the automated parity test is not a conformance claim and not a usability result.
- Provenance / licence: W3C document paraphrased; nothing copied.
- Design hypothesis: Comparing the end state reached by pointer and by keys on two views of the same song proves the 'same actions' acceptance better than a list of keys.
- Alternatives: A key reference only (rejected: does not show equivalence); a separate accessible list view instead of keys in the timeline (rejected: two places to keep consistent).
- Test: tests/gui/test_accessible_arrangement.cpp (pointer vs key end states); tests/core_standalone/accessible_arrangement_check.cpp (parity table)
- Decision: MG-531: every pointer gesture of the arrangement timeline (marker, lane header, Ctrl+click, bar click, Shift+click, overview, wheel, Ctrl+wheel, tooltip) has keys that reach the same end state; none of the gestures is path-dependent, so none is exempt.
- Informs: MG-531

**S691** W3C Web Accessibility Initiative (ARIA Authoring Practices Task Force) (2024). *WAI-ARIA Authoring Practices Guide: Grid Pattern (keyboard interaction)*. W3C WAI, ARIA Authoring Practices Guide. No DOI; <https://www.w3.org/WAI/ARIA/apg/patterns/grid/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-531 research); data grid keyboard interaction read.).

- Claim (Data Grids For Presenting Tabular Information: Keyboard Interaction For Data Grids; Keyboard Interaction - Setting Focus and Navigating Inside Cells): In a grid, arrow keys move focus one cell in their direction and stop at the edges, Home/End and Page Up/Down move further, Shift plus an arrow extends the selection by one cell, and the grid is a single stop in the tab sequence.
- Limitations / opposing findings: A web pattern for ARIA grids, not a Windows desktop standard; MidiGenesis uses it as a convention for a custom-painted Qt widget and does not expose an ARIA grid role.
- Provenance / licence: W3C document paraphrased; nothing copied.
- Design hypothesis: Following a widely used grid convention lets keyboard users predict the timeline keys without a manual.
- Alternatives: One focusable widget per cell (rejected: per-item widgets are excluded for the timeline and do not scale to large songs).
- Test: tests/gui/test_accessible_arrangement.cpp (edges clamp, Tab leaves the view, panel keyboard selection equals click)
- Decision: MG-531: in the arrangement timeline Left/Right move between sections and Up/Down between lanes (both stop at the edges), Shift+Left/Right extend the bar range by one bar, Ctrl+arrows add lanes or move a bar cursor, Enter/Space activate, and Tab leaves the widget; the agent overlay grid uses the native table keys.
- Informs: MG-531

### Round 3 contrast validation sources (MG-533)

**S692** W3C Web Accessibility Initiative (AG Working Group) (2024). *Understanding Success Criterion 1.4.3: Contrast (Minimum) (WCAG 2.2)*. W3C WAI, Understanding WCAG 2.2. No DOI; <https://www.w3.org/WAI/WCAG22/Understanding/contrast-minimum.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-533 research); Success Criterion, Intent and the inactive-components and rounding notes read.).

- Claim (Success Criterion text; Intent (ratios as thresholds, not rounded); Inactive User Interface Components; Logos): Text needs a contrast ratio of at least 4.5:1 (large text 3:1); incidental text such as text in inactive components is exempt; the ratios are thresholds and computed values must not be rounded up (4.499:1 does not meet 4.5:1).
- Limitations / opposing findings: Web guidance applied to a desktop application as design targets; the audit covers palette roles, not every pixel a style draws; native system dialogs and Windows contrast themes are outside the measurement.
- Provenance / licence: W3C document paraphrased; nothing copied.
- Design hypothesis: Auditing the colours the studio window actually holds catches roles the token checker cannot see (roles the studio left at toolkit defaults).
- Alternatives: Token-file check only (rejected: the studio did not apply the tokens to every role); a one-off manual measurement (rejected: drifts).
- Test: tests/gui/test_contrast_audit.cpp (live audit per theme, document drift, planted failure, no conformance claim)
- Decision: MG-533: the studio's live palette is audited per theme with unrounded WCAG ratios: 4.5:1 for every text role, 3:1 for focus, selection and borders (S389), disabled text listed as exempt; the audit document records exceptions and states design targets only.
- Informs: MG-533

### Round 3 DPI scaling sources (MG-534)

**S693** Microsoft (2026). *High DPI Desktop Application Development on Windows*. Microsoft Learn, Win32 apps documentation (updated 2026-09-10). No DOI; <https://learn.microsoft.com/en-us/windows/win32/hidpi/high-dpi-desktop-application-development-on-windows>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-534 research); DPI Awareness Mode, Updating Existing Applications and Testing Your Changes read.).

- Claim (Display Scale Factor & DPI; DPI Awareness Mode (unaware, system, per-monitor v2); Updating Existing Applications (hard-coded sizes); Testing Your Changes): Applications that are not per-monitor DPI aware are bitmap-stretched and look blurry or wrongly sized; per-monitor (v2) applications must lay out again for the new DPI, avoid hard-coded sizes that assume 96 DPI, and should be tested at several scale factors, by moving between displays and by changing the scale while running.
- Limitations / opposing findings: Win32-level guidance; Qt handles DPI awareness and WM_DPICHANGED itself. The automated runs use the toolkit scale factor on the offscreen platform, not real monitors, multi-display moves or live scale changes (owner-pending).
- Provenance / licence: Microsoft documentation paraphrased; nothing copied.
- Design hypothesis: If layouts use minimum size hints instead of fixed pixel sizes, no control is clipped at any scale, and hit tests in logical coordinates stay on the drawn item.
- Alternatives: Testing only at 100% (rejected: hides fixed sizes); screenshot comparison (rejected: font hinting differs by host).
- Test: tests/gui/test_dpi_scaling.cpp (test_dpi_scaling, _125, _150, _200)
- Decision: MG-534: the studio is checked at 100, 125, 150 and 200% (one CTest run each, asserting the device pixel ratio) for controls below their minimum size and for click and paint positions on the editors; real monitors and live scale changes stay owner-pending.
- Informs: MG-534

**S694** Microsoft (2022). *Text scaling (Windows apps)*. Microsoft Learn, Windows apps design guidance (page dated 2022-05-03, updated 2026-06-25). No DOI; <https://learn.microsoft.com/en-us/windows/apps/develop/input/text-scaling>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-534 research); Overview, Support and UX guidance read.).

- Claim (Overview (100% to 225%); Support (custom controls and hard-coded heights need work); UX guidance (use auto-sizing, text wrapping, clip at the end with a tooltip)): Windows lets users enlarge text only, from 100% to 225%; controls and containers must resize and reflow; apps should avoid absolute control sizes and, where text is trimmed, offer the full text another way.
- Limitations / opposing findings: Written for WinUI; Qt Widgets does not follow the Windows text-scale setting by itself, so the automated runs apply a 1.5x application font as the equivalent layout load; the real setting is owner-pending.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied.
- Design hypothesis: A larger application font exposes the same fixed-size controls the Windows text-scale setting would.
- Alternatives: Reading the Windows text-scale setting (rejected: not available on the offscreen platform; MG-535 adds in-app text size).
- Test: tests/gui/test_dpi_scaling.cpp (noClippedControls, font x1.5)
- Decision: MG-534: every scale run also checks the default layout with a 1.5x application font; elided labels and tabs are not counted as clipped (they keep the full text in their spoken name or tooltip).
- Informs: MG-534
### Round 3 Studio 2.0 shell header, inspector, docks, notifications and palette sources (MG-397..MG-401)

**S720** Aurora Harley, Nielsen Norman Group (2018). *Visibility of System Status (Usability Heuristic #1)*. Nielsen Norman Group articles. No DOI; <https://www.nngroup.com/articles/visibility-system-status/>. Accessed 2026-12-01; verification: full text (One read-only page fetch on 2026-12-01 (MG-397 research)).

- Claim (Sections Knowledge Is Power; Appropriate Feedback; Communication Creates Trust): Keeping people informed of the system's current state lets them choose their next step and know whether an action took effect; feedback should be immediate; hiding or silently changing state erodes trust, and changes caused by external events or time should be explained.
- Limitations / opposing findings: Heuristic guidance with consumer web examples; no measurement for desktop music software.
- Provenance / licence: Paraphrased; nothing copied or committed.
- Design hypothesis: An always-visible header naming the saved revision, the save state and the providers in use lets the musician know whether work is safe without opening a panel.
- Alternatives: Status bar only; a dialog after each save; no indicator.
- Test: core.shell_header; test_project_header
- Decision: MG-397: the Studio 2.0 header shows song, branch (accepted or draft), revision, save state, draft checkpoints and provider status as text, refreshed on every change.
- Informs: MG-397

**S721** Microsoft (living document (page dated 2020-10-20; written for Windows 7)). *Status Bars (Design basics), Windows app design guidelines*. Microsoft Learn, Win32 UX guide. No DOI; <https://learn.microsoft.com/en-us/windows/win32/uxguide/ctrl-status-bars>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-397 research)).

- Claim (Design concepts; Guidelines: Presentation, Icons; Text): Status bars are easily overlooked and must not carry crucial information; critical status that needs action belongs in the primary window; status text should be concise sentence fragments, in-progress labels use a gerund with an ellipsis, colour or emphasis should not be the cue, and unlabeled icons need tooltips.
- Limitations / opposing findings: Written for Windows 7; the page says presentation examples are dated; guidance, not evidence of usability.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied or committed.
- Design hypothesis: A save failure is crucial, so it appears in the window header with a retry action rather than only in the status bar; labels stay short text with tooltips.
- Alternatives: Keep only the MG-342 status-bar badge; icon-only badges.
- Test: core.shell_header (labels, Saving..., tooltips); test_project_header (retry action visible only on failure)
- Decision: MG-397: short text labels with complete tooltips and spoken names, "Saving..." while writing, Retry save in the header when saving failed; the classic status-bar badge stays.
- Informs: MG-397

**S722** Apple Inc. (living document (Logic Pro 10.2.1 help)). *Logic Pro 10.2.1 Help: Inspector*. Apple Logic Pro Help (help.apple.com). No DOI; <https://help.apple.com/logicpro/mac/10.2.1/en.lproj/lgcpe9cc3b1d.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-398 research); the current Logic Pro guide page was fetched too but its body was not in the returned text, so the archived 10.2.1 help page is cited.).

- Claim (Inspector (overview page)): The inspector shows and edits parameters of the selected region, the selected track and other items; which inspectors and parameters appear depends on the selection and on the working area with key focus; region parameters change playback without altering the region's data.
- Limitations / opposing findings: Older Logic version; describes Apple's product, not evidence of usability; MidiGenesis edits change the song (as committed versions) rather than playback-only parameters.
- Provenance / licence: Paraphrased; nothing copied; no screenshots or artwork used.
- Design hypothesis: One inspector whose content follows the shared selection (notes, range, active track) is a familiar DAW convention and avoids separate property panels per object.
- Alternatives: Separate panels per object type; properties only in the track manager.
- Test: core.shell_inspector; test_context_inspector
- Decision: MG-398: the Studio 2.0 Inspector dock shows the selected notes, else the selected range, else the active track, with lock state as text; its edits are committed through the document/workspace path.
- Informs: MG-398

**S723** Rachel Krause, Nielsen Norman Group (2021). *Maintain Consistency and Adhere to Standards (Usability Heuristic #4)*. Nielsen Norman Group articles. No DOI; <https://www.nngroup.com/articles/consistency-and-standards/>. Accessed 2026-12-01; verification: full text (One read-only page fetch on 2026-12-01 (MG-399 research)).

- Claim (A Continuum of Consistency (Internal Consistency); The Impact of Consistency): Internal consistency means using the same patterns everywhere inside a product so a task is done the same way throughout; consistency meets expectations and lowers the learning curve; a design system gives one source of truth for components.
- Limitations / opposing findings: General guidance; no measurement of docked desktop panels; does not address removing duplicated controls specifically.
- Provenance / licence: Paraphrased; nothing copied.
- Design hypothesis: One provider panel and one AI composer panel, each reusing the existing widgets, remove two ways of doing the same account and key-file tasks without removing any capability.
- Alternatives: Keep four overlapping docks; rewrite a new provider panel.
- Test: core.shell_consolidation; test_dock_consolidation (parity tests for hidden twins)
- Decision: MG-399: studio2 merges Models + Provider studio into AI providers (Setup, Provider studio tabs) and Composer session + workbench into AI composer; only parity-proven duplicate controls are hidden.
- Informs: MG-399

**S724** W3C Web Accessibility Initiative (living document (WCAG 2.2 Understanding)). *Understanding Success Criterion 4.1.3: Status Messages (WCAG 2.2)*. W3C WAI, Understanding WCAG 2.2. No DOI; <https://www.w3.org/WAI/WCAG22/Understanding/status-messages.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-400 research)).

- Claim (Definition; Intent; Examples; Status Messages Should Not Take Focus): A status message reports results of an action, waiting state, progress or errors without changing the user's context; it must be programmatically exposed so assistive technology can present it without moving focus; an error shown in a dialog is not a status message because the dialog takes focus.
- Limitations / opposing findings: Written for web content (ARIA roles); applied here by analogy to Qt accessibility events on desktop; WCAG conformance is not claimed.
- Provenance / licence: Paraphrased; nothing copied.
- Design hypothesis: Routine results as focus-free notices and errors as a banner with an accessible alert event inform people, including screen-reader users, without modal interruptions.
- Alternatives: Message boxes for results; status bar only.
- Test: core.shell_notifications; test_notifications (0 modal windows in the routine sequence; alert event; keyboard-reachable details)
- Decision: MG-400: studio2 notification banner under the project header plus a Notifications dock with history, details and actual job counts; no dialog for routine work.
- Informs: MG-400

**S725** Microsoft (living document (page dated 2025-11-10)). *Windows Terminal Command Palette*. Microsoft Learn, Windows Terminal documentation. No DOI; <https://learn.microsoft.com/en-us/windows/terminal/command-palette>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-401 research)).

- Claim (Invoking the command palette; Nested commands; Hiding a command): The command palette shows the actions that can be run in the application; it opens with a keyboard shortcut (Ctrl+Shift+P by default) that can be rebound; palette entries come from the application's action and key-binding definitions, can be grouped, and an action can stay bound to a key while hidden from the palette.
- Limitations / opposing findings: Describes one product's palette; no usability measurement; it does not discuss showing unavailable commands.
- Provenance / licence: Paraphrased; nothing copied.
- Design hypothesis: A palette built from the same action objects as the menus and key bindings lists every runnable command and runs it exactly as its menu would, so there is no second command path.
- Alternatives: A separate command list maintained by hand; menu-only discovery.
- Test: core.shell_palette; test_command_palette
- Decision: MG-401: Ctrl+K command palette (rebindable through the MG-527 editor) over the keyboard action map's window commands, music-term aliases, unavailable commands listed with reasons and never run.
- Informs: MG-401

**S760** The Qt Company (2026). *QSplitter Class (Qt 6)*. Qt 6 documentation, Qt Widgets module (page shows Qt 6.12.1). No DOI; <https://doc.qt.io/qt-6/qsplitter.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-402 research); Detailed Description, childrenCollapsible, setCollapsible, saveState/restoreState and Security Considerations read.).

- Claim (Detailed Description (resizing between minimum size hint and maximum size; saving layouts); Properties: childrenCollapsible; setCollapsible(); setSizes(); Security Considerations (restoreState checks only format and version)): Splitter children resize between their minimum size hint and maximum size; collapsible children can be dragged to zero, and collapsibility can be set per child; saveState returns a versioned byte array and restoreState reports failure; restoreState validates only the outer format and version, so it should receive only state the same application saved.
- Limitations / opposing findings: API reference, not a usability study; behaviour of the installed Qt 6 version is what the test exercises; saved state is a per-user view preference, never shared input.
- Provenance / licence: Qt documentation paraphrased; nothing copied.
- Design hypothesis: A resizable, persistent split lets the musician give the roll more room on a 720-pixel-high window without losing the strip or lanes.
- Alternatives: Fixed heights (current: wastes room on small windows); one dock per lane (more window chrome).
- Test: tests/gui/test_responsive_layout.cpp (editSplitter)
- Decision: MG-402: the Edit page parts share one vertical splitter; the roll child is not collapsible and keeps a 640x300 minimum; the strip and lanes may collapse; sizes are saved per level and a failed restore keeps the default sizes.
- Informs: MG-402

**S761** Microsoft (2026). *Screen sizes and breakpoints for responsive design (Windows apps)*. Microsoft Learn, Windows apps design guidance (page dated 2026-07-13). No DOI; <https://learn.microsoft.com/en-us/windows/apps/design/layout/screen-sizes-and-breakpoints-for-responsive-design>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-402 research); Breakpoints and Effective pixels and scale factor read.).

- Claim (Introduction (design for the app window, not the screen); Breakpoints table (large class from 1008 effective pixels, PC window sizes 1366x768 and 1920x1080); Effective pixels and scale factor (scaling plateaus 100% to 400%)): Design for a few width classes of the app window rather than for every screen; sizes are in effective pixels that the system scales by plateaus such as 100%, 150% and 200%, so a layout defined in effective pixels holds at every scale.
- Limitations / opposing findings: Written for XAML apps; Qt Widgets uses logical pixels with the toolkit scale factor, which the tests use as the equivalent; the 1280x720 floor is a project choice, not from the source.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied.
- Design hypothesis: Defining the guarantee in logical window size covers 1280x720 at 100%, 1920x1080 at 150% and 2560x1440 at 200% with one test.
- Alternatives: A hard 1280x720 minimum window size (rejected: prevents snapping the window to half of a 1920-wide screen); per-scale layouts.
- Test: tests/gui/test_responsive_layout.cpp (criticalControlsAt1280x720 at QT_SCALE_FACTOR 1, 1.5 and 2)
- Decision: MG-402: the shell guarantees its critical controls at 1280x720 logical pixels at 100/150/200% scale; smaller windows fold panel areas (bottom, right, left) instead of clipping; no fixed minimum window size.
- Informs: MG-402

**S762** Microsoft (2026). *Icons in Windows apps*. Microsoft Learn, Windows apps development guidance (page dated 2026-09-19). No DOI; <https://learn.microsoft.com/en-us/windows/apps/develop/ui/controls/icons>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-403 research); Know when to use icons, Use the right type of icon, PathIcon and BitmapIcon/ImageIcon read.).

- Claim (Know when to use icons (only when the meaning is clear and the shape simple at small sizes); Use the right type of icon (vector shapes stay sharp; bitmaps blur when scaled); BitmapIcon (monochrome icons drawn in the foreground colour follow visual states); examples pairing an icon with a text label): Use icons only where their meaning is clear and simple at small sizes; prefer vector icons, which stay sharp at any size and resolution, over bitmaps; monochrome icons drawn in the foreground colour follow the control's state and theme, while full-colour images do not; icons can be combined with a text label.
- Limitations / opposing findings: Written for WinUI/XAML; the shell is Qt Widgets, so the guidance is applied by analogy (QPainter vector drawing in the palette colour); the guidance gives no measurable recognition target.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied. The shell uses the project's own MG-312 icon drawings, not Segoe Fluent Icons or any other icon font.
- Design hypothesis: Vector monochrome icons in the theme's text colour stay sharp at 100-200% and keep the contrast of the text they accompany in light, dark and high-contrast themes.
- Alternatives: Segoe Fluent Icons font (rejected: a system font outside the project's original artwork, absent on Windows 10 20H2 and earlier); PNG sets per scale (rejected: blur, three files per icon); Qt SVG module (rejected: extra runtime module; the icons use a tiny SVG subset).
- Test: tests/core_standalone/shell_icons_check.cpp; tests/gui/test_theme_tokens.cpp
- Decision: MG-403: the 16 original MG-312 icons are drawn as vectors in the control's current palette colour at any scale (no image files, no icon font); every icon sits next to its text or spoken name, never alone.
- Informs: MG-403

**S763** The Qt Company (2026). *QIconEngine Class (Qt 6)*. Qt 6 documentation, Qt GUI module (page shows Qt 6.12.1). No DOI; <https://doc.qt.io/qt-6/qiconengine.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-403 research); Detailed Description, paint(), pixmap() and scaledPixmap() read.).

- Claim (Detailed Description; Member Function Documentation: paint() (pure virtual), pixmap() (default calls paint), scaledPixmap() (scale is usually the device pixel ratio; size in device-independent pixels)): A QIcon is drawn by its engine; a custom engine implements paint() and can provide pixmaps per size, mode, state and scale, where the scale is normally the display's device pixel ratio and sizes are device-independent.
- Limitations / opposing findings: API reference only; the engine cannot see the widget it is drawn for, so a theme change re-creates icons with the new colour.
- Provenance / licence: Qt documentation paraphrased; nothing copied.
- Design hypothesis: Painting at the device pixel ratio keeps icons sharp at 150% and 200% without per-scale assets.
- Alternatives: Fixed 16 px pixmaps scaled by Qt (blurry at 150%); QSvgRenderer (extra module).
- Test: tests/gui/test_theme_tokens.cpp (icons at three toolkit scales)
- Decision: MG-403: a small icon engine paints each semantic icon from its parsed vector shapes at the requested size and device pixel ratio, in the colour of the current theme (disabled state uses the disabled text colour).
- Informs: MG-403

**S764** SQLite project (2026). *UPSERT (SQLite SQL language)*. SQLite documentation, SQL As Understood By SQLite. No DOI; <https://www.sqlite.org/lang_upsert.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-404 research); sections 2 Description, 2.1 Examples, 3 Limitations and 4 History read.).

- Claim (2 Description (ON CONFLICT DO UPDATE, excluded. qualifier, uniqueness constraints only); 3 Limitations (DO UPDATE uses ABORT); 4 History (3.24.0, 2018-06-04)): An INSERT with ON CONFLICT(target) DO UPDATE SET col = excluded.col updates the existing row when a uniqueness or primary-key constraint would fail; it applies to uniqueness constraints only, and any violation inside the update aborts the whole statement.
- Limitations / opposing findings: Reference documentation; the project's own CHECK constraints (value at most 4096 bytes) still apply and abort the statement, which the service turns into an error.
- Provenance / licence: SQLite documentation (public domain) paraphrased; nothing copied.
- Design hypothesis: A single-row upsert keeps view saving cheap and idempotent and cannot touch the song history.
- Alternatives: DELETE then INSERT (two statements); a view revision in the history (rejected: fills the history with view noise and changes the head).
- Test: tests/core_standalone/shell_view_session_check.cpp; tests/gui/test_session_view_restore.cpp
- Decision: MG-404: one view preference row per (scope, key) is written with a single UPSERT on the view_preferences primary key inside a write transaction; no revision, event or decision row is written.
- Informs: MG-404

**S765** Microsoft (2026). *Store and retrieve settings and other app data (Windows apps)*. Microsoft Learn, Windows apps development guidance (page dated 2026-04-08). No DOI; <https://learn.microsoft.com/en-us/windows/apps/develop/data/store-and-retrieve-app-data>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-404 research); introduction (app data vs user data), Settings, Local app data and Versioning your app data read.).

- Claim (Introduction (app data: runtime state, settings, preferences; user data: documents the user values); Settings (store user preferences and application state); Local app data; Versioning your app data): Runtime state and user preferences are app data, distinct from user data such as documents; app data should not hold anything the user would see as irreplaceable, and its format should carry a version so a later app can migrate or ignore it.
- Limitations / opposing findings: Written for packaged apps and their ApplicationData API; the studio is unpackaged and uses QSettings and the workspace's view_preferences table instead; the guidance is applied by analogy.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied.
- Design hypothesis: Keeping view state out of the song keeps the music revision unchanged by any view change and lets a damaged view be discarded safely.
- Alternatives: Saving the view inside the song file or revision (rejected: changes the music revision and the history on every scroll).
- Test: tests/core_standalone/shell_view_session_check.cpp (version, damaged text, no revision)
- Decision: MG-404: the view session is a versioned view preference, never part of a revision, the score, the history or an export of the music; a value of another version is ignored, and losing it never loses music.
- Informs: MG-404

**S766** Microsoft (2018). *Positioning Objects on Multiple Display Monitors (Win32 apps)*. Microsoft Learn, Win32 GDI guidance (page dated 2018-05-31, updated 2025-03-11). No DOI; <https://learn.microsoft.com/en-us/windows/win32/gdi/positioning-objects-on-multiple-display-monitors>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-405 research); the monitor table and the paragraphs on positioning and saving window placement read.).

- Claim (Monitor table (a new window goes on the monitor holding its largest part); 'To position an object on a multiple monitor system'; paragraph on saving and restoring window placement (check that the position is still valid; the primary monitor when the monitor is gone); use the monitor's work area): A window belongs on one monitor, chosen as the one containing its largest part; a saved window position must be checked before reuse because the monitor may have moved or been removed, in which case the primary monitor is used; positions should use the monitor's work area rather than the virtual screen.
- Limitations / opposing findings: Win32-level guidance; the studio uses Qt screens (available geometry) in logical pixels; real multi-monitor runs are owner-pending.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied.
- Design hypothesis: Checking the title strip against current work areas guarantees a reopened window can always be grabbed and moved, even after a monitor is unplugged.
- Alternatives: Trusting the saved geometry (window can open invisible on a removed monitor); always centring on the primary monitor (loses the second-monitor setup).
- Test: tests/core_standalone/shell_aux_windows_check.cpp (placement table)
- Decision: MG-405: an auxiliary window reopens at its saved rectangle only while a usable part of its title strip lies on a current monitor's work area; otherwise it moves onto the monitor it overlaps most, or the primary one, keeping its size but shrunk to fit.
- Informs: MG-405

**S767** The Qt Company (2026). *QScreen Class (Qt 6)*. Qt 6 documentation, Qt GUI module (page shows Qt 6.12.1). No DOI; <https://doc.qt.io/qt-6/qscreen.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-405 research); Properties (geometry, availableGeometry, virtualGeometry) and Detailed Description read.).

- Claim (Properties: geometry, availableGeometry (excludes task bar and system menus), virtualGeometry; virtualSiblings(); virtualSiblingAt()): Each screen reports its full geometry and its available geometry, which excludes areas reserved by the window manager such as the task bar; screens sharing a virtual desktop use one coordinate system so windows can move between them.
- Limitations / opposing findings: On X11 the available geometry is only accurate on single-monitor systems (not relevant on Windows); the documentation does not cover hot-plug signals (QGuiApplication).
- Provenance / licence: Qt documentation paraphrased; nothing copied.
- Design hypothesis: Using available geometry keeps reopened windows clear of the task bar on every monitor.
- Alternatives: Full screen geometry (a title strip could land under the task bar).
- Test: tests/gui/test_aux_windows.cpp (placement on the offscreen screens)
- Decision: MG-405: the placement rule receives every screen's available geometry (primary first) in the shared virtual-desktop coordinates.
- Informs: MG-405
### Round 3 backup, restore and disk fault sources (MG-347..MG-351)

**S700** SQLite developers (Hipp et al.) (living document). *VACUUM (SQLite SQL language reference): VACUUM with an INTO clause*. SQLite documentation (sqlite.org). No DOI; <https://www.sqlite.org/lang_vacuum.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-347 research)).

- Claim (2.1 VACUUM with an INTO clause; 3 How VACUUM works): VACUUM INTO writes a new database file that is a consistent snapshot of the original while leaving the original unchanged; the target must not exist or must be empty; when the source uses synchronous NORMAL or FULL the output is flushed to storage after it is written; an unplanned shutdown during the command can leave the output incomplete; compared with the backup API it produces a minimal copy without deleted content.
- Limitations / opposing findings: The page does not state how the snapshot interacts with the write-ahead log beyond the consistency guarantee, nor whether an open transaction on the same connection blocks VACUUM INTO specifically; both are measured by MG-347's tests on this host's engine version.
- Provenance / licence: SQLite documentation (public domain) paraphrased; nothing copied or committed.
- Design hypothesis: An engine-written snapshot into a new file is consistent with every committed transaction, including those still in the write-ahead journal, without copying the live file.
- Alternatives: Copying workspace.sqlite with its -wal/-shm files (rejected: inconsistent, S368); the C online backup API (not reachable through the Qt SQL driver, ADR 0001 decision B); re-serializing rows through the store port (rejected: a second format to keep in sync with migrations).
- Test: tests/workspace_qt/test_workspace_backup.cpp backupWithActiveJournalRestoresEqual (journal size > 0, held reader, manifest equals recomputed, restored copy equals every live version)
- Decision: MG-347: SqliteWorkspaceStore::snapshotInto runs VACUUM INTO a staging file, refuses an existing target, and verification (integrity, foreign keys, blob hashes, summary) runs before the backup is published.
- Informs: MG-347, MG-352, MG-353

**S701** Microsoft (living document (page dated 2018-12-05)). *MoveFileExW function (winbase.h)*. Microsoft Learn, Win32 API reference. No DOI; <https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-movefileexw>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-347 research)).

- Claim (Parameters: lpNewFileName; dwFlags table (MOVEFILE_REPLACE_EXISTING, MOVEFILE_WRITE_THROUGH)): MoveFileEx moves a file or a directory with its children; a directory can only be moved within the same drive; without the replace flag an existing destination makes the move fail, and even with it an existing destination directory is reported as an error; the write-through flag only affects moves performed as copy and delete.
- Limitations / opposing findings: The page does not promise that a rename is durable across power loss; it documents API semantics, not file-system journaling. std::filesystem::rename is the portable call used; its Windows behavior for directories follows this API.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied or committed.
- Design hypothesis: Publishing a fully written and verified staging folder by one same-volume directory rename makes a backup appear complete or not at all, and can never replace an existing backup.
- Alternatives: Writing directly into the final folder (rejected: a crash leaves a folder that looks like a backup); copying the staged files into place (rejected: not atomic, can overwrite).
- Test: tests/core_standalone/workspace_backup_check.cpp checkFailuresPublishNothing and checkCreateAndList (no staging folder left, existing name refused)
- Decision: MG-347: backups are staged in <root>/.staging-<name>/ (same volume as the root) and published by renaming to <root>/<name>/; staging folders are never listed and are removed on any failure.
- Informs: MG-347

**S702** restic authors (living document (stable docs)). *Removing backup snapshots (restic documentation)*. restic documentation (restic.readthedocs.io). No DOI; <https://restic.readthedocs.io/en/stable/060_forget.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-348 research)).

- Claim (Removing snapshots according to a policy; Removing backup snapshots (forget vs prune); Security considerations in append-only mode): forget removes snapshot references by id or by a retention policy, while prune deletes only data that no remaining snapshot references; keep options (last n, hourly, daily, weekly, monthly, yearly, within a duration, tags) are combined so that a snapshot is kept when any option keeps it; the documentation recommends a dry run before forgetting and a repository check afterwards, and refuses policies that would remove everything.
- Limitations / opposing findings: Describes a deduplicating repository of many snapshots, not a song workspace; its retention semantics are a design reference, not a standard. Calendar-period options are not adopted here.
- Provenance / licence: restic documentation (BSD-2-Clause project) paraphrased; nothing copied or committed.
- Design hypothesis: Separating 'which backups to keep' (keep-last count, quota) from 'which data may disappear' (only data held elsewhere) prevents a retention policy from silently deleting unique history.
- Alternatives: Calendar tiers (hourly/daily/weekly) as in restic or Time Machine (deferred); deleting by age only (rejected: may delete unique history).
- Test: tests/core_standalone/workspace_backup_schedule_check.cpp checkPolicyAndPlan (independent no-version-lost oracle) and checkUniqueHistoryKept
- Decision: MG-348: scheduled backups rotate by keep-last count (default 7) and a byte quota, oldest first; a backup is removed only when every version id it lists is in the live song or in a backup that stays; named, manual and unreadable backups are never removed.
- Informs: MG-348

**S703** Apple (living document). *Back up your Mac with Time Machine (Apple Support)*. Apple Support (support.apple.com). No DOI; <https://support.apple.com/en-us/104984>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-348 research)).

- Claim (Learn about backup frequency and duration): Time Machine keeps hourly backups for the past 24 hours, daily backups for the past month and weekly backups for all previous months, and deletes the oldest backups when the backup disk is full.
- Limitations / opposing findings: Consumer whole-disk backup; the page states behavior without design rationale or failure reporting details.
- Provenance / licence: Apple documentation paraphrased; nothing copied or committed.
- Design hypothesis: Musicians expect daily automatic backups without configuration; deleting the oldest backups when space runs out is the familiar behavior that this project deliberately replaces with a visible over-quota status when the oldest backups hold unique history.
- Alternatives: Delete oldest when full like Time Machine (rejected: autocreator.md section 5 forbids silent deletion of unique history); no automatic backups (rejected: daily safety net expected).
- Test: tests/core_standalone/workspace_backup_schedule_check.cpp checkSchedulerOverDays (one per day, catch-up) and checkFailureVisibleAndQuota (over quota shown, nothing unknown deleted)
- Decision: MG-348: a scheduled backup is due 24 hours after the newest scheduled backup (1..168 h), caught up at the next tick after a missed day; when over the quota and nothing may be removed, the status says so and nothing is deleted.
- Informs: MG-348

**S704** SQLite developers (Hipp et al.) (living document). *Database File Format (SQLite): 1.3 The Database Header*. SQLite documentation (sqlite.org). No DOI; <https://www.sqlite.org/fileformat2.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-349 research)).

- Claim (1.3 The Database Header; 1.3.1 Magic Header String; 1.3.14 User Version Number; 1.3.15 Application ID): Every SQLite database starts with the 16-byte header string 'SQLite format 3' followed by a NUL byte; the header records the page size, a file change counter, the user version number (set by PRAGMA user_version and unused by SQLite itself) and an application id (set by PRAGMA application_id) that identifies the owning application.
- Limitations / opposing findings: Describes the file layout only; it says nothing about whether a file with a valid header holds consistent application data.
- Provenance / licence: SQLite documentation (public domain) paraphrased; nothing copied or committed.
- Design hypothesis: Checking the identity and schema version recorded with a backup before opening it, plus the adapter's application-id and newer-schema refusal, stops a backup from another application or a newer MidiGenesis from being restored.
- Alternatives: Opening the file and relying on queries to fail (rejected: later failures would be harder to explain and could happen after copying).
- Test: tests/core_standalone/workspace_restore_check.cpp and tests/workspace_qt/test_workspace_restore.cpp (newer schema refused with ws.restore.schema before anything is opened or copied)
- Decision: MG-349: verifyBackupForRestore refuses a manifest whose schema version is outside 1..kSchemaVersion; the SQLite adapter keeps refusing other applications' files (application id) and newer schemas.
- Informs: MG-349

**S705** Git project (living document). *git-fsck documentation*. Git reference manual (git-scm.com). No DOI; <https://git-scm.com/docs/git-fsck>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-349 research)).

- Claim (DESCRIPTION; OPTIONS (--connectivity-only, --full); DISCUSSION): git fsck verifies object hashes and that objects referenced from reachable objects exist, reporting hash mismatches and missing objects; a connectivity-only check skips reading blobs and therefore cannot detect blob corruption; fsck cannot repair corrupt objects and points to backups or other copies.
- Limitations / opposing findings: Git's object model differs from the workspace's revision envelopes; the page is a design analogy for content-addressed history, not a requirement.
- Provenance / licence: Git documentation (GPL-2.0 project documentation) paraphrased; nothing copied or committed.
- Design hypothesis: Hash checks of each stored blob do not prove that every version's referenced content exists; reading every version completely (envelope plus every referenced blob) does.
- Alternatives: Engine integrity check and blob re-hash only (rejected: an envelope reference is not a foreign key); sampling versions (rejected: a missing old version would go unnoticed).
- Test: tests/workspace_qt/test_workspace_restore.cpp damagedBackupsRefused (a score blob removed and the manifest rewritten to match: refused)
- Decision: MG-349: restore verification decodes every stored version of the backup copy with all content it refers to before anything is copied; one failure refuses the restore (ws.restore.content).
- Informs: MG-349

**S706** Microsoft (living document (page dated 2025-07-14)). *System Error Codes (0-499) (WinError.h)*. Microsoft Learn, Win32 documentation. No DOI; <https://learn.microsoft.com/en-us/windows/win32/debug/system-error-codes--0-499->. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-350 research)).

- Claim (ERROR_ACCESS_DENIED, ERROR_WRITE_PROTECT, ERROR_WRITE_FAULT, ERROR_SHARING_VIOLATION, ERROR_LOCK_VIOLATION, ERROR_HANDLE_DISK_FULL, ERROR_DISK_FULL): Windows reports access denied (5), write protected media (19), device write faults (29), sharing violations when another process uses a file (32), lock violations on a locked region (33), and a full disk (39 handle disk full, 112 not enough space) as distinct system error codes.
- Limitations / opposing findings: Lists codes and one-line descriptions only; how SQLite maps them to its own result codes is not covered here (the adapter maps SQLite primary result codes).
- Provenance / licence: Microsoft documentation paraphrased; nothing copied or committed.
- Design hypothesis: Many operating-system causes lead to the same user action, so four user-facing kinds (full, permission, locked, I/O) plus corrupt and other give actionable messages.
- Alternatives: Showing raw error codes (rejected: not actionable); one generic 'save failed' message (rejected: hides what to do).
- Test: tests/core_standalone/workspace_disk_fault_check.cpp checkClassification; tests/workspace_qt/test_workspace_disk_faults.cpp
- Decision: MG-350: classifyStoreFailure maps ws.store.disk_full / permission / busy / io / corrupt to plain messages and actions without paths; the save badge tooltip shows them with the retry and recovery-copy actions.
- Informs: MG-350

**S707** SQLite developers (Hipp et al.) (living document). *File Locking And Concurrency In SQLite Version 3*. SQLite documentation (sqlite.org). No DOI; <https://www.sqlite.org/lockingv3.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-350 research)).

- Claim (3.0 Locking; 4.0-4.1 Rollback and hot journals; 5.0 Writing to a database file; 6.0 How To Corrupt Your Database Files): SQLite uses shared, reserved, pending and exclusive locks; a writer that cannot obtain the reserved lock because another connection holds it gets SQLITE_BUSY while readers continue; hot journals are rolled back on the next open; databases can be corrupted by unreliable locking or flushes and by deleted hot journals.
- Limitations / opposing findings: Written for the rollback journal; in WAL mode the write lock is still exclusive between writers but readers do not block the writer.
- Provenance / licence: SQLite documentation (public domain) paraphrased; nothing copied or committed.
- Design hypothesis: A second connection holding the write lock reproduces 'another program holds the song file' for real: the store's busy timeout expires and the save fails as locked without touching stored history.
- Alternatives: Simulating busy in the statement hook (kept only for the I/O case).
- Test: tests/workspace_qt/test_workspace_disk_faults.cpp lockedByAnotherConnection
- Decision: MG-350: locked-file failures are injected with a real second connection holding BEGIN IMMEDIATE; the failed save stays failed until an explicit retry after the lock is released.
- Informs: MG-350

**S708** Microsoft (living document (page dated 2025-12-30)). *TerminateProcess function (processthreadsapi.h)*. Microsoft Learn, Win32 API reference. No DOI; <https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-terminateprocess>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-351 research)).

- Claim (Remarks): TerminateProcess unconditionally ends a process and all its threads; global state of DLLs may be left inconsistent; pending I/O is cancelled or completed before the process object exits; a process terminating itself does not return from the call, and a process cannot prevent its own termination.
- Limitations / opposing findings: Termination leaves the operating system's file cache intact; it does not model power loss or drive write caches.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied or committed.
- Design hypothesis: Terminating the helper from inside the statement hook at each statement boundary reproduces a crash at exact transaction points without any clean-up code running.
- Alternatives: Random-time external kills only (kept for between-save kills; they cannot target statement boundaries); debugger breakpoints (rejected: not a crash).
- Test: tests/workspace_qt/test_workspace_powerloss.cpp terminationAtEveryStatement and repeatedKillsBetweenSaves
- Decision: MG-351: the powerloss helper calls TerminateProcess on itself before and after every statement of one save; the evidence states that this is process termination, not a power cut.
- Informs: MG-351

**S709** Microsoft (living document (page dated 2018-12-05)). *FlushFileBuffers function (fileapi.h)*. Microsoft Learn, Win32 API reference. No DOI; <https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-flushfilebuffers>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-351 research)).

- Claim (Remarks): Writes normally go to an operating-system buffer that is written to the device later; FlushFileBuffers writes a file's buffered data to the device; frequent flushing is inefficient because of disk caching, and critical data needs unbuffered, write-through I/O.
- Limitations / opposing findings: Says nothing about drives that acknowledge a flush before the data is on persistent media; that behavior (S368) can only be checked with real power cuts.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied or committed.
- Design hypothesis: Durability against power loss depends on flushes reaching persistent media, which process-termination tests cannot observe; power-cut evidence must be separate and is not claimed.
- Alternatives: Claiming power-loss safety from process-kill results (rejected: autocreator.md section 5 forbids it).
- Test: None (explains why no hardware result is produced); tests/workspace_qt/test_workspace_powerloss.cpp documents the process-level scope
- Decision: MG-351: evidence separates process termination, simulated write failures and the optional, not performed, owner power-cut procedure.
- Informs: MG-351

**S710** Microsoft (2025). *ListItem Control Type (UI Automation)*. Microsoft Learn, Win32 UI Automation documentation. No DOI; <https://learn.microsoft.com/en-us/windows/win32/winauto/uiauto-supportlistitemcontroltype>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-530 research).).

- Claim (Relevant Properties; Required Control Patterns; Required Events; Remarks): A list item's Name comes from its text label; IsOffscreen must say whether the item is scrolled into view; a selectable list item implements the SelectionItem pattern; focus-changed, name-changed and structure-changed events are required; a container hosting list items should navigate between the items with the arrow keys.
- Method: Platform specification for UI Automation providers.
- Limitations / opposing findings: Written for UI Automation providers in general; Qt maps its own interfaces to these properties, which this feature checks through Qt's interface only, not with a UI Automation client or screen reader.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied.
- Design hypothesis: Exposing each note in view as a list item whose name carries pitch, position, length, velocity, track and state, with offscreen marking and focus and name-change events, lets a screen-reader user identify and follow the note being edited.
- Alternatives: One long description of the whole roll (no per-note navigation); a separate mirrored list widget (two focus targets and selections).
- Test: tests/gui/test_layered_roll_accessibility.cpp; core.pianoroll_accessible_notes
- Decision: MG-530: the layered roll has role List and one ListItem per note in view; names from describeNote; the cursor note outside the view stays listed and is marked offscreen; Focus, SelectionWithin, NameChanged and ValueChanged events; keyboard focus never moves.
- Informs: MG-530

**S711** The Qt Company (living page). *QAccessibleInterface Class (Qt 6)*. doc.qt.io. No DOI; <https://doc.qt.io/qt-6/qaccessibleinterface.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-530 research).).

- Claim (Detailed Description: Relationships and Navigation, Properties; Member Function Documentation): A child may be a sub-element of an object rather than a separate widget; child() returns nullptr for an invalid child; indexOfChild() returns -1 for a non-child; childAt() and rect() use screen coordinates and are reliable only for visible objects; isValid() reports whether the data the interface needs is still valid; every object provides a Name.
- Method: API reference.
- Limitations / opposing findings: The page does not describe how virtual child interfaces are owned; cache ownership comes from the QAccessible class page (S609).
- Provenance / licence: The Qt Company documentation paraphrased; nothing copied.
- Design hypothesis: Virtual child interfaces keyed by note ID that turn invalid when their note leaves the view give stable identity without a widget per note.
- Alternatives: A QWidget per note (unbounded objects, rejected by the roll architecture); fresh interfaces per query (unstable identity).
- Test: tests/gui/test_layered_roll_accessibility.cpp (itemsFollowTheView, notesInViewAreItems)
- Decision: MG-530: RollNoteAccessible children registered in Qt's cache by note ID, invalid once their note leaves the list, deleted and never re-bound; rect clipped to the roll in screen coordinates; childAt hit-tests the drawn rectangles.
- Informs: MG-530

**S712** Microsoft (2022). *Text scaling (Windows apps)*. Microsoft Learn, Windows apps design: input and text. No DOI; <https://learn.microsoft.com/en-us/windows/apps/design/input/text-scaling>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-535 research); redirected to the develop/input/text-scaling path of the same article.).

- Claim (Overview; Support; UX guidance (Use auto-sizing, Use text wrapping, Specify text trimming behavior, Use a tooltip, Support text scaling natively)): Windows lets a person resize text only, from 100 % to 225 %; WinUI supports it by default, but apps with custom controls, hard-coded heights or older frameworks must update, and Win32 support is limited to menus, icons and toolbars; guidance: use auto-sizing instead of absolute sizes, enable text wrapping, prefer clipping to ellipses and offer the full text in a tooltip when text is clipped, and handle TextScaleFactorChanged for native support.
- Method: Platform design guidance.
- Limitations / opposing findings: Written for WinUI and XAML; it names the UISettings event but not the registry value this feature reads; no claim about how Qt applications are affected beyond the Win32 statement.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied.
- Design hypothesis: Scaling the Qt application font by the Windows text size, with wrapping and font-relative minimum heights for the prompt and a full-text tooltip for single-line notices, keeps the prompt, notices and save status legible up to 225 %.
- Alternatives: Rely on DPI scaling (enlarges everything; MG-534); per-panel zoom; no support (text stays at 100 %).
- Test: tests/gui/test_text_scale.cpp
- Decision: MG-535: View > Text size with Follow Windows (default) and 100..225 %; the preference is stored at once per user; the prompt wraps with at least 3 lines; the status bar exposes the full notice as tooltip and accessible description.
- Informs: MG-535

**S713** Microsoft (living page). *SystemParametersInfoW function (winuser.h): SPI_GETCLIENTAREAANIMATION*. Microsoft Learn, Win32 API reference. No DOI; <https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-systemparametersinfow>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-536 research); the Accessibility parameters table was read; the last 1.6 KB of the page were not read.).

- Claim (Parameters, uiAction, Accessibility parameters table (SPI_GETCLIENTAREAANIMATION)): SPI_GETCLIENTAREAANIMATION (0x1042) determines whether animations are enabled; pvParam receives a BOOL that is TRUE when animations are enabled; the page notes that flashing, blinking, flickering and moving content can cause seizures in people with photosensitive epilepsy and that this flag tells whether such animations were disabled in the client area; not supported on Windows Server 2003 and XP/2000.
- Method: API reference.
- Limitations / opposing findings: The page does not say how often the value changes or how to be told of a change while running (only that setters can broadcast WM_SETTINGCHANGE); this feature reads it at window start only.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied.
- Design hypothesis: Starting with reduced motion when Windows animations are off, and storing the person's own choice at once, removes non-essential motion for people who already asked Windows for it, without an extra step.
- Alternatives: Qt QAccessibilityHints motion preference (Qt 6.12+, not in the 6.11 kit); ignore the system setting (previous behaviour).
- Test: tests/gui/test_reduced_motion.cpp
- Decision: MG-536: without a stored choice the studio follows SPI_GETCLIENTAREAANIMATION; View > Reduce motion turns off the 6 widget effects and dock animation and is stored at once; View > Follow playhead is a separate stored choice.
- Informs: MG-536

**S714** The Qt Company (living page). *QAccessibleAnnouncementEvent Class (Qt 6)*. doc.qt.io. No DOI; <https://doc.qt.io/qt-6/qaccessibleannouncementevent.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-537 research).).

- Claim (Detailed Description; Public Functions (constructors, message, politeness, setPoliteness)): Since Qt 6.8 a QAccessibleAnnouncementEvent, used with QAccessible::updateAccessibility, asks assistive technologies to announce a message; it can be created for an interface or a QObject, and its politeness defaults to Polite and can be set (Polite or Assertive).
- Method: API reference.
- Limitations / opposing findings: The page does not define how each politeness is voiced or which platforms forward the event; Windows behaviour through UI Automation is not verified here (MG-540).
- Provenance / licence: The Qt Company documentation paraphrased; nothing copied.
- Design hypothesis: Announcing save failures and provider problems assertively, and approval counts politely, on the status bar lets a screen-reader user notice them from any panel without losing their place.
- Alternatives: Modal message boxes (steal focus); only changing a label (no event); NameChanged events (pre-6.8 fallback, kept).
- Test: tests/gui/test_accessible_alerts.cpp
- Decision: MG-537: AlertCenter posts each alert as status bar text and, while a client is active, as an announcement on the status bar (assertive for save, provider and network errors; polite for recovery and approval counts); repeats are suppressed; focus never moves.
- Informs: MG-537

**S715** Microsoft (2020). *Keyboard (Windows UX guidelines for Win32 apps)*. Microsoft Learn, Win32 UX guide (written for Windows 7). No DOI; <https://learn.microsoft.com/en-us/windows/win32/uxguide/inter-keyboard>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-538 research).).

- Claim (Design concepts: Shortcut keys; Guidelines: Shortcut keys (Document all shortcut keys); Choosing shortcut keys): Shortcut keys are meant to be memorized and are documented only in menus, tooltips and Help; all shortcut keys should be documented in menu bar items, toolbar tooltips and a single Help article listing them; programs with many shortcut keys should let people customize them; F1 displays Help and Shift+F1 context-sensitive Help; shortcut keys are not localized while access keys are.
- Method: Platform design guideline (Windows 7 era; the page says much of it still applies in principle).
- Limitations / opposing findings: Written for Windows 7 and not updated for current Windows design; it speaks of keys, not of how their names are translated for display, which this feature takes from Qt (S493).
- Provenance / licence: Microsoft documentation paraphrased; nothing copied.
- Design hypothesis: One live, searchable reference opened with F1 plus the current key in each command's tooltip lets people find and keep track of keys, including after they customize them.
- Alternatives: Only the repository's keyboard.md (outside the program); a static printed sheet (goes stale after remapping).
- Test: tests/gui/test_shortcut_help.cpp
- Decision: MG-538: Help > Keyboard reference (F1) lists the live key map in native, translated key names plus the piano-roll and focus keys, with word search; command tooltips name the current key and follow remapping.
- Informs: MG-538

### Round 3 persistent versions and alternatives sources (MG-382..MG-386)

**S730** Git project (living document (current at access)). *git-switch documentation (DESCRIPTION, OPTIONS --merge and --discard-changes)*. git-scm.com reference manual. No DOI; <https://git-scm.com/docs/git-switch>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-382 research)).

- Claim (DESCRIPTION; OPTIONS (--merge, --conflict, --discard-changes)): Switching updates the working tree and index to the target branch so that new commits go to that branch's tip; the switch is aborted when it would lose local changes; explicit options either carry local changes over with a merge (conflicts kept for resolution) or discard them.
- Method: Reference documentation of a version-control tool.
- Limitations / opposing findings: Describes file-based source control, not musical versions; the carry-over option is a merge, which this feature deliberately does not offer.
- Provenance / licence: Git documentation paraphrased; nothing copied or committed.
- Design hypothesis: Saving the person's pending edit to its own branch before switching (or refusing the switch when that fails) prevents work from silently landing on the target branch.
- Alternatives: Carrying unsaved edits to the target (a merge, MG-384 territory); discarding them (rejected: data loss).
- Test: tests/core_standalone/workspace_branch_switch_check.cpp; tests/gui/test_studio_branch_switch.cpp
- Decision: MG-382: a switch writes no history record; the pending edit is stored on the leaving branch first and a failed save refuses the switch; pending work of another branch is refused by one origin guard.
- Informs: MG-382
### Round 3 version diff source (MG-383)

**S731** Git project (living document (current at access)). *git-diff documentation (OPTIONS -M/--find-renames similarity index)*. git-scm.com reference manual. No DOI; <https://git-scm.com/docs/git-diff>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-383 research)).

- Claim (OPTIONS: -M[<n>], --find-renames[=<n>]): Rename detection pairs a deleted and an added file as a rename when their content is similar enough; the similarity threshold is configurable with a default of 50 percent, and 100 percent limits detection to exact renames.
- Method: Reference documentation of a version-control tool.
- Limitations / opposing findings: Applies to text files without identities; says nothing about musical material; the page does not call the method heuristic but defines it by a similarity threshold.
- Provenance / licence: Git documentation paraphrased; nothing copied or committed.
- Design hypothesis: Because song notes and tracks already carry stable IDs, a move can be reported exactly by identity instead of being inferred from similarity, avoiding ambiguous matches between repeated notes.
- Alternatives: Similarity-based matching of notes (rejected: ambiguous); position-only matching (used only for chords and sections, which have no IDs).
- Test: tests/core_standalone/workspace_version_diff_check.cpp
- Decision: MG-383: notes and tracks are compared by stable ID (a changed start or track is one move); chords by start tick and sections by start bar; locks reported apart from content.
- Informs: MG-383
### Round 3 selective merge source (MG-384)

**S732** Git project (living document (current at access)). *git-merge-file documentation (DESCRIPTION, OPTIONS)*. git-scm.com reference manual. No DOI; <https://git-scm.com/docs/git-merge-file>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-384 research)).

- Claim (DESCRIPTION; OPTIONS (--ours, --theirs, --union, --diff3, --zdiff3)): A three-way file merge applies the changes from a common base to the other version onto the current version; when both sides change the same lines, the conflict is marked in the output and counted in the exit status (0 = clean); options exist to resolve conflicts automatically in favour of one side or by union, and to change the conflict marker style.
- Method: Reference documentation of a version-control tool.
- Limitations / opposing findings: Line-based text merge; musical items here are merged by stable identity instead of lines; the page does not explicitly describe what the diff3 style shows.
- Provenance / licence: Git documentation paraphrased; nothing copied or committed.
- Design hypothesis: Applying only the changes made since the common ancestor, and stopping on items both sides changed, keeps every independent edit and never silently overwrites the person's work.
- Alternatives: Automatic side-wins options such as ours/theirs/union (rejected for conflicts: the plan forbids automatic merge of conflicting material).
- Test: tests/core_standalone/workspace_selective_merge_check.cpp
- Decision: MG-384: per item, incoming-only changes are taken, current-only changes kept, differing changes on both sides are conflicts with base/current/incoming values; the commit is refused while conflicts remain.
- Informs: MG-384
### Round 3 three-way conflict contract source (MG-385)

**S733** Microsoft (living document (current at access)). *Visual Studio Code documentation: Merge conflicts (3-way merge editor)*. code.visualstudio.com documentation. No DOI; <https://code.visualstudio.com/docs/sourcecontrol/merge-conflicts>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-385 research)).

- Claim (Use the 3-way merge editor; Accept changes in the merge editor; Manual edits in the merge editor; Alternative layouts): The 3-way merge editor shows the incoming and current versions side by side with the result below; the common ancestor (base) can be shown through an alternative layout; per conflict the user accepts one side or combines both, may edit the result by hand, and an unresolved-conflict count guides the user to what remains.
- Method: Product documentation of a widely used editor (describes features, not measured usability).
- Limitations / opposing findings: Text files and a pointer-driven editor; no evidence that the layout suits musical material; no user study.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied or committed; no UI code or artwork reused.
- Design hypothesis: Showing base, current and incoming for every conflict, with explicit per-conflict choices (keep current, take incoming, take base, manual) and a remaining-conflict count, lets the person decide without automatic overwrites.
- Alternatives: Two-way view without the base (rejected: the reason for a conflict is invisible); automatic resolution (rejected by the plan).
- Test: tests/core_standalone/workspace_merge_conflicts_check.cpp; tests/gui/test_studio_merge.cpp
- Decision: MG-385: every conflict row carries base/current/incoming text and allowed choices; keep current is the default; rows are deterministic; no rows without a common ancestor.
- Informs: MG-385
### Round 3 revision restore source (MG-386)

**S734** Git project (living document (current at access)). *git-revert documentation (DESCRIPTION, EXAMPLES)*. git-scm.com reference manual. No DOI; <https://git-scm.com/docs/git-revert>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-386 research)).

- Claim (DESCRIPTION; EXAMPLES): Reverting records new commits that reverse earlier changes so the original history stays intact; the page contrasts this with resetting or restoring, which discard uncommitted work or move the branch instead of adding to it.
- Method: Reference documentation of a version-control tool.
- Limitations / opposing findings: Reverts individual commits rather than restoring a whole earlier state; file-based.
- Provenance / licence: Git documentation paraphrased; nothing copied or committed.
- Design hypothesis: Restoring an earlier state as a new version (never moving the head back or deleting versions) keeps every intervening version restorable and makes the restore itself undoable.
- Alternatives: Moving the branch head back (rejected: rewrites history and loses intervening work from the branch).
- Test: tests/core_standalone/workspace_revision_restore_check.cpp; tests/gui/test_studio_restore.cpp
- Decision: MG-386: restore appends one version with exactly the chosen content (hash equal), records the target and a restore decision, and leaves every version reachable.
- Informs: MG-386
**S750** Microsoft (living document (page updated 2024-02-22)). *PROCESS_MEMORY_COUNTERS_EX structure (psapi.h)*. Microsoft Learn, Win32 API reference. DOI none; <https://learn.microsoft.com/en-us/windows/win32/api/psapi/ns-psapi-process_memory_counters_ex>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-542 research); the Members section was read.)

- Claim (Members: PeakWorkingSetSize, PagefileUsage, PeakPagefileUsage, PrivateUsage): PeakWorkingSetSize is the peak working set in bytes; PagefileUsage and PrivateUsage are the commit charge (private memory committed for the process) and PeakPagefileUsage is the peak commit charge over the lifetime of the process.
- Method: Platform API reference.
- Limitations / opposing findings: Lifetime peaks cannot be reset per phase inside one process; working set depends on memory pressure from other processes; commit charge excludes shared/mapped memory such as DLL images.
- Provenance / licence: Cited and paraphrased only; no documentation text copied.
- Design hypothesis: Running each journey in its own short-lived process makes the lifetime peaks attributable to that journey, giving a comparable per-journey memory baseline.
- Alternatives: In-process deltas (peaks not resettable); heap instrumentation (misses Qt and driver allocations); ETW traces (heavier, not needed for a baseline).
- Test: perf.studio_baseline_smoke (positive peaks per journey); perf.studio_baseline_record (recorded reports)
- Decision: MG-542: studio_baseline reports PeakWorkingSetSize and PeakPagefileUsage (peak private bytes) of one child process per journey.
- Informs: MG-542, MG-548

**S751** Microsoft (living document (page updated 2025-08-15)). *GetSystemTimes function (processthreadsapi.h)*. Microsoft Learn, Win32 API reference. DOI none; <https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-getsystemtimes>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-542 research); parameters and remarks were read.)

- Claim (Parameters lpIdleTime, lpKernelTime, lpUserTime; Remarks): GetSystemTimes returns idle, kernel and user time in 100-ns ticks summed over all processors (of the caller's processor group above 64 processors); the kernel time includes the idle time.
- Method: Platform API reference.
- Limitations / opposing findings: System-wide busy fraction only (not which process); a 1 s sample before and after a run does not capture load changes during it; on machines with more than 64 processors only one processor group is summed.
- Provenance / licence: Cited and paraphrased only; no documentation text copied.
- Design hypothesis: Recording the busy fraction 1 - idle/(kernel + user) before and after a run makes runs on a loaded host (concurrent builds) identifiable, so their timings are not mistaken for idle-host results.
- Alternatives: PDH processor counters (more setup, same information); no load record (hides noise).
- Test: perf.studio_baseline_checker (loaded_host must agree with the samples, threshold 0.5); recorded reports
- Decision: MG-542: every baseline report carries load_before, load_after and loaded_host (> 0.5).
- Informs: MG-542, MG-550, MG-551

**S752** Library of Congress, Sustainability of Digital Formats (living document (page updated 2025-06-10; description updated 2024-03-01)). *Standard MIDI File (SMF) Format Description (fdd000119)*. Library of Congress, Digital Formats. DOI none; <https://www.loc.gov/preservation/digital/formats/fdd/fdd000119.shtml>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-543 research); identification, description and relationship sections read.)

- Claim (Identification and description; Relationship to other formats (MIDI_SD)): The Standard MIDI File is a wrapper format for MIDI sequence data: a header chunk identifies the track chunks that follow, and meta-events carry items such as track names and copyright notices; rendering and fidelity are those of the wrapped MIDI sequence data.
- Method: Format description maintained by a national library (secondary to the MIDI Association specification RP-001, which is members-only).
- Limitations / opposing findings: Status marked partial; it does not reproduce the chunk byte layout; the normative specification is the MIDI Association RP-001 document, not read here.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Writing stress cases as Standard MIDI Files makes them usable in other tools, and re-importing the bytes through the project's own reader proves that the note counts survive the interchange format.
- Alternatives: Ship only the in-memory generator (not usable outside tests); MusicXML (much larger for 1M notes); project JSON (not readable by other tools).
- Test: core.stress_fixtures (SMF export and re-import of notes100k, and notes1m in optimized builds: per-track counts); perf.stress_fixture_tool_write
- Decision: MG-543: stress_fixture_tool writes any stress case as an SMF to a new path; the check re-imports SMF bytes and compares per-track counts.
- Informs: MG-543

**S753** Melissa E. O'Neill (2014). *PCG: A Family of Simple Fast Space-Efficient Statistically Good Algorithms for Random Number Generation*. Harvey Mudd College technical report HMC-CS-2014-0905. DOI none; <https://www.pcg-random.org/paper.html>. Accessed 2026-12-01; verification: publisher page (One read-only fetch of the author's paper page on 2026-12-01 (MG-543 research); title, report number, abstract-level description and errata note read; full text not read.)

- Claim (Paper page: description and errata note): PCG builds on a linear congruential generator, a base generator with weak statistical properties but other desirable ones (speed, small state), and improves output quality by permuting the LCG output.
- Method: Technical report proposing a generator family with empirical statistical testing.
- Limitations / opposing findings: Statistical quality matters for simulation, not for test fixtures whose content is pinned by a fingerprint; full text not read here.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Stress fixtures need reproducibility and coverage of ranges, not statistical quality, so the MG-430 LCG (high bits) can stay; its exact output is pinned per case by a fingerprint, and keeping it preserves the content earlier evidence used.
- Alternatives: PCG or mt19937 (better statistics, would change existing fixture content); stored fixture files.
- Test: core.stress_fixtures (recorded fingerprints; same seed same content; different seed different content)
- Decision: MG-543: the catalogue wraps the unchanged MG-430 generator; fingerprints are recorded per case.
- Informs: MG-543

**S754** Google, web.dev (living document (no date shown on the page)). *Measure performance with the RAIL model*. web.dev articles. DOI none; <https://web.dev/articles/rail>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-544 research); response and animation sections read.)

- Claim (Animation (frame budget) and Response sections): At 60 frames per second a frame has at most about 16 ms; the page advises keeping application work to about 10 ms per frame because the browser needs the remainder to render, and completing input-driven transitions within 100 ms so they feel immediate (handling input within 50 ms).
- Method: Practitioner performance model for web applications; the page itself recommends the newer Core Web Vitals.
- Limitations / opposing findings: Written for browsers, not native Qt applications; the 10 ms split assumes a browser rendering pipeline; superseded for web metrics by Core Web Vitals.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: The 16.7 ms AutoCreator target must be read as total frame time; a work-only measurement at 16.7 ms leaves no margin for presentation, so the report names presentation as excluded and does not equate a met work target with smooth display.
- Alternatives: Measure presented frames with a display pipeline probe (not available in a remote session); adopt a 10 ms work target (not the owner's stated target).
- Test: perf.frame_budget_checker (labels from median p95 vs 16.7 / 33 ms); recorded report
- Decision: MG-544: frame_budget_bench reports work-only visible-frame time against 16.7 ms and 33 ms and states that presentation is excluded.
- Informs: MG-544, MG-545

**S755** Microsoft (living document (page updated 2025-12-13)). *Acquiring high-resolution time stamps*. Microsoft Learn, Win32 system information. DOI none; <https://learn.microsoft.com/en-us/windows/win32/sysinfo/acquiring-high-resolution-time-stamps>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-544 research); guidance, FAQ and resolution sections read.)

- Claim (Guidance for acquiring time stamps; General FAQ; Resolution, Precision, Accuracy, and Stability): QueryPerformanceCounter is the recommended source for measuring short intervals on one system, with resolution of a microsecond or better on TSC-based systems; it is monotonic, unaffected by system time changes, and readings from one thread need no plus or minus one tick ordering allowance; GetTickCount64 has only 10-16 ms resolution.
- Method: Platform documentation.
- Limitations / opposing findings: Says nothing about scheduler preemption or load, which dominate frame-time variance on a shared host.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Timing frames with std::chrono::steady_clock (QPC on MSVC) on the UI thread gives sub-microsecond resolution, far below millisecond frame times; variance therefore comes from the workload and host load, which are reported.
- Alternatives: GetTickCount64 (10-16 ms resolution, unusable for 16.7 ms targets); RDTSC directly (discouraged by the page).
- Test: perf.frame_budget_smoke; recorded report
- Decision: MG-544/MG-545: frame and input timings use steady_clock on the thread doing the work.
- Informs: MG-544, MG-545, MG-551

**S756** Jakob Nielsen (Nielsen Norman Group) (1993 (excerpt from Usability Engineering; page updated 2014)). *Response Times: The 3 Important Limits*. Nielsen Norman Group articles. DOI none; <https://www.nngroup.com/articles/response-times-3-important-limits/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-545 research); the three limits and their explanation were read.)

- Claim (The three response-time limits (0.1 s, 1 s, 10 s)): About 0.1 s is the limit for a response to feel instantaneous, as if the user manipulates the object directly; about 1 s keeps the user's flow of thought uninterrupted though the delay is noticed; about 10 s is the limit for keeping attention, beyond which progress feedback is needed.
- Method: Expert synthesis from earlier human-factors literature (Miller 1968; Card et al. 1991), not a new experiment.
- Limitations / opposing findings: Rules of thumb, not measured thresholds for music editing; direct-manipulation perception of drag feedback may need tighter bounds; says nothing about how latency is measured.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Click selection, drag preview and visible commit on the roll should complete within 100 ms of the input arriving so they feel like direct manipulation; durable storage may lag behind visible feedback as long as its state is shown.
- Alternatives: 50 ms input handling (S754's stricter split); 1 s for commit (too loose for direct manipulation).
- Test: perf.interaction_latency_checker (meets_100 only on click_select, drag_preview, commit); recorded report
- Decision: MG-545: input feedback rows are labelled against 100 ms; durable flush and the core hit test are reported without that label.
- Informs: MG-545, MG-550, MG-551

**S757** The Qt Company (living document (Qt 6)). *QCoreApplication Class (Qt 6): sendEvent and postEvent*. Qt 6 documentation. DOI none; <https://doc.qt.io/qt-6/qcoreapplication.html#sendEvent>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-545 research); sendEvent and postEvent descriptions read.)

- Claim (QCoreApplication::sendEvent; QCoreApplication::postEvent): sendEvent delivers an event synchronously through notify() to the receiver and returns the handler's result when it has run, without deleting the event; postEvent queues a heap event for later delivery by the event loop.
- Method: Framework API documentation.
- Limitations / opposing findings: Synchronous delivery skips the operating system's input queue and any events queued ahead, so measured times exclude OS input latency and queue waits.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Delivering real mouse events with sendEvent and ending with a synchronous repaint measures exactly the application's own input-to-frame work through the same handler path user input takes.
- Alternatives: OS-level input injection (SendInput: adds OS queueing, needs foreground focus, unreliable in a remote session); postEvent plus event loop (adds unrelated queued work).
- Test: perf.interaction_latency_smoke; recorded report (effect checks)
- Decision: MG-545: interaction_latency_bench delivers QMouseEvents with sendEvent and ends each sample with QWidget::repaint.
- Informs: MG-545

**S758** SQLite project (living document). *EXPLAIN QUERY PLAN*. sqlite.org documentation. DOI none; <https://www.sqlite.org/eqp.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-546 research); table and index lookups, temporary sorting and the format caveat were read.)

- Claim (Sections on table and index scans, temporary sorting B-trees; introductory caveat): EXPLAIN QUERY PLAN reports one line per table access: SCAN visits all rows (possibly in index order), SEARCH visits a subset through an index or the rowid; USING INDEX / USING COVERING INDEX name the index; USE TEMP B-TREE FOR ORDER BY means the rows are sorted in a temporary b-tree, which an index can often avoid. The output format is for interactive analysis and has changed between versions.
- Method: Engine documentation.
- Limitations / opposing findings: Format not a stable interface (changed in 3.24.0 and 3.36.0); the check therefore records the SQLite version and tolerates wording; a plan shows access paths, not times.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: A statement whose plan searches an index (no full SCAN of a growing table, no temporary sort of it) keeps its cost bounded by the rows it returns as history grows; the plan is the engine's own evidence.
- Alternatives: Time lookups at two sizes only (cannot tell an index from a fast scan at small sizes); read the schema by hand (misses the planner's actual choice).
- Test: perf.workspace_scale_smoke and perf.workspace_scale_record (every profiled statement indexed); test_workspace_schema.py test_migration_0007_history_indexes
- Decision: MG-546: workspace_scale_bench records EXPLAIN QUERY PLAN for the store's growing-table statements; scans and sorts found on schema 6 are fixed by migration 0007.
- Informs: MG-546

**S759** SQLite project (living document). *The SQLite Query Optimizer Overview*. sqlite.org documentation. DOI none; <https://www.sqlite.org/optoverview.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-546 research); sections 2, 2.1, 10 and 10.1 were read.)

- Claim (Section 2 (WHERE clause analysis), 2.1 (index term usage examples), 10 (ORDER BY optimizations), 10.1 (partial ORDER BY via index)): Index columns are usable for WHERE terms as a left-most prefix constrained by equality (the right-most usable column may carry an inequality); the planner can satisfy ORDER BY from an index to avoid sorting and weighs that against other uses of indexes.
- Method: Engine documentation.
- Limitations / opposing findings: Describes the planner in general; whether a given statement uses a given index is confirmed only by its plan (S758).
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Indexing the equality column first and the ORDER BY column second (rowid is implied in every index) lets the planner both find and order the rows from the index, removing the scan and the temporary sort.
- Alternatives: Rewrite the queries (changes store code paths in several places); cache results in memory (unbounded growth, stale reads).
- Test: test_workspace_schema.py test_migration_0007_history_indexes (plans use the new indexes, no TEMP B-TREE)
- Decision: MG-546: migration 0007 adds checkpoints(branch_id, created_at), events(kind), proposals(status) and decisions(created_at).
- Informs: MG-546

**S780** Microsoft (living document (page dated 2026-11-10)). *Keyboard accessibility - Windows apps*. Microsoft Learn, Windows apps design: accessibility. No DOI; <https://learn.microsoft.com/en-us/windows/apps/design/accessibility/keyboard-accessibility>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-539 research)).

- Claim (Keyboard navigation among UI elements; Keyboard alternatives to pointer actions; Keyboard shortcuts): Keyboard access is a primary interaction model: every control that can be activated by pointer must be reachable by Tab and invokable by keyboard (Space and Enter), tab order should follow the visual reading order and be tested, and shortcuts for frequent commands must be discoverable through visible UI, tooltips, automation metadata and help, not only documented.
- Limitations / opposing findings: Written for WinUI/XAML apps; it does not prescribe a submit key for multi-line text or first-run focus; no user measurement.
- Provenance / licence: Paraphrased; nothing copied.
- Design hypothesis: A first-song page whose every step is a Tab-reachable button or a shown key combination, with the combinations printed on the page from the live key map, lets a keyboard-only person finish the journey without discovering hidden keys.
- Alternatives: Keys documented only in the F1 reference; a modal onboarding wizard.
- Test: core.shell_first_run; test_first_run_accessibility (0 pointer events; guide keys bound)
- Decision: MG-539: Ctrl+Enter create in the description, Tab order Create > Listen > Open in Edit > Save song, and a keyboard guide built from the MG-527 key map on the Compose page.
- Informs: MG-539

**S781** W3C Web Accessibility Initiative (living document). *Understanding Success Criterion 2.1.2: No Keyboard Trap (WCAG 2.2)*. W3C WAI, Understanding WCAG 2.2. No DOI; <https://www.w3.org/WAI/WCAG22/Understanding/no-keyboard-trap.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-539 research)).

- Claim (Intent; Benefits): Level A: keyboard focus that can move into a component must be able to move out of it with the keyboard; restricting focus (for example in a modal dialog) is acceptable only when the way out is known, and Escape is the usual exit.
- Limitations / opposing findings: Targets web content; used here as a desktop design target, not a conformance claim.
- Provenance / licence: Paraphrased; nothing copied.
- Design hypothesis: A multi-line description field that keeps Tab for focus movement and uses Ctrl+Enter to submit is never a trap, while Enter still breaks lines.
- Alternatives: Enter submits and Shift+Enter breaks a line; Tab inserts a tab character.
- Test: test_first_run_accessibility (refusalsKeepFocus: Tab and Shift+Tab leave the description; Enter types a line break)
- Decision: MG-539: Tab and Shift+Tab always leave the description; Ctrl+Enter creates.
- Informs: MG-539, MG-541

**S782** W3C Web Accessibility Initiative (living document). *Understanding Success Criterion 1.3.3: Sensory Characteristics (WCAG 2.2)*. W3C WAI, Understanding WCAG 2.2. No DOI; <https://www.w3.org/WAI/WCAG22/Understanding/sensory-characteristics.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-539 research)).

- Claim (Intent): Level A: instructions must not rely only on shape, size, visual location, orientation or sound; a cue given by sound (such as a tone meaning a task is done) needs a text equivalent so people who cannot hear it can still proceed.
- Limitations / opposing findings: Targets web content instructions; a music studio is inherently audio-centred, so the criterion is applied to task feedback, not to the music itself.
- Provenance / licence: Paraphrased; nothing copied.
- Design hypothesis: If every result of the first-song journey (created, failed, cancelled, saved, playback did not start) is stated in text and listening is one option among others, a person without audio output completes the journey.
- Alternatives: Listen as the only next action; a sound when the song is ready.
- Test: core.shell_first_run (playback-unavailable state and text); test_first_run_accessibility (listeningIsOptional)
- Decision: MG-539: Open in Edit and Save song next to Listen; a text state when playback does not start.
- Informs: MG-539

**S783** Microsoft (living document (page dated 2026-08-29)). *Contrast themes - Windows apps*. Microsoft Learn, Windows apps design: accessibility. No DOI; <https://learn.microsoft.com/en-us/windows/apps/design/accessibility/high-contrast-themes>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-540 research)).

- Claim (Introduction; Contrast colors; Best practices; Hard-coded colors): Contrast themes use a small system palette with high contrast (typically 7:1 or more); people choose Aquatic, Desert, Dusk or Night sky and can edit the colours; apps should use system colour pairs instead of hard-coded colours and be tried in all four built-in themes while running.
- Limitations / opposing findings: Written for WinUI/XAML resources; Qt Widgets custom painting does not receive these colours automatically; no user measurement.
- Provenance / licence: Paraphrased; nothing copied.
- Design hypothesis: An owner script that switches each built-in Windows contrast theme while the studio runs exposes surfaces that keep hard-coded colours, which the studio's own High contrast theme must then cover.
- Alternatives: Checking only the studio's own High contrast theme; automated palette checks only.
- Test: governance.accessibility_review (HC1..HC3 present, pending, limitations listed)
- Decision: MG-540: HC2 tries all four built-in contrast themes with the studio running; limitation L5/L6 record that the studio does not follow them by itself.
- Informs: MG-540

**S784** Microsoft (living document). *Change color contrast in Windows*. Microsoft Support, Windows accessibility. No DOI; <https://support.microsoft.com/en-us/windows/change-color-contrast-in-windows-fedc744c-90ac-69df-aed5-c8a90125e696>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-540 research)).

- Claim (Turn contrast themes on or off (Windows 11)): In Windows 11 contrast themes are turned on in Settings > Accessibility > Contrast themes by choosing a theme and Apply (None turns them off); left Alt + left Shift + Print Screen turns the contrast theme on or off.
- Limitations / opposing findings: Describes the user procedure only; no design guidance.
- Provenance / licence: Paraphrased; nothing copied.
- Design hypothesis: Walkthrough steps that name the exact Settings path and key combination let the owner repeat the high-contrast check without guessing.
- Alternatives: Linking to general help only.
- Test: governance.accessibility_review (How to start section references S784)
- Decision: MG-540: How to start names the Settings path and left Alt + left Shift + Print Screen.
- Informs: MG-540

**S785** The Qt Company (living document (Qt 6.12 documentation)). *QEvent Class (Qt 6): QEvent::ShortcutOverride*. Qt documentation, Qt Core. No DOI; <https://doc.qt.io/qt-6/qevent.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-541 research)).

- Claim (enum QEvent::Type, ShortcutOverride): Before a shortcut fires, a ShortcutOverride key event is sent; a receiver that accepts it handles the key itself and the event is delivered as a normal key press to the focus widget, otherwise the shortcut's action runs.
- Limitations / opposing findings: Describes the mechanism only; it does not say which keys a widget should claim.
- Provenance / licence: Paraphrased; nothing copied.
- Design hypothesis: Accepting the Space shortcut override only for an enabled, focused button lets Space press the button while every other focus keeps Space as Play/Pause.
- Alternatives: Moving Play/Pause off Space; per-widget key handlers.
- Test: test_accessibility_gate (every button accepts Space; the window does not; Play/Pause still runs from a non-button)
- Decision: MG-541: application-wide ButtonSpaceGuard installed by the studio window.
- Informs: MG-541
### Round 3 migration safety sources (MG-352)

**S770** SQLite project (living page). *ALTER TABLE*. SQLite documentation (lang_altertable.html). No DOI; <https://www.sqlite.org/lang_altertable.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-352 research); section 8 read.).

- Claim (8. Making Other Kinds Of Table Schema Changes): The documented schema-change procedures begin a transaction before the first change and commit only after the last one, so a structural change is applied as one unit.
- Limitations / opposing findings: The page does not describe failure behaviour part-way; atomicity on failure comes from the transaction itself (S772).
- Provenance / licence: SQLite documentation (public domain) paraphrased; nothing copied.
- Design hypothesis: If a failure is injected before any migration statement, the database stays at the starting version with every row.
- Alternatives: One transaction per migration step (rejected: a failure would leave an intermediate version no build was tested on).
- Test: tests/workspace_qt/test_workspace_migration.cpp (failureAtEveryStatementKeepsOriginal)
- Decision: MG-352: all pending migrations of one open run in one BEGIN IMMEDIATE transaction together with their schema_migrations records.
- Informs: MG-352

### Round 3 portable archive sources (MG-353)

**S771** PKWARE Inc. (2022). *APPNOTE.TXT - .ZIP File Format Specification, version 6.3.10*. PKWARE application note (revised 2022-11-01). No DOI; <https://pkware.cachefly.net/webdocs/casestudies/APPNOTE.TXT>. Accessed 2026-12-01; verification: official page (Two read-only page fetches on 2026-12-01 (MG-353/MG-354 research); sections 4.3 and 4.4 read.).

- Claim (4.3.6 Overall .ZIP file format; 4.3.7 Local file header; 4.3.12 Central directory structure; 4.3.16 End of central directory record; 4.4.2 version made by; 4.4.4 general purpose bit flag (bits 0, 3, 11); 4.4.5 compression method (0 = stored); 4.4.7 CRC-32; 4.4.15 external file attributes; 4.4.17.1 file name): A ZIP file is a sequence of local headers with file data followed by a central directory and an end record; flag bit 0 marks encryption, bit 3 a trailing data descriptor and bit 11 UTF-8 names; method 0 stores data uncompressed; CRC-32 covers the uncompressed data; external attributes depend on the host named in 'version made by' (3 = UNIX); stored names are relative, use forward slashes and carry no drive or device letter and no leading slash.
- Limitations / opposing findings: The specification does not prescribe how readers must treat hostile names, symbolic links or decompression ratios; MidiGenesis restricts itself to a strict subset and refuses everything else.
- Provenance / licence: PKWARE specification paraphrased; nothing copied.
- Design hypothesis: If the writer emits only the subset and the reader cross-checks every local header against the central directory, any archive MidiGenesis wrote reads back bit-exact and malformed containers are refused before extraction.
- Alternatives: Qt's private zip classes (private API); a vendored compression library (new dependency); a custom binary format (no standard tool could list it).
- Test: tests/core_standalone/workspace_archive_check.cpp; tests/workspace_qt/test_workspace_archive.cpp
- Decision: MG-353: .mgarchive is a stored-only ZIP subset (UTF-8 names, no encryption, no data descriptors, no ZIP64) written by own Qt-free code with CRC-32 per entry and SHA-256 per entry in mgarchive.json.
- Informs: MG-353, MG-354

### Round 3 archive import sources (MG-354)

**S772** Microsoft (2024). *Naming Files, Paths, and Namespaces*. Microsoft Learn, Win32 file I/O documentation (page dated 2024-08-28). No DOI; <https://learn.microsoft.com/en-us/windows/win32/fileio/naming-a-file>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-354 research); Naming Conventions and Fully Qualified vs. Relative Paths read.).

- Claim (File and Directory Names > Naming Conventions; Paths > Fully Qualified vs. Relative Paths): Windows names must not contain the reserved characters < > : " / \ | ? * or control characters 1-31; CON, PRN, AUX, NUL, COM1-9 and LPT1-9 (also with an extension, and with superscript digits) are reserved device names; names must not end with a space or a period; '.' and '..' components and drive-relative forms such as C:tmp.txt resolve outside the plain relative path; case sensitivity must not be assumed.
- Limitations / opposing findings: Describes Windows naming; archives may come from other systems, so the importer applies the stricter Windows rules to every entry.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied.
- Design hypothesis: If every entry name passes these rules before extraction, no extracted file can land outside the staging folder or open a device.
- Alternatives: Resolving each path and checking it stays inside the target after canonicalisation (rejected as the only defence: device names and trailing dots are normalised away by the platform).
- Test: tests/core_standalone/workspace_archive_import_check.cpp (name table, path cases)
- Decision: MG-354: archive entry names are refused when they contain reserved or control characters, absolute or drive forms, empty, '.' or '..' components, a trailing dot or space or a device name; duplicates are compared ignoring ASCII case.
- Informs: MG-354

**S773** David Fifield (2019). *A better zip bomb*. 13th USENIX Workshop on Offensive Technologies (WOOT 19). No DOI; <https://www.usenix.org/conference/woot19/presentation/fifield>. Accessed 2026-12-01; verification: abstract (One read-only page fetch of the USENIX presentation page on 2026-12-01 (MG-354 research); abstract read.).

- Claim (Abstract): Overlapping files inside the zip container give a non-recursive zip bomb whose output grows quadratically with its size, over 28 million to one at the format's limits, and more with 64-bit extensions.
- Limitations / opposing findings: Abstract only; the paper's own mitigation discussion was not read. MidiGenesis imports stored entries only, so its defences are refusing overlap, declared ratios and size limits before reading data.
- Provenance / licence: Abstract paraphrased; nothing copied.
- Design hypothesis: If overlap, declared ratio and declared sizes are checked from the directory alone, no bomb is expanded.
- Alternatives: Streaming decompression with an output cap (not needed: compressed entries are refused).
- Test: tests/core_standalone/workspace_archive_import_check.cpp (overlapping entries, bomb ratio, oversize)
- Decision: MG-354: the directory reader refuses overlapping entries, the importer refuses any declared ratio above 1:1 for stored data (100:1 for any method) and enforces per-entry and total size limits before reading data.
- Informs: MG-354

### Round 3 portable transcript sources (MG-355)

**S774** M. Sonmez Turan, E. Barker, W. Burr, L. Chen (NIST) (2010). *Recommendation for Password-Based Key Derivation: Part 1: Storage Applications (NIST SP 800-132)*. NIST Special Publication 800-132. No DOI; <https://csrc.nist.gov/pubs/sp/800/132/final>. Accessed 2026-12-01; verification: abstract (One read-only page fetch of the NIST publication page on 2026-12-01 (MG-355 research); abstract and keywords read.).

- Claim (Abstract; keywords (salt, iteration count)): Master keys can be derived from passwords or passphrases to protect stored data or the keys that protect it; salt and iteration count are the derivation parameters.
- Limitations / opposing findings: Abstract level only; a 2010 recommendation - current work factors and memory-hard functions would need fresh review before any design is approved.
- Provenance / licence: NIST publication page paraphrased; nothing copied.
- Design hypothesis: A passphrase-derived key held only by the musician would make transcripts portable without weakening protection, at the cost of unrecoverable loss if the passphrase is forgotten.
- Alternatives: DPAPI with the machine scope (still machine-bound); a key stored in the archive (no protection); no portable option (current choice).
- Test: none (deferred design recorded in docs/lab/engineering/rounds/round3/research/mg-355-portable-transcripts.md)
- Decision: MG-355: portable transcript encryption is deferred; a future passphrase-based design must derive keys with a salt and work factor, use authenticated encryption, never store the passphrase and get owner approval first.
- Informs: MG-355
**S768** The Qt Company (2026). *QSettings Class (Qt 6)*. Qt 6 documentation, Qt Core module. No DOI; <https://doc.qt.io/qt-6/qsettings.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-406 research); Detailed Description (platform storage, key syntax, groups, fallback mechanism) and value() read.).

- Claim (Detailed Description: Platform-Specific Notes (Windows registry or INI under the user profile); Key Syntax (slash-separated keys, groups as prefixes); Fallback Mechanism (user application, user organisation, system application, system organisation; only the first is written); value(key, defaultValue)): Per-user settings live in one store per organisation and application, keys are slash-separated paths grouped by prefix, a missing key yields the caller's default, and lookups fall back through user and system locations while writes go to the user's application location only.
- Limitations / opposing findings: Describes storage, not migration between application versions; the studio uses an explicit settings file in tests.
- Provenance / licence: Qt documentation paraphrased; nothing copied.
- Design hypothesis: One store with shared keys cannot drift between shells, and absent keys never break startup.
- Alternatives: Copying classic settings into a Studio 2.0 group at first start (two copies drift apart).
- Test: tests/core_standalone/shell_integration_check.cpp (preference table); tests/gui/test_shell_parity.cpp (carry-over both ways)
- Decision: MG-406: both shells read the same per-user keys (key overrides, theme choice, reduced motion, follow playhead, MIDI devices, export assistant, window geometry) instead of copying them; keys written by older builds fall back to defaults; a prefix table classifies every key group as shared or per shell.
- Informs: MG-406

**S769** The Qt Company (2026). *QMainWindow Class (Qt 6)*. Qt 6 documentation, Qt Widgets module. No DOI; <https://doc.qt.io/qt-6/qmainwindow.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-406 research); saveState(), restoreState() and restoreDockWidget() read.).

- Claim (saveState(int version): tool bars and dock widgets identified by objectName; restoreState(state, version): returns false and leaves the window unchanged on a version mismatch; only pass trusted data; restoreDockWidget()): A saved main-window state identifies tool bars and docks by object name and carries a version number; restoring with a different version leaves the window unchanged, and the data should only come from a previous save.
- Limitations / opposing findings: The page does not say what happens to saved docks that no longer exist; the shells' different panel sets are therefore kept apart rather than relying on restore behaviour.
- Provenance / licence: Qt documentation paraphrased; nothing copied.
- Design hypothesis: Separate keys per panel set make switching shells in either direction harmless.
- Alternatives: One shared key (Studio 2.0 would show consolidated classic docks or hide its own).
- Test: tests/gui/test_shell_parity.cpp (arrangement per shell)
- Decision: MG-406: the classic studio keeps its arrangement under window/state and Studio 2.0 under window/studio2/state (in addition to its per-workspace layouts), so switching shells never applies one panel set's arrangement to the other.
- Informs: MG-406

**S840** Microsoft (2026). *HAX Toolkit Guideline 1: Make clear what the system can do*. Microsoft HAX Toolkit, Guidelines for Human-AI Interaction. No DOI; <https://www.microsoft.com/en-us/haxtoolkit/guideline/make-clear-what-the-system-can-do/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-467 research); guideline text and patterns 1A-1E read.).

- Claim (Guideline 1 description; patterns 1A introductory blurb, 1C expose system controls, 1E show a set of system outputs): People should be helped to understand what an AI system can and cannot do, including gaps in the tasks and domains it covers, because unclear expectations lead to frustration or misuse; patterns include an introductory explanation, exposed controls and showing the kinds of outputs the system produces.
- Limitations / opposing findings: General guidance for AI products; it does not prescribe how a multi-role music system should present its roles.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied.
- Design hypothesis: Listing every role contract with what the product actually runs (task kinds, staged coordinator stage, provider use, tool count) and labelling the roles no workflow runs as contract only sets accurate expectations before work starts.
- Alternatives: Show only runnable roles (hides the 20-role contract); show all roles as available (overstates capability).
- Test: tests/core_standalone/agentviz_role_catalog_check.cpp (capability oracle, contract-only roles); tests/gui/test_role_catalog_panel.cpp
- Decision: MG-467: the role catalog shows the 20 contracts with capabilities read from the implementation tables; roles without a task kind or coordinator stage are labelled contract only - not run automatically.
- Informs: MG-467

**S841** Page Laubheimer (Nielsen Norman Group) (2016). *Cards: UI-Component Definition*. Nielsen Norman Group articles. No DOI; <https://www.nngroup.com/articles/cards-component/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-468 research); definition, When Cards Are Useful and Conclusion read.).

- Claim (Definition; Principle of Common Regions; When Cards Are Useful; Conclusion): A card groups a few related pieces of information about one item into a bounded container; cards suit browsing heterogeneous items, but they are harder to scan and compare than lists because their layouts vary, and homogeneous content is usually better as a list or grid.
- Limitations / opposing findings: Web and mobile examples; no study of desktop orchestration panels.
- Provenance / licence: Article paraphrased; nothing copied.
- Design hypothesis: One card per stored task groups assignment, scope, provider, status, budget and last result; a fixed line order on every card and a role filter counter the comparison weakness of cards.
- Alternatives: A wide table with one column per field (many empty cells for tasks without attempts or results).
- Test: tests/core_standalone/agentviz_task_cards_check.cpp (seven fixed lines per card); tests/gui/test_role_task_cards_panel.cpp (role filter)
- Decision: MG-468: task cards are a vertical list with the same seven lines in the same order on every card, filterable by role.
- Informs: MG-468

**S842** Microsoft (2026). *HAX Toolkit Guideline 11: Make clear why the system did what it did*. Microsoft HAX Toolkit, Guidelines for Human-AI Interaction. No DOI; <https://www.microsoft.com/en-us/haxtoolkit/guideline/make-clear-why-the-system-did-what-it-did/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-468 research); guideline text and patterns 11A-11G read.).

- Claim (Guideline 11 description; patterns 11A local explanations, 11C present properties of system outputs): People should be able to understand why an AI system behaved as it did; explanations can be local (one output) or global, should present properties of outputs, and should be used judiciously because they can raise over-reliance and automation bias.
- Limitations / opposing findings: General guidance; it does not address multi-agent music systems or mock providers.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied.
- Design hypothesis: Each card states the recorded properties of its result (how it was produced: offline algorithms, a mock, a provider and model label, or model not recorded) and the last recorded reason, never invented reasoning, so trust follows the record.
- Alternatives: Show the model's free-text reasoning (rejected: not stored, not reliable, may expose prompts).
- Test: tests/core_standalone/agentviz_task_cards_check.cpp (mock labelled, model only from ledger or non-mock candidate)
- Decision: MG-468: the provider line and last-result line state the recorded provenance; mock results are labelled 'mock provider (protocol test, not a real model)' and unrecorded models 'model not recorded'.
- Informs: MG-468, MG-471

**S843** Microsoft (2026). *Guidelines for progress controls (Windows apps)*. Microsoft Learn, Windows apps design guidance (page dated 2026-07-08). No DOI; <https://learn.microsoft.com/en-us/windows/apps/design/controls/progress-controls>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-469 research); Types of progress, Is this the right control? and Progress controls best practices read.).

- Claim (Types of progress; Is this the right control? (ProgressBar, No progress indication necessary); Progress controls best practices): A determinate progress control shows a percentage and is for operations with a known duration or predictable end; when the completion time is unknown an indeterminate control is used, and for background work that does not need constant attention plain text status can be enough; a line of text may still be needed to say what is underway.
- Limitations / opposing findings: Written for WinUI controls and single operations; it does not address a matrix of many tasks of unknown duration.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied.
- Design hypothesis: Agent tasks have no known duration, so a percentage would be invented; each cell shows the stored state word with exact task counts instead.
- Alternatives: A determinate percent bar per cell from done/total tasks (rejected: implies a duration and equal task sizes); an indeterminate animation per cell (rejected: motion without information).
- Test: tests/core_standalone/agentviz_progress_map_check.cpp (no percent or estimate in any cell; exact counts)
- Decision: MG-469: progress map cells show one stored status word with a symbol and exact task counts per status, never a percentage, bar or time estimate.
- Informs: MG-469

**S844** W3C Web Accessibility Initiative (2023). *Understanding Success Criterion 2.5.8: Target Size (Minimum) (WCAG 2.2)*. W3C WAI, Understanding WCAG 2.2. No DOI; <https://www.w3.org/WAI/WCAG22/Understanding/target-size-minimum.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-470 research); In Brief, Intent, Size requirement and Exceptions (Spacing) read.).

- Claim (In Brief; Intent; Size requirement; Exceptions - Spacing): Pointer targets should be at least 24 by 24 CSS pixels, or undersized targets need enough spacing that a 24-pixel circle around each does not touch another target, so that people with limited dexterity do not activate a neighbouring control by mistake.
- Limitations / opposing findings: Web content criterion applied to a desktop canvas by analogy (design target, not a conformance claim); task bars narrower than 24 px at far zoom remain reachable by keyboard.
- Provenance / licence: W3C document paraphrased; nothing copied.
- Design hypothesis: Proposal markers are fixed 24 px targets drawn on top of task bars and hit-tested exactly as drawn, so a marker can be clicked without hitting the bar beneath; every event is also reachable with Left/Right and Enter.
- Alternatives: Markers as thin lines at the region start (hard to hit at any zoom).
- Test: tests/core_standalone/agentviz_timeline_events_check.cpp (marker width >= 24 px, every-pixel hit oracle); tests/gui/test_task_event_strip.cpp (keyboard)
- Decision: MG-470: proposal markers are 24 px wide targets on top of the task bars; hit testing uses the drawn rectangles; Left/Right/Enter reach every event.
- Informs: MG-470

**S845** International Press Telecommunications Council (IPTC) (2025). *IPTC Photo Metadata User Guide: Applying Metadata to AI-generated Images; Guidance for using Digital Source Type*. IPTC Photo Metadata Standard documentation, User Guide. No DOI; <https://www.iptc.org/std/photometadata/documentation/userguide/>. Accessed 2026-12-01; verification: official page (Two read-only page fetches on 2026-12-01 (MG-471 research); the sections Applying Metadata to AI-generated Images and Guidance for using Digital Source Type read.).

- Claim (Applying Metadata to AI-generated Images (AI System Used, AI System Version Used, Creator); Guidance for using Digital Source Type (trainedAlgorithmicMedia, compositeWithTrainedAlgorithmicMedia, algorithmicMedia, digitalCreation, humanEdits)): Media should say how it was made using a controlled vocabulary that separates content created by a trained generative model, content edited with one, purely algorithmic (non-trained) content and human-made content; for AI output, the AI system used and its version are recorded in their own fields, and the creator field is left empty rather than naming a person.
- Limitations / opposing findings: Written for images; applied by analogy to symbolic music; the vocabulary has no term for scripted test doubles or replays, which the product adds explicitly.
- Provenance / licence: IPTC documentation paraphrased; nothing copied.
- Design hypothesis: Authorship badges distinguish the person, a trained model (Claude, Qwen, other local model), and native algorithms, and show the model name and version as recorded; scripted mocks and replays get their own kinds so they are never presented as model output.
- Alternatives: One 'AI' badge for all non-human output (hides the algorithmic/model difference); naming the provider from its endpoint (guesses).
- Test: tests/core_standalone/agentviz_provenance_badges_check.cpp (kinds, model and version split, mock and replay never a model)
- Decision: MG-471: badges use the kinds person, Claude, Qwen, local model, algorithmic, mock, replay, unknown provider and system, with the recorded model label and version; mock and replay badges never carry a model name.
- Informs: MG-471

### Round 3 agent filters sources (MG-477)

**S860** Marti A. Hearst (2009). *Search User Interfaces, Chapter 8: Integrating Navigation with Search*. Cambridge University Press (online edition searchuserinterfaces.com). No DOI; <https://searchuserinterfaces.com/book/sui_ch8_navigation_and_search.html>. Accessed 2026-12-01; verification: full text (One read-only page fetch of the author's online edition on 2026-12-01 (MG-477 research))

- Claim (Section 8.6 Faceted Navigation; 8.6.1 (Flamenco interface)): Faceted navigation describes each item along several independent facets; selections from different facets combine as a conjunction, and query previews (the number of items each facet label would return) let people see the effect of a choice before making it, avoiding the empty result sets typical of parametric search.
- Method: Textbook synthesis of search interface research and usability studies.
- Limitations / opposing findings: Library and web search collections, not task lists; the chapter does not define how several values of one facet combine.
- Provenance / licence: Book text paraphrased; nothing copied.
- Design hypothesis: Facets for role, section, track, status and provider, AND across facets with a count beside every value, let the musician narrow agent work without dead ends and trust that a count is what a choice shows.
- Alternatives: A single free-text search (rejected: no counts, needs exact words); AND within a facet (rejected: a task has one role and one status, so two values would always show nothing).
- Test: tests/core_standalone/agent_filters_check.cpp (brute-force oracle for visible records and every facet count); tests/gui/test_agent_filters_panel.cpp
- Decision: MG-477: OR within a facet, AND across facets; every facet value shows the number of tasks visible if that facet's selection were exactly that value; values with zero matches stay listed.
- Informs: MG-477

**S861** W3C Web Accessibility Initiative (2023 (living document)). *Understanding Success Criterion 4.1.3: Status Messages (WCAG 2.2)*. w3.org. No DOI; <https://www.w3.org/WAI/WCAG22/Understanding/status-messages.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-477 research))

- Claim (Intent; Examples (search results count); modified status text): A short statement about the results of an action, such as how many search results were returned, is a status message when it appears without moving focus; it should be programmatically determinable so assistive technology can announce it, and when such text changes the whole string, not only the number, should be conveyed.
- Method: Normative guidance with explanatory examples (W3C standard documentation).
- Limitations / opposing findings: Written for web content; desktop applications use it as a design target, not as automatic conformance.
- Provenance / licence: W3C document paraphrased; nothing copied.
- Design hypothesis: A single summary sentence 'Showing V of M tasks', updated in place with its whole text as the accessible name, tells keyboard and screen-reader users the effect of each filter change without moving focus.
- Alternatives: Announcing only the number (rejected: ambiguous); a dialog or focus move after each change (rejected: interrupts filtering).
- Test: tests/gui/test_agent_filters_panel.cpp (summary text equals row count; accessible name holds the whole sentence)
- Decision: MG-477: the summary label carries the whole sentence as text and accessible name and is updated after every change without moving focus.
- Informs: MG-477

### Round 3 task queue controls sources (MG-478)

**S862** The Apache Software Foundation (2026 (living documentation, stable)). *DAGs: Control Flow - Trigger Rules and Branching (Apache Airflow documentation)*. airflow.apache.org. No DOI; <https://airflow.apache.org/docs/apache-airflow/stable/core-concepts/dags.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-478 research))

- Claim (Control Flow: Trigger Rules; Branching): By default a task runs only when all its direct upstream tasks succeeded (all_success); skipped tasks propagate through this rule, so downstream tasks of a skipped task are skipped as well, which the documentation warns is rarely what is wanted after a branch.
- Method: Vendor documentation of a workflow scheduler.
- Limitations / opposing findings: Data pipeline scheduling, not music; Airflow offers other trigger rules that MidiGenesis does not have.
- Provenance / licence: Apache documentation paraphrased; nothing copied.
- Design hypothesis: Because every MidiGenesis prerequisite works like all_success, skipping a prerequisite silently strands every task that depends on it; refusing the skip and naming those tasks keeps the plan executable and the consequence visible.
- Alternatives: Cascade the skip to every dependent automatically (rejected: cancels named work without the person choosing it); treat skipped prerequisites as satisfied (rejected: dependents would build on missing music).
- Test: tests/core_standalone/queue_controls_check.cpp (skip preview equals the graph oracle for every task; skip refused while dependents are unfinished)
- Decision: MG-478: a task can be skipped only when no unfinished task depends on it directly or indirectly; otherwise the skip is refused and every unfinished dependent is named.
- Informs: MG-478

**S863** GitHub, Inc. (2026 (living documentation)). *Using jobs in a workflow: Defining prerequisite jobs (GitHub Docs)*. docs.github.com. No DOI; <https://docs.github.com/en/actions/writing-workflows/choosing-what-your-workflow-does/using-jobs-in-a-workflow>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-478 research))

- Claim (Defining prerequisite jobs): When a job that another job needs fails or is skipped, the dependent job is skipped too unless its condition says otherwise, and in a chain the effect reaches every job downstream; jobs without such links can run in any order.
- Method: Vendor documentation of a CI workflow engine.
- Limitations / opposing findings: Software automation, not music; describes one platform's conventions.
- Provenance / licence: GitHub documentation paraphrased; nothing copied.
- Design hypothesis: Only tasks with no dependency path between them may change order; a move that would put a task before one it needs is refused, so the queue always stays in dependency order.
- Alternatives: Free drag-and-drop of any task (rejected: could put a task before its prerequisites); reorder by changing dependencies (rejected: plan editing is MG-452).
- Test: tests/core_standalone/queue_controls_check.cpp (moves past dependent tasks refused; stored order reopened in dependency order)
- Decision: MG-478: move earlier or later swaps a pending task with the nearest pending task in that direction only when no task passed over depends on it or is depended on by it.
- Informs: MG-478

### Round 3 per-role configuration source (MG-479)

**S864** Jakob Nielsen, Nielsen Norman Group (2005). *The Power of Defaults*. nngroup.com. No DOI; <https://www.nngroup.com/articles/the-power-of-defaults/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-479 research))

- Claim (The Top Hit's Attraction; Default Values Beyond Search): Users tend to keep default settings and rarely customize, so the default experience must be optimized and defaults chosen for usefulness; defaults steer behaviour, poor defaults increase errors, and defaults used to push choices must be used with restraint or they damage credibility.
- Method: Expert article drawing on an eyetracking/search study and usability practice.
- Limitations / opposing findings: Web and search interfaces from 2005; not about AI providers or music software.
- Provenance / licence: Article paraphrased; nothing copied.
- Design hypothesis: Because people rely on defaults, changing one role's provider in one song must never silently change the default provider, other roles or existing tasks; the change and what stays the same are stated before saving.
- Alternatives: Writing the per-user routing default when a role is configured (rejected: changes every song); applying the new provider to every task immediately (rejected: surprise reassignment).
- Test: tests/core_standalone/role_configuration_check.cpp (routing JSON, other roles and tasks identical after saving); tests/gui/test_role_config_panel.cpp
- Decision: MG-479: role settings are per song and per role, versioned, with a preview stating that the default, other roles and existing tasks are unchanged; tasks change only through an explicit apply.
- Informs: MG-479

### Round 3 reviewer dashboard source (MG-480)

**S866** Martin Fowler (2012). *TestCoverage*. martinfowler.com (bliki). No DOI; <https://martinfowler.com/bliki/TestCoverage.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-480 research))

- Claim (whole article (coverage as a target number vs. a tool for finding untested code)): Coverage analysis is useful for finding parts that were not examined, but it is of little use as a numeric statement of how good something is: a coverage target invites meeting the number, high numbers can come from weak checks, and whether checking is sufficient cannot be answered by the number.
- Method: Practitioner essay.
- Limitations / opposing findings: About software tests, not musical review; an opinion piece rather than a study.
- Provenance / licence: Essay paraphrased; nothing copied.
- Design hypothesis: A reviewer dashboard that shows which sections were reviewed at the current version and the measured findings themselves helps the musician find what was not examined without implying a quality level.
- Alternatives: A single song-quality percentage (rejected: implies taste certainty and invites optimizing the number); hiding coverage gaps (rejected).
- Test: tests/core_standalone/reviewer_dashboard_check.cpp (counts equal listed ids; wording scan for score and taste words)
- Decision: MG-480: coverage per section and measured findings with their lists; no score, grade or percentage of quality.
- Informs: MG-480

### Round 3 visualization integration source (MG-481)

**S867** The Qt Company (2026 (living documentation, Qt 6)). *Qt Test Overview (Qt 6 documentation)*. doc.qt.io. No DOI; <https://doc.qt.io/qt-6/qtest-overview.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-481 research))

- Claim (GUI Testing; Keyboard and Mouse Simulation; Offscreen Testing; Data-Driven Testing): Qt Test provides basic GUI testing through keyboard and mouse simulation, can run widget tests without showing anything on screen through the offscreen platform plugin (noted as fully supported only on X11), and supports data-driven test functions.
- Method: Vendor documentation of a test framework.
- Limitations / opposing findings: Automation only: it exercises widgets, not people; offscreen support is documented as complete only on X11 although the project runs its Windows GUI tests offscreen.
- Provenance / licence: Qt documentation paraphrased; nothing copied.
- Design hypothesis: Building every merged agent view offscreen over a reopened on-disk workspace and reading their text shows whether the views map the durable records, without claiming anything about usability.
- Alternatives: Screenshot comparison (rejected: brittle and says nothing about the records); a human walkthrough (out of scope: owner-only and not automated).
- Test: tests/gui/test_visualization_integration.cpp; tests/core_standalone/visualization_integration_check.cpp
- Decision: MG-481: the integration gate builds the merged views offscreen over a reopened SQLite workspace file and compares them with durable records; the core check repeats the mapping on the memory store.
- Informs: MG-481

## Feature-to-evidence map (MG-137..MG-301)

| Feature | Sources or rationale |
|---|---|
| MG-137 | No external source needed: baseline reconciliation is an internal evidence audit of the round-1 ledger; evidence is the repository history (MG-137 checker). |
| MG-138 | No external source needed: scope migration removing specialized neural model work follows the owner's product decision in autocreator.md section 1, not external literature. |
| MG-139 | S078, S083, S084 |
| MG-140 | No external source needed: this feature is the research register itself; its evidence is sources.json and scripts/research_check.py. |
| MG-141 | S032, S033, S041 |
| MG-142 | S079, S082 |
| MG-143 | S065, S066, S075, S079 |
| MG-144 | S072, S076, S080, S081, S083, S084 |
| MG-145 | S033, S034, S035, S037, S087 |
| MG-146 | No external source needed: roadmap gate audit reconciles internal ledger, specs and evidence only. |
| MG-147 | No external source needed: the MGL design contract is an original project language defined by autocreator.md section 2; no external grammar is adopted. |
| MG-148 | No external source needed: lexical grammar of the original MGL syntax; standard compiler engineering, no specific external source required. |
| MG-149 | No external source needed: parser and AST for the original MGL; standard recursive-descent engineering verified by project fixtures. |
| MG-150 | No external source needed: semantic validation of MGL against the project's own registry and lock model. |
| MG-151 | S085 |
| MG-152 | S008, S015, S018 |
| MG-153 | S017, S062 |
| MG-154 | S060 |
| MG-155 | S085 |
| MG-156 | No external source needed: canonical formatter for the project's own syntax. |
| MG-157 | S079, S085 |
| MG-158 | S079, S085 |
| MG-159 | No external source needed: MGL patches reuse the project's transactional revision and lock semantics. |
| MG-160 | No external source needed: preview/dry run is an internal compilation mode of existing engines. |
| MG-161 | No external source needed: MGL CLI extends the existing headless CLI. |
| MG-162 | No external source needed: studio editor is internal Qt UI over existing models. |
| MG-163 | S068 |
| MG-164 | No external source needed: MGL coverage measures the project's own registry coverage. |
| MG-165 | S046 |
| MG-166 | No external source needed: MGL robustness is fuzzing/negative testing of the project's own parser. |
| MG-167 | S065, S066, S078 |
| MG-168 | S065, S066, S067, S068, S069, S070, S071 |
| MG-169 | S066, S080, S081, S084 |
| MG-170 | S076, S078, S083, S084 |
| MG-171 | S072, S083 |
| MG-172 | S073, S074, S080 |
| MG-173 | S065, S067, S068, S072 |
| MG-174 | S065, S068, S069 |
| MG-175 | S070 |
| MG-176 | S071, S074 |
| MG-177 | S067, S070, S071 |
| MG-178 | S078 |
| MG-179 | S068, S072, S073 |
| MG-180 | S066, S071, S081 |
| MG-181 | S066, S067, S078 |
| MG-182 | S075, S077 |
| MG-183 | S044, S069, S075 |
| MG-184 | S075, S076, S077 |
| MG-185 | S075, S076 |
| MG-186 | S075 |
| MG-187 | S021, S043, S044, S045, S051, S053, S054 |
| MG-188 | S008, S014 |
| MG-189 | S004, S005 |
| MG-190 | S019, S021 |
| MG-191 | S060 |
| MG-192 | S030, S032, S033 |
| MG-193 | S049, S050 |
| MG-194 | S075 |
| MG-195 | S079, S085 |
| MG-196 | S075, S076 |
| MG-197 | S075 |
| MG-198 | S075, S076, S124, S125 |
| MG-199 | S069, S075, S077 |
| MG-200 | S075 |
| MG-201 | S075, S124, S125 |
| MG-202 | No external source needed: composition state is an internal immutable data model over the existing canonical score. |
| MG-203 | S043, S044 |
| MG-204 | S001, S006, S016, S018 |
| MG-205 | S003, S004, S005, S006 |
| MG-206 | S008, S014 |
| MG-207 | S019, S020, S023 |
| MG-208 | S002, S025 |
| MG-209 | S021, S086 |
| MG-210 | S001, S002 |
| MG-211 | S060, S061 |
| MG-212 | S026, S027 |
| MG-213 | S009, S060 |
| MG-214 | S017, S028, S062 |
| MG-215 | S018, S020 |
| MG-216 | S001, S002, S003, S004, S006, S007, S009, S010, S018, S020, S023, S035, S036 |
| MG-217 | No external source needed: revision specialist proposes typed transactional patches defined by the project (MG-159/MG-194). |
| MG-218 | S069 |
| MG-219 | S036, S063 |
| MG-220 | S071, S074 |
| MG-221 | No external source needed: composer session UI is internal Qt presentation of session state. |
| MG-222 | S045, S046, S047, S048 |
| MG-223 | S062 |
| MG-224 | S003, S004, S017 |
| MG-225 | S003, S004, S005, S006, S018 |
| MG-226 | S002, S014, S048 |
| MG-227 | S007, S008, S014, S017 |
| MG-228 | S007, S008, S011, S012, S015, S016 |
| MG-229 | S001, S002 |
| MG-230 | S001 |
| MG-231 | S019, S021 |
| MG-232 | S020, S021, S025 |
| MG-233 | S021, S086 |
| MG-234 | S002, S025 |
| MG-235 | S060, S061 |
| MG-236 | S021, S058 |
| MG-237 | S021, S058, S064 |
| MG-238 | S052, S055, S056, S057, S088, S089, S090, S091, S092, S093, S094 |
| MG-239 | S054, S056, S057, S095, S096, S097, S098, S099, S100 |
| MG-240 | S053, S101, S102, S103, S104, S105 |
| MG-241 | S045, S046, S052, S055, S106, S107, S108, S109 |
| MG-242 | S055, S057, S112, S113 |
| MG-243 | S021, S058, S059 |
| MG-244 | S009, S011, S017, S053, S058, S059, S062 |
| MG-245 | S003, S007, S009, S010, S011, S062 |
| MG-246 | S048, S060, S061 |
| MG-247 | S060, S061 |
| MG-248 | S026, S027 |
| MG-249 | S060 |
| MG-250 | S018, S020 |
| MG-251 | S017, S060 |
| MG-252 | S043, S044, S051, S064 |
| MG-253 | S032, S063 |
| MG-254 | S043, S044 |
| MG-255 | S043, S044, S051, S054, S063 |
| MG-256 | No external source needed: generator UX exposes the project's registry in GUI/CLI. |
| MG-257 | S030, S031 |
| MG-258 | S006, S012, S013, S015, S016, S018, S030, S031 |
| MG-259 | S004, S005, S006, S031 |
| MG-260 | S008, S010, S012, S013, S015, S016 |
| MG-261 | S001, S002, S014, S016 |
| MG-262 | S007, S008, S009, S010, S011, S012, S013 |
| MG-263 | S019, S022, S023, S030, S031 |
| MG-264 | S024, S025 |
| MG-265 | S030, S031, S061 |
| MG-266 | S011, S013, S017, S028, S029 |
| MG-267 | S011, S017 |
| MG-268 | S026, S027 |
| MG-269 | S028, S029, S037, S038 |
| MG-270 | S046 |
| MG-271 | S068 |
| MG-272 | S023 |
| MG-273 | S020, S022, S042, S110 |
| MG-274 | S020, S039, S111 |
| MG-275 | S019, S022, S029, S030, S031, S032 |
| MG-276 | S010, S028, S032 |
| MG-277 | S049, S050 |
| MG-278 | S049, S050 |
| MG-279 | S050, S063 |
| MG-280 | S011, S047, S048 |
| MG-281 | S049, S062, S063 |
| MG-282 | S049, S050 |
| MG-283 | S036, S039 |
| MG-284 | S024, S034, S037, S038, S040, S041 |
| MG-285 | S024, S025, S034, S035, S039, S040, S041, S087, S114, S115, S116 |
| MG-286 | S032, S039, S041, S114, S115, S116 |
| MG-287 | S022, S033, S036, S040, S042, S087, S115, S117, S118, S119 |
| MG-288 | No external source needed: musical regression library is built from the project's own original fixtures. |
| MG-289 | No external source needed: performance profiling measures the project's own binaries on the owner's host. |
| MG-290 | S033, S063, S120 |
| MG-291 | S033, S041, S042 |
| MG-292 | S072, S074 |
| MG-293 | No external source needed: composer workbench is internal UI integration of existing features. |
| MG-294 | S037, S038, S086 |
| MG-295 | S079, S085, S086, S150, S151, S152 |
| MG-296 | S122, S123 |
| MG-297 | No external source needed: offline release regression reruns the project's own test suites. |
| MG-298 | S066, S069, S071, S076, S078, S083, S084 |
| MG-299 | S045, S064, S073, S075, S079, S082, S170, S171, S172, S200, S201 |
| MG-300 | No external source needed: documentation and samples are original project material (no copied songs). |
| MG-317 | S360, S361, S362, S363, S364, S365, S366, S368, S374, S375, S376 |
| MG-318 | S367 |
| MG-319 | S360, S361, S362, S369, S377 |
| MG-320 | S370, S371 |
| MG-321 | S369, S371, S372, S373 |
| MG-301 | No external source needed: final reconciliation audits the ledger and evidence. |

### Round 3 orchestration result sources (MG-362..MG-366)

**S630** OWASP Cheat Sheet Series (2026 (living document)). *Input Validation Cheat Sheet*. OWASP Cheat Sheet Series (cheatsheetseries.owasp.org). No DOI; <https://cheatsheetseries.owasp.org/cheatsheets/Input_Validation_Cheat_Sheet.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-362 research))

- Claim (Input Validation Strategies (syntactic and semantic validation; Allowlist vs Denylist); Parse Safely, Then Validate; Common Pitfalls): Validation should cover both syntax (expected type and format) and semantics (whether the value makes sense for the operation, e.g. an end after a start); allowlists that define what is accepted are preferred over denylists; size and parser-depth limits apply before parsing and values are validated before business processing or storage; data from internal sources is validated when it crosses a trust boundary.
- Method: Practitioner security guidance (community-maintained cheat sheet).
- Limitations / opposing findings: Web-application oriented; it does not address model output or musical semantics specifically, and it is a living document whose wording may change.
- Provenance / licence: OWASP content (CC BY-SA) paraphrased; nothing copied.
- Design hypothesis: Treating each role result and each tool call/result as untrusted input crossing a trust boundary, validated by bounded parsing, then a closed schema (allowlist of fields), then musical semantics (ranges, existing ids, scope, locks), prevents invalid or out-of-scope music from reaching a candidate.
- Alternatives: Denylist screening only (rejected: the guidance prefers allowlists); semantic checks only in the approval UI (rejected: too late, candidates would already exist).
- Test: tests/unit/test_result_ingestion.cpp invalidOutputIsQuarantined (30 fixtures), tests/core_standalone/result_ingestion_check.cpp.
- Decision: MG-362: ingestion layers are isolation (size, encoding, injection, offered tools), closed-schema validation, then semantic checks in code; any failure quarantines the whole result with codes and paths only.
- Informs: MG-362

**S631** Anthropic (2026 (living document)). *Handle tool calls (tool_result blocks and is_error)*. Claude Platform documentation (platform.claude.com). No DOI; <https://platform.claude.com/docs/en/agents-and-tools/tool-use/handle-tool-calls>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-362 research))

- Claim (Handling results from client tools (tool_use fields, steps 1-5, tool_result fields, formatting requirements, warning on untrusted content); Handling errors with is_error): A client tool_use block carries an id, a name and an input that conforms to the tool's input schema; the caller answers every tool_use block with one tool_result naming its tool_use_id, results first in the next user turn, optionally with is_error for failed or invalid calls, and should bound retries; tool results often carry content from outside the caller's control and should be treated as untrusted because of indirect prompt injection.
- Method: Vendor API documentation (living document).
- Limitations / opposing findings: Describes the Claude Messages API; local OpenAI-compatible servers use a different wire format (mapped by MG-174), and the page gives no guarantee about model behaviour.
- Provenance / licence: Anthropic documentation paraphrased; nothing copied.
- Design hypothesis: Re-checking every recorded tool call (offered name, schema, bounds) and every tool result (one answer per earlier call id, bounds, encoding, injection markers) at ingestion makes tool use subject to the same trust boundary as a final answer.
- Alternatives: Trusting the tool loop's in-flight checks alone (rejected: ingestion must be independent of the loop that produced the transcript).
- Test: tests/unit/test_result_ingestion.cpp toolRunStagesOnlyValidCandidates; tests/unit/test_mcp_role_ingestion.cpp.
- Decision: MG-362: ingestToolRun applies response isolation to every tool call with the offered tools as allowlist and to every tool result, requires each result to answer exactly one earlier call, and quarantines the whole run on any issue.
- Informs: MG-362

**S633** Free Software Foundation (GNU make maintainers) (2026 (living manual)). *GNU make manual, 2.3 How make Processes a Makefile*. GNU make manual (gnu.org). No DOI; <https://www.gnu.org/software/make/manual/html_node/How-Make-Works.html>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-364 research))

- Claim (Section 2.3 How make Processes a Makefile): make remakes a target when it does not exist or when one of its prerequisites (for an object file, its source or an included header) is newer than the target; rules that the goal does not depend on are not processed unless requested explicitly.
- Method: Official tool documentation (behaviour description).
- Limitations / opposing findings: Describes file timestamps in a build tool, not musical dependencies; make has no notion of partially overlapping regions or of labelling instead of rebuilding.
- Provenance / licence: GNU manual (GFDL) paraphrased; nothing copied.
- Design hypothesis: Declaring each task's upstream inputs (harmony bars, motifs, locks, notes, constraints, plan) and marking stale only the tasks whose declared inputs changed keeps unrelated work intact, as a build only remakes targets whose prerequisites changed.
- Alternatives: Invalidate every pending task on any change (rejected: discards unrelated work); hashing every input of every task (deferred: less explainable than declared reads).
- Test: tests/unit/test_dependency_invalidation.cpp changeMatrix (exact stale/retained pattern per change kind).
- Decision: MG-364: tasks and candidates are stale exactly when an upstream change intersects their declared read set; unaffected work is retained untouched and stale work gets an append-only label naming the dependency and bars or ids.
- Informs: MG-364

**S634** Git project (git-scm.com) (2026 (living documentation)). *git-rebase documentation (DESCRIPTION)*. Git reference manual, git-scm.com. No DOI; <https://git-scm.com/docs/git-rebase>. Accessed 2026-11-30; verification: official page (One read-only page fetch on 2026-11-30 (MG-365 research))

- Claim (DESCRIPTION section): git rebase replays a branch's commits, one by one and in order, on top of a new starting point and then moves the branch to the result; when a commit conflicts, the rebase stops at that commit and leaves the resolution to the user, who can resolve and continue, skip the commit or abort and return to the original state.
- Method: Official tool documentation (behaviour description).
- Limitations / opposing findings: Describes text-file version control with line-based conflicts; musical changes here are replayed as note patches by stable ids, conflicts are determined by footprints and declared reads rather than text overlap, and nothing is ever auto-merged.
- Provenance / licence: Git documentation (GPL-2.0) paraphrased; nothing copied.
- Design hypothesis: Replaying an agent proposal onto the person's newer version when nothing collides, and stopping with every reason when something does, preserves the person's manual changes without discarding disjoint agent work.
- Alternatives: Discard every proposal prepared on an older version (rejected: loses disjoint work); automatic three-way merge of conflicting notes (rejected: forbidden by autocreator section 5).
- Test: tests/unit/test_conflict_resolution.cpp disjointCandidateIsRebasedAndApprovable, conflictsAreStagedForReview; tests/unit/test_edit_sync.cpp.
- Decision: MG-365/MG-366: candidates are rebased (same patch by stable ids, every ingestion check rerun, stored as a new candidate on the current version) when no write, id, read, lock, constraint, plan or track conflict exists; otherwise staged for review with all reasons; after every manual gesture the pending candidates are re-evaluated this way.
- Informs: MG-365, MG-366

**S740** Anthropic (2026 (living documentation)). *Claude API errors (HTTP errors; Retries)*. Claude Platform documentation (platform.claude.com). No DOI; <https://platform.claude.com/docs/en/api/errors>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-372 research))

- Claim (HTTP errors; Retries): The API lists 400 (also used when a self-set spend limit is reached), 401, 402 billing, 403, 404, 413, 429 rate limit (a tier spend-cap 429 has no retry-after and keeps failing until access resumes), 500 api_error (retry only when x-should-retry is not false), 504 timeout_error and 529 overloaded; the official SDK retries connection errors, timeouts, 408, 409, 429 and >= 500 up to two times by default, following retry-after or 0.5-8 s exponential backoff, and does not retry an error inside a stream.
- Method: Official API reference (behaviour description).
- Limitations / opposing findings: Describes Anthropic's service and SDK defaults at the access date; billing of failed or timed-out requests is not stated, so MidiGenesis treats anything possibly sent as possibly billed. Local OpenAI-compatible servers may differ.
- Provenance / licence: Anthropic documentation paraphrased; nothing copied.
- Design hypothesis: Keeping the SDK's bound of three attempts for clearly transient server errors while pausing 429/spend/529 and asking the person about timeouts avoids hidden duplicate charges and limit evasion without losing resilience to brief server faults.
- Alternatives: Adopt the SDK default retry set including 429 and timeouts (rejected: repeats possibly billed or limit-bound requests without consent); never retry anything (rejected: brief 5xx faults would need manual work every time).
- Test: tests/core_standalone/retry_policy_check.cpp classification matrix; tests/core_standalone/retry_policy_scenario.h (503/500/429/529/spend/timeout runs).
- Decision: MG-372: 500/502/503 (unless x-should-retry false) and 408 are transient with at most three attempts per chain; 429, spend limits and 529 pause (MG-493); client timeouts, 504 and cut streams are ambiguous and need the person's explicit retry.
- Informs: MG-372

**S741** R. Fielding, M. Nottingham, J. Reschke (IETF) (2022). *RFC 9110 HTTP Semantics, section 9.2.2 Idempotent Methods*. IETF RFC 9110 (Internet Standard; DOI 10.17487/RFC9110 is registered under S084). No DOI; <https://www.rfc-editor.org/rfc/rfc9110.html#name-idempotent-methods>. Accessed 2026-12-01; verification: official page (Read-only page fetch of the RFC text on 2026-12-01 (MG-372 research))

- Claim (Section 9.2.2 Idempotent Methods): A client should not automatically retry a request with a non-idempotent method unless it knows the request semantics are actually idempotent or can detect that the original request was never applied; proxies must not automatically retry non-idempotent requests, and a client should not automatically retry a failed automatic retry.
- Method: Standards-track specification.
- Limitations / opposing findings: Protocol-level guidance; a provider's billing and processing of a POST after a timeout is not defined by HTTP.
- Provenance / licence: IETF Trust text paraphrased; nothing copied.
- Design hypothesis: A model request is a non-idempotent POST that may have been processed; treating every outcome that is not provably unsent or explicitly refused by the server as ambiguous prevents duplicate charges.
- Alternatives: Treat timeouts as safe to retry (rejected: the original may have been applied and billed).
- Test: tests/core_standalone/retry_policy_scenario.h: a timeout after the dispatch mark sends once and creates a pending decision; a billable retry needs an acknowledgement.
- Decision: MG-372: only failures proven unsent (host name lookup failed) or explicitly unprocessed by the server (408, 5xx answers) are retried automatically; everything else after dispatch goes to the person.
- Informs: MG-372

**S742** Marc Brooker (Amazon Web Services) (2019). *Timeouts, retries, and backoff with jitter (Amazon Builders' Library)*. Amazon Builders' Library (builder.aws.com). No DOI; <https://builder.aws.com/content/3EumjoZascWd1oZiEgL8ORlv3qE/timeouts-retries-and-backoff-with-jitter>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-372 research); the old aws.amazon.com URL redirects here)

- Claim (Retries and backoff; Jitter (sections on retry amplification and idempotency)): Retries are selfish: under overload they add load and delay recovery; when every layer of a stack retries, attempts multiply (five layers with three tries each can multiply load 243 times), so retrying at a single point and capping attempts is recommended; APIs with side effects are only safe to retry when idempotent.
- Method: Practitioner engineering article from a large-scale service operator.
- Limitations / opposing findings: Server-side distributed-systems context; the 243x figure is an illustration, not a measurement of MidiGenesis.
- Provenance / licence: Article paraphrased; nothing copied.
- Design hypothesis: Retrying only at the durable policy layer, with a per-chain cap and the shared budget, keeps the number of requests visible and bounded.
- Alternatives: Token bucket or circuit breaker per provider (deferred: the per-chain cap plus budget already bound spend).
- Test: tests/core_standalone/retry_policy_scenario.h: persistent 500 makes exactly three sends; explicit retries stop at the hard maximum of six.
- Decision: MG-372: one retry point (the durable policy), automatic maximum three attempts, hard maximum six, every attempt reserved and recorded before sending.
- Informs: MG-372

**S743** SQLite Consortium / D. Richard Hipp (sqlite.org) (2026 (living documentation)). *File Locking And Concurrency In SQLite Version 3*. sqlite.org. No DOI; <https://www.sqlite.org/lockingv3.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-373 research))

- Claim (Sections 3.0 Locking and 5.0 Writing to a database file): Only one connection can hold the RESERVED lock (the intent to write) at a time while readers continue; before changes reach the file the writer needs the PENDING and then the EXCLUSIVE lock, which excludes every other lock until commit; a second writer gets SQLITE_BUSY.
- Method: Official engine documentation (behaviour description).
- Limitations / opposing findings: Describes the rollback-journal mode; WAL mode locking is documented separately (readers and one writer proceed concurrently, still one writer at a time). Says nothing about application-level ordering.
- Provenance / licence: SQLite documentation (public domain) paraphrased; nothing copied.
- Design hypothesis: Letting workers only compute and recording every result from one writer after they joined, in plan order, avoids writer contention and makes the stored order independent of thread scheduling.
- Alternatives: Each worker commits its own candidate (rejected: busy contention and an order that depends on timing).
- Test: tests/core_standalone/parallel_roles_check.cpp checkMergeAndDeterminism (30 runs over 1/2/8 workers, equal digests, plan-order reports).
- Decision: MG-373: parallel workers never write; the calling thread is the single writer that stores candidates and the merged draft in plan order after join.
- Informs: MG-373

**S744** Martin Fowler (2005). *Event Sourcing*. martinfowler.com (Further Enterprise Application Architecture development). No DOI; <https://martinfowler.com/eaaDev/EventSourcing.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-374 research))

- Claim (How it Works; External Updates; External Queries): Event sourcing captures every change to application state as an event stored in sequence, so the state can be rebuilt by replaying the events (complete rebuild, temporal query, replay); replay must not resend messages to external systems, and answers of external queries must be recorded because they may differ on replay.
- Method: Practitioner pattern description.
- Limitations / opposing findings: A pattern essay, not a measured study; MidiGenesis applies it to one loop's records, not to the whole workspace.
- Provenance / licence: Essay paraphrased; nothing copied.
- Design hypothesis: Persisting every evaluated critique round with its exact transaction and replaying the kept transactions on the base lets an interrupted loop continue exactly where it stopped, without re-running provider work or storing a candidate twice.
- Alternatives: Keep the loop in memory and save only the final proposal (rejected: a crash loses the rounds); store full snapshots per round only (rejected: no verified replay of what changed).
- Test: tests/core_standalone/durable_critique_check.cpp checkInterruptedEqualsUninterrupted and checkNoDuplicateAfterCrash.
- Decision: MG-374: critique.round / critique.stopped events with the MG-202 transaction as a patch blob; resume replays kept transactions (verified against the recorded revision) and continues at the first round without a record.
- Informs: MG-374

**S745** Anthropic (engineering blog) (2025). *Writing effective tools for agents - with agents*. anthropic.com engineering. No DOI; <https://www.anthropic.com/engineering/writing-tools-for-agents>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-375 research))

- Claim (How to write tools: Running an evaluation; Principles: Choosing the right tools for agents; Optimizing tool responses for token efficiency): Tools should be evaluated programmatically on realistic multi-step tasks with verifiable outcomes, tracking accuracy, runtime, number of tool calls, token consumption and tool errors; too many or overlapping tools can distract agents, so fewer consolidated tools and token-efficient responses are recommended.
- Method: Practitioner guidance from a model provider (engineering article).
- Limitations / opposing findings: Vendor guidance without published experimental data for music tasks; MidiGenesis measures only scripted mocks here, so no claim about real model accuracy follows.
- Provenance / licence: Article paraphrased; nothing copied.
- Design hypothesis: A harness that runs the same full-song study as plan-only and curated tool-use variants and reports symbolic metrics, repair turns, calls, tool calls, tokens and cost makes the benefit of tool use measurable before it is assumed.
- Alternatives: Enable tools by default (rejected: unmeasured token cost and selection risk); offer the full registry (rejected: owner amendment caps a role at 20 curated tools).
- Test: tests/core_standalone/full_song_check.cpp checkMockVariants (plan-only vs tool-use comparison).
- Decision: MG-375: offer only the three read-only evaluation tools in the tool-use variant and compare it with plan-only on the same study; with mocks the comparison validates the harness only; a real run awaits an approved budget.
- Informs: MG-375

### Round 3 resume/retry routing sources (MG-494)

**S790** Berk Atil, Sarp Aykent, Alexa Chittams, Lisheng Fu, Rebecca J. Passonneau, Evan Radcliffe, Guru Rajan Rajagopal, Adam Sloan, Tomasz Tudrej, Ferhan Ture, Zhe Wu, Lixinyu Xu, Breck Baldwin (2024 (v5 2025)). *Non-Determinism of "Deterministic" LLM Settings*. arXiv preprint 2408.04667. No DOI; <https://arxiv.org/abs/2408.04667>. Accessed 2026-12-01; verification: abstract (One read-only fetch of the arXiv abstract page on 2026-12-01 (MG-494 research))

- Claim (Abstract): Across five LLMs, eight tasks and ten runs with settings configured to be deterministic, outputs for identical inputs varied; accuracy differed by up to 15 % between runs and the gap between best and worst possible performance reached up to 70 %; no model gave repeatable accuracy on all tasks, let alone identical output strings.
- Method: Empirical measurement study (preprint; repeated runs, agreement metrics TARr@N and TARa@N).
- Limitations / opposing findings: Preprint; general NLP tasks, not symbolic music; models and serving stacks of 2024; the abstract was read, not the full paper.
- Provenance / licence: Abstract paraphrased; nothing copied.
- Design hypothesis: A model turn that is sent again after its answer was lost yields a new answer that may differ; resume must reuse saved answers and label a re-sent one instead of assuming reproducibility.
- Alternatives: Treat a deterministic setting as reproducible and re-ask silently (rejected: answers differ and the call is paid twice).
- Test: tests/core_standalone/resume_routing_scenario.h toolLoopMatrix (resentAfterUnknown only after the person's retry; saved answers replayed with zero calls).
- Decision: MG-494: saved answers are the only authority on resume; a re-sent turn is recorded with resent_after_unknown/new_answer and reported as possibly different.
- Informs: MG-494

**S791** Stripe (2026 (living documentation)). *Idempotent requests (Stripe API reference)*. docs.stripe.com. No DOI; <https://docs.stripe.com/api/idempotent_requests>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-494 research))

- Claim (Idempotent requests): A client-generated idempotency key lets the server recognise a retried request: for API v1 the status and body of the first request with a key are saved once execution begins and returned for retries with the same key (including 500 errors); parameters are compared and a mismatch is an error; keys may be pruned after 24 hours, after which a reused key creates a new request.
- Method: Official API reference of a payment provider (behaviour description).
- Limitations / opposing findings: Describes Stripe's service, not model providers; shown here as the mechanism a safe automatic retry requires, which the Messages API reference (S740) does not offer.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Without a server-side idempotency key, only the client's durable record (journal, loop records) can prevent paying twice; an unknown outcome must therefore go to the person.
- Alternatives: Client-side digest de-duplication (rejected: the client cannot know whether the provider processed the request).
- Test: tests/core_standalone/resume_routing_scenario.h toolLoopMatrix (decision needed, refused without acknowledgement) and linkedCharge.
- Decision: MG-494: no automatic re-send of an unknown request or loop turn; a person's acknowledged retry is recorded.
- Informs: MG-494, MG-478

**S792** Temporal Technologies (2026 (living documentation)). *Events and Event History (Temporal documentation)*. docs.temporal.io. No DOI; <https://docs.temporal.io/workflow-execution/event>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-494 research))

- Claim (What is an Event History?; Activity Events; What is a Side Effect?): The event history is an append-only, durably persisted log that lets a workflow recover after a crash and keep making progress; activity outcomes are written to the history, and a recorded side effect is not executed again on replay - the recorded result is returned instead (a side effect that can fail might run more than once, so fallible work belongs in an activity).
- Method: Official product documentation of a durable-execution engine.
- Limitations / opposing findings: Server-orchestrated workflows with deterministic workflow code; the page does not state at-least-once semantics or idempotency explicitly. MidiGenesis applies only the record-then-replay idea.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Recording every model answer and tool result before the loop proceeds, and replaying recorded results on resume, continues an interrupted tool loop from its last durable step without repeating paid calls or state-changing tools.
- Alternatives: Restart the loop from the beginning (rejected: pays every turn again); checkpoint once per loop (rejected: loses every step since the checkpoint).
- Test: tests/core_standalone/resume_routing_scenario.h toolLoopMatrix (every interruption point; SQLite reopen in tests/workspace_qt/test_resume_routing_sqlite.cpp).
- Decision: MG-494: one workspace transaction per loop record; resume replays saved answers and tool results; a started state-changing tool without a saved result gets a 'result lost' error result instead of running twice.
- Informs: MG-494

### Round 3 provider integration gate sources (MG-496)

**S793** Anthropic (2026 (living documentation)). *Parallel tool use (Claude Platform documentation)*. platform.claude.com. No DOI; <https://platform.claude.com/docs/en/agents-and-tools/tool-use/parallel-tool-use>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-496 research))

- Claim (Execution semantics; Disable parallel tool use): By default one assistant response may contain several tool_use blocks; the API does not prescribe an execution order (the client may run them concurrently or in sequence); every tool result returns in a single user message with no text before the results; setting disable_parallel_tool_use in tool_choice limits a response to at most one tool call (exactly one for tool_choice any/tool).
- Method: Official API documentation (behaviour description).
- Limitations / opposing findings: Describes Claude's API at the access date; local OpenAI-compatible servers (S584) differ; says nothing about MidiGenesis bounds.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Because a single turn may request several calls, the client must bound calls per turn and turns per loop itself and answer every call of a turn in one user turn; the gate checks those bounds for both providers.
- Alternatives: Rely on the provider to limit parallel calls (rejected: not guaranteed for a local model and not the default for Claude).
- Test: tests/qt/test_provider_integration_gate.cpp curatedToolLoopClaude/curatedToolLoopQwen (three calls in one turn refused with tool.too_many_calls; nothing runs).
- Decision: MG-496: the gate runs curated loops with maxToolCallsPerTurn 2 and maxIterations 4 and requires an over-long turn to run no tool.
- Informs: MG-496

**S794** Martin Fowler (2007). *Mocks Aren't Stubs*. martinfowler.com. No DOI; <https://martinfowler.com/articles/mocksArentStubs.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-496 research))

- Claim (Test Doubles; State vs. Behavior Verification): Test doubles stand in for real collaborators: dummies fill parameters, fakes take shortcuts, stubs return canned answers, spies also record calls and mocks carry expectations; state verification inspects the system under test afterwards, behaviour verification checks the calls it made.
- Method: Practitioner article (terminology after Meszaros).
- Limitations / opposing findings: Terminology and testing style; no statement about language models.
- Provenance / licence: Article paraphrased; nothing copied.
- Design hypothesis: Scripted providers are stubs and spies of the provider boundary: they verify MidiGenesis's own state and calls (consent, budget, audit, durability, tool bounds), never the quality or billing of a real model, so the gate reports them as mock exchanges apart from network evidence.
- Alternatives: Count scripted runs as model evidence (rejected: the constitution forbids presenting mocks as real models).
- Test: tests/qt/test_provider_integration_gate.cpp gateReport (all exchanges mock, real_provider_calls 0, real_smoke owner_pending).
- Decision: MG-496: the gate report separates network evidence (transport counters) from model evidence (mock exchanges) and records the real smoke as owner-pending.
- Informs: MG-496

### Round 3 plan editing source (MG-452)

**S810** Page Laubheimer, Nielsen Norman Group (2015). *Preventing User Errors: Avoiding Conscious Mistakes*. nngroup.com. No DOI; <https://www.nngroup.com/articles/user-mistakes/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-452 research))

- Claim (Preview Results; Warn Before Errors Are Made; Support Undo; Confirm Before Destructive Actions): Mistakes come from a wrong mental model of the system; the article recommends previewing the result of wide-scope or slow actions before committing, warning while input is entered rather than after submission, supporting undo so people can experiment, and using confirmations sparingly because frequent prompts are dismissed habitually.
- Method: Practitioner usability guidance from a research consultancy; no new study reported.
- Limitations / opposing findings: General interface guidance, not specific to music software or AI planning; no quantitative effect sizes.
- Provenance / licence: Article paraphrased; nothing copied.
- Design hypothesis: Starting a task graph is a wide-scope action (it plans every task and may lead to paid work), so people make fewer mistakes when they can validate and preview the exact plan, see problems by field while editing, and keep the old plan when trying an alternative.
- Alternatives: Start immediately and rely on rejecting the plan afterwards (kept as the existing guided flow, but costlier); a confirmation dialog only (rejected: habitual dismissal).
- Test: tests/core_standalone/plan_editing_check.cpp (preview oracle, stored nothing); tests/gui/test_plan_editor_panel.cpp (problems by field, typing stores nothing)
- Decision: MG-452: the plan editor validates and previews the exact task graph without storing anything, lists problems as text by field, keeps every revision, rejection and alternative, and only an explicit Start creates the session.
- Informs: MG-452

### Round 3 region instruction source (MG-453)

**S811** Ableton AG (2024 (living manual, version 12)). *Ableton Live 12 Reference Manual: MIDI Tools*. ableton.com. No DOI; <https://www.ableton.com/en/live-manual/12/midi-tools/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-453 research))

- Claim (11.1 Using MIDI Tools; 11.2 Transformation Tools; 11.3 Generative Tools): Transformation tools act on the selected notes, otherwise on the time selection, otherwise on the clip loop, and replace the notes they act on; generative tools fill the time selection (or the clip loop); with Auto Apply off, parameters can be adjusted before pressing Apply, and note changes can be undone.
- Method: Vendor documentation read for interaction conventions; no product testing.
- Limitations / opposing findings: Describes one product's behaviour, not a usability evaluation; the manual's overview and section text differ on whether generated notes always replace existing ones.
- Provenance / licence: Ableton documentation paraphrased; no text, artwork or UI copied.
- Design hypothesis: A region instruction is predictable when it uses the same precedence musicians know from note tools: chosen notes first (only they may be changed), otherwise the chosen bars and tracks; showing the scope before anything is applied plays the role of Auto Apply off.
- Alternatives: Whole-track scope only (rejected: unrelated edits); chosen notes only (rejected: cannot add notes in the region).
- Test: tests/core_standalone/region_instructions_check.cpp (scope oracle, patch matrix); tests/gui/test_region_instruction_panel.cpp
- Decision: MG-453: an instruction covers chosen notes (modify/remove only those) or every note starting in the chosen bars and tracks; additions stay inside the bars and tracks; the exact scope and payload are shown before anything could be sent.
- Informs: MG-453

### Round 3 approval inbox source (MG-454)

**S812** GitHub, Inc. (2026 (living documentation)). *Reviewing proposed changes in a pull request (GitHub Docs)*. docs.github.com. No DOI; <https://docs.github.com/en/pull-requests/collaborating-with-pull-requests/reviewing-changes-in-pull-requests/reviewing-proposed-changes-in-a-pull-request>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-454 research))

- Claim (About reviewing pull requests; Starting a review; Marking a file as viewed; Submitting your review): Reviewers examine each changed file in a diff view, may comment on lines, mark files as viewed, and finish by submitting a review that comments, approves or requests changes; the submitted review is published with its status, and authors cannot approve their own pull requests.
- Method: Vendor documentation of a code review workflow; no usability study.
- Limitations / opposing findings: Software code review, not music; describes one platform's conventions.
- Provenance / licence: GitHub documentation paraphrased; nothing copied.
- Design hypothesis: A single queue of proposed changes, each reviewed against its exact differences and closed by a recorded approve or reject decision that the proposer cannot make, gives the person the same control over AI proposals.
- Alternatives: Separate pending lists per composition mode (rejected: scattered); approving whole sessions at once (rejected: hides individual changes).
- Test: tests/core_standalone/approval_inbox_check.cpp; tests/gui/test_approval_inbox_panel.cpp
- Decision: MG-454: one inbox of waiting plans, candidates and milestones, each with its exact change summary and comparison; approve and reject are recorded person-only decisions; agents can never decide.
- Informs: MG-454

### Round 3 proposal detail source (MG-455)

**S813** Miles Turpin, Julian Michael, Ethan Perez, Samuel R. Bowman (2023). *Language Models Don't Always Say What They Think: Unfaithful Explanations in Chain-of-Thought Prompting*. NeurIPS 2023 (arXiv:2305.04388). No DOI; <https://arxiv.org/abs/2305.04388>. Accessed 2026-12-01; verification: abstract (One read-only page fetch of the arXiv abstract page on 2026-12-01 (MG-455 research))

- Claim (Abstract): Chain-of-thought explanations can be plausible yet systematically misrepresent the true reason for a model's prediction: biasing features added to inputs (for example, reordering few-shot answer options) heavily influence explanations without being mentioned, and models rationalize biased answers; accuracy fell by up to 36% on BIG-Bench Hard tasks in the reported setting.
- Method: Controlled experiments with biased few-shot prompts on 13 BIG-Bench Hard tasks and a social-bias task (GPT-3.5, Claude 1.0).
- Limitations / opposing findings: Older models and specific biasing setups; read at abstract level only; says nothing about music.
- Provenance / licence: Abstract paraphrased; nothing copied.
- Design hypothesis: Showing a model's stated summary as its reasoning would overclaim; labelling it as the result's own statement and placing it beside verifiable evidence (exact changes, measures, recorded provenance) keeps the person's judgement grounded in what actually changed.
- Alternatives: Present the text as the model's reasoning (rejected: may be unfaithful); hide all model text (rejected: loses useful bar-linked findings).
- Test: tests/core_standalone/proposal_detail_check.cpp (heading, disclaimer, absence of reasoning claims); tests/gui/test_proposal_detail_panel.cpp
- Decision: MG-455: the detail shows a validated summary under 'Summary supplied with the result' with a disclaimer that it is not the model's internal reasoning, never reads transcripts, and always shows the exact changes and recorded provenance.
- Informs: MG-455

### Round 3 inline correction source (MG-456)

**S814** Luc Moreau, Paolo Missier (editors), W3C (2013). *PROV-DM: The PROV Data Model*. W3C Recommendation. No DOI; <https://www.w3.org/TR/prov-dm/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-456 research))

- Claim (Section 5.2.1 Derivation (wasDerivedFrom); Section 5.2.2 Revision (wasRevisionOf)): A derivation is a transformation of an entity into another, an update resulting in a new entity, or the construction of a new entity from a pre-existing one; a revision is a derivation whose resulting entity is a revised version of some original and should contain substantial content from it.
- Method: Standards document (provenance data model).
- Limitations / opposing findings: A generic provenance model; it prescribes no storage format or music semantics.
- Provenance / licence: W3C document paraphrased; nothing copied.
- Design hypothesis: Treating a correction as a new entity revised from the original, with an explicit parent -> child link and the request that caused it, preserves the original and makes the history followable.
- Alternatives: Update the candidate in place (rejected: loses the original and breaks approval of it); copy without a link (rejected: no lineage).
- Test: tests/core_standalone/inline_correction_check.cpp (parent byte-identical, one lineage link, lineage chain); tests/gui/test_inline_correction_panel.cpp
- Decision: MG-456: a correction is stored as a new child candidate of the same task and base with a candidate.lineage record {parent, child, request}; the parent's records are never written.
- Informs: MG-456

### Round 3 composer brief sources (MG-447)

**S800** Anthropic (2026 (living documentation)). *Prompting best practices: Structure prompts with XML tags (Claude Platform documentation)*. platform.claude.com. No DOI; <https://platform.claude.com/docs/en/build-with-claude/prompt-engineering/claude-prompting-best-practices>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-447 research); the older use-xml-tags URL now serves this page)

- Claim (General techniques: Structure prompts with XML tags): Prompts that mix instructions, context, examples and variable inputs are parsed more reliably when each kind of content is wrapped in its own clearly named section, which reduces misinterpretation.
- Method: Official vendor documentation (prompt construction guidance).
- Limitations / opposing findings: Vendor guidance about one provider's models, not a user study; says nothing about musician interfaces or local models.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Keeping the musician's free text separate from structured musical fields (genre, tempo, meter, duration, instruments, constraints) in one versioned record lets later payload builders label each part instead of concatenating them, and lets explicit fields override what the text says.
- Alternatives: One free-text box only (rejected: fields cannot be validated or shown separately); concatenating fields into the prompt text (rejected: the stored brief could no longer be edited field by field).
- Test: tests/core_standalone/composer_brief_check.cpp (round trip of every field; conversion oracle into the lead composer brief).
- Decision: MG-447: the brief is a strict versioned record mg.composer.brief/1 with a prompt and separate optional structured fields.
- Informs: MG-447
### Round 3 quick-start flow sources (MG-448)

**S801** Microsoft (2024 (page dated 2024-08-28)). *Naming Files, Paths, and Namespaces (Win32 apps)*. Microsoft Learn, Win32 file I/O documentation. No DOI; <https://learn.microsoft.com/en-us/windows/win32/fileio/naming-a-file>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-448 research))

- Claim (File and Directory Names: Naming Conventions; Paths: Fully Qualified vs. Relative Paths; Maximum Path Length Limitation): File and folder names must not contain the reserved characters < > : " / \ | ? * or characters 1-31, must not use the device names CON, PRN, AUX, NUL, COM1-COM9 and LPT1-LPT9 (also with an extension), should not end with a space or period; a path is relative unless it starts with a UNC prefix, a drive letter with a backslash or a single backslash (C:tmp.txt is relative); the classic MAX_PATH limit is 260 characters unless long paths are enabled.
- Method: Official platform documentation (file-system naming rules).
- Limitations / opposing findings: Describes Windows naming rules, not user expectations; long-path support depends on system configuration.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Proposing a valid folder name from the song title and refusing relative, reserved or over-long targets before anything is created avoids file-system failures after the musician pressed Create song.
- Alternatives: Let folder creation fail and show the system error (rejected: late, unclear, may leave partial folders); allow long paths only (rejected: depends on machine policy).
- Test: tests/core_standalone/composer_quickstart_check.cpp (folder-name and location tables).
- Decision: MG-448: proposeFolderName replaces reserved characters, trims trailing spaces and periods, suffixes device names; checkLocation refuses relative paths (including C:x and dot components), reserved components and paths over 240 bytes.
- Informs: MG-448
### Round 3 prompt template sources (MG-449)

**S802** Nicholas Boucher and Ross Anderson (2021 (arXiv 2111.00169; accepted at the 32nd USENIX Security Symposium, 2023)). *Trojan Source: Invisible Vulnerabilities*. arXiv preprint (cs.CR). No DOI; <https://arxiv.org/abs/2111.00169>. Accessed 2026-12-01; verification: abstract (One read-only fetch of the arXiv abstract page on 2026-12-01 (MG-449 research); full text not read)

- Claim (Abstract): Subtleties of text encoding can make the logical order of characters differ from the order in which they are displayed, so text looks different to a human reviewer than to the program that processes it.
- Method: Security research paper (attack description and evaluation across compilers and editors).
- Limitations / opposing findings: Studies source code and compilers, not prompts or music software; only the abstract was read.
- Provenance / licence: Abstract paraphrased; nothing copied.
- Design hypothesis: Prompt templates must not contain characters whose effect on what a provider receives differs from what the musician sees; refusing them keeps the preview identical to the sent text.
- Alternatives: Allow and display such characters (rejected for short prompt text with no legitimate need); strip them silently (rejected: changes the template without telling anyone).
- Test: tests/core_standalone/composer_templates_check.cpp (hidden-character table on bodies, names and choices; typed values).
- Decision: MG-449: templates and typed values containing bidirectional controls, zero-width or other invisible characters are refused.
- Informs: MG-449

**S803** Unicode Consortium (2024 (2024-01-29)). *UTS #55: Unicode Source Code Handling (Version 2, Revision 5)*. Unicode Technical Standard #55. No DOI; <https://www.unicode.org/reports/tr55/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-449 research; first 100,000 characters read))

- Claim (1.2.3 and 1.3.2 (bidirectional reordering and spoofing); 4.1 and 4.2 (display of default-ignorable and directional formatting characters); 5.2): Directional formatting characters can make text appear in an order different from its logical structure, enabling spoofing; default-ignorable characters are invisible yet change processing; editors should offer to reveal them while keeping their effect, and tools can convert text to an unambiguous plain form.
- Method: Standards document (recommendations for editors and tools).
- Limitations / opposing findings: Written for programming-language source code; it does not recommend forbidding these characters in general, only careful display and tooling.
- Provenance / licence: Standard paraphrased; nothing copied.
- Design hypothesis: For short, shipped prompt templates the simplest unambiguous form is to refuse default-ignorable, tag, private-use and directional formatting characters, so every character of a template is visible in its preview.
- Alternatives: Reveal them with visible markers in the preview (more complex, still confusing in a brief).
- Test: tests/core_standalone/composer_templates_check.cpp (code points U+00AD, U+200B, U+200E, U+202E, U+2060, U+2066, U+FEFF, U+E0041, U+E000 refused).
- Decision: MG-449: the template safety scan lists the clarified code point classes and refuses them in every template string and typed value.
- Informs: MG-449
### Round 3 prompt history sources (MG-450)

**S804** Information Commissioner's Office (ICO) (2026 (living guidance)). *Right to erasure (UK GDPR guidance)*. ico.org.uk, UK GDPR guidance and resources, individual rights. No DOI; <https://ico.org.uk/for-organisations/uk-gdpr-guidance-and-resources/individual-rights/individual-rights/right-to-erasure/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-450 research))

- Claim (When does the right to erasure apply?; Do we have to erase personal data from backup systems?): Erasure requests extend to live systems and backups, but data in backups may remain until overwritten on the normal schedule provided it is put beyond use, and people must be told clearly what happens to their data in backups.
- Method: Regulator guidance (data-protection practice); used as a design reference, not as legal advice.
- Limitations / opposing findings: Concerns organisations processing personal data under UK law; MidiGenesis is a local application and this is a design reference only, not a compliance claim.
- Provenance / licence: Guidance paraphrased; nothing copied.
- Design hypothesis: Deleting a prompt should erase its words from the live song workspace immediately and tell the musician plainly that earlier backups, exported archives and saved checkpoint drafts may still hold copies, instead of silently rewriting verified backups.
- Alternatives: Rewrite backups and archives (rejected: breaks verified snapshots and the no-history-rewrite rule); delete without a notice (rejected: misleading).
- Test: tests/core_standalone/composer_history_check.cpp (erase notice mentions backups; record cleared); tests/workspace_qt/test_prompt_history_sqlite.cpp (erased words absent from the database file).
- Decision: MG-450: erasePrompt clears the entry's texts in the workspace (overwritten, secure_delete on), keeps a dated marker and returns a notice about copies in backups, archives and earlier drafts.
- Informs: MG-450

**S805** SQLite (2026 (living documentation)). *SQL Language Expressions: The LIKE, GLOB, REGEXP, MATCH, and extract operators*. sqlite.org, SQL language documentation. No DOI; <https://www.sqlite.org/lang_expr.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-450 research))

- Claim (Section 5: The LIKE, GLOB, REGEXP, MATCH, and extract operators): By default SQLite's LIKE folds case only for ASCII characters (non-ASCII comparisons are case-sensitive unless the ICU extension is loaded); % matches any sequence, _ one character, and an ESCAPE character makes them literal.
- Method: Official engine documentation.
- Limitations / opposing findings: Describes the SQL operator; MidiGenesis searches in the core so both stores behave identically.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: A substring search with ASCII-only case folding, implemented once in the Qt-free core, gives the memory and SQLite stores identical results and avoids wildcard-escaping mistakes.
- Alternatives: SQL LIKE in the SQLite store (rejected: wildcard escaping and divergence from the memory store); a full-text index (unnecessary at 5,000 entries).
- Test: tests/core_standalone/composer_history_check.cpp (search oracle table, case and field coverage).
- Decision: MG-450: promptMatches is an ASCII case-insensitive substring match over the description, genre, mood, instruments and constraints.
- Informs: MG-450
### Round 3 plan card sources (MG-451)

**S806** Jeba Rezwana and Mary Lou Maher (2022 (arXiv 2204.07666; ACM Transactions on Computer-Human Interaction)). *Designing Creative AI Partners with COFI: A Framework for Modeling Interaction in Human-AI Co-Creative Systems*. arXiv preprint (cs.HC). No DOI; <https://arxiv.org/abs/2204.07666>. Accessed 2026-12-01; verification: abstract (One read-only fetch of the arXiv abstract page on 2026-12-01 (MG-451 research); full text not read)

- Claim (Abstract): Interaction dynamics such as turn-taking, contribution type and communication shape co-creation; most co-creative systems emphasise AI capability over interaction design, and more communication between user and AI is needed for partnership.
- Method: Framework paper with an analysis of 92 existing co-creative systems coded with the framework.
- Limitations / opposing findings: Abstract-level reading; a classification framework, not a controlled study of plan presentation in music software.
- Provenance / licence: Abstract paraphrased; nothing copied.
- Design hypothesis: Showing the AI's (or planner's) intended structure in plain words before any contribution is accepted is a concrete communication channel that keeps the musician in control of the next turn.
- Alternatives: Generate music directly and let the musician infer the plan (rejected: no communication before contribution).
- Test: tests/gui/test_plan_card_panel.cpp (plan shown with its source before anything is accepted; nothing changes).
- Decision: MG-451: the plan card describes sections, chords, themes, tracks and duration, states whether the plan is accepted, detached or a preview, and never changes the song.
- Informs: MG-451

**S807** Google PAIR (2021 (living guidebook)). *People + AI Guidebook: Explainability + Trust*. pair.withgoogle.com. No DOI; <https://pair.withgoogle.com/chapter/explainability-trust/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-451 research))

- Claim (Help users calibrate their trust; Optimize for understanding (describe the system or explain the output); Account for situational stakes): Set expectations about what the system will do, tie explanations to the person's actions, prefer explanations of key parts in understandable terms, and flag limitations where stakes or uncertainty are higher.
- Method: Practitioner design guidance.
- Limitations / opposing findings: General guidance across AI products; not specific to music or symbolic plans.
- Provenance / licence: Guidance paraphrased; nothing copied.
- Design hypothesis: A plain-language card (with the duration explicitly labelled an estimate and the source stated) plus an exact advanced view lets musicians calibrate trust in a plan before approving it.
- Alternatives: Only the raw MGL text (rejected: not understandable for most musicians); only prose (rejected: no exact view for experts).
- Test: tests/core_standalone/composer_plan_card_check.cpp (lines, estimate label, advanced round trip).
- Decision: MG-451: the card lists the plan in plain sentences, labels the duration as an estimate and offers the canonical MGL as a read-only advanced view of the same AST.
- Informs: MG-451, MG-480
### Round 3 AI composer workspace control sources (MG-457..MG-461)

**S820** The Qt Company (2026 (living documentation, Qt 6)). *QSpinBox Class (Qt Widgets, Qt 6 documentation)*. doc.qt.io. No DOI; <https://doc.qt.io/qt-6/qspinbox.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-457 research))

- Claim (Detailed Description): A spin box carries a minimum and maximum (set together with setRange); a special value text can stand for a choice outside the numeric meaning, shown at the minimum; prefix and suffix strings can show units next to the value.
- Method: Official API documentation.
- Limitations / opposing findings: Describes the widget, not how people read limits; says nothing about budget semantics or accessibility of the special text.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Showing each limit as a bounded spin box (range = the core's allowed range, 0 shown as 'no limit' for tokens and time, unit suffixes) makes the job's limits visible before generation and prevents out-of-range requests at the input.
- Alternatives: Free text fields validated on submit (rejected: limits invisible until an error); hidden defaults (rejected: 'limits visible' acceptance).
- Test: tests/gui/test_variant_generation_panel.cpp (limits text before and after a job; keyboardAndNames).
- Decision: MG-457: count 1..8, seed and limit spin boxes with ranges from the core contract, special value text 'no limit', and a live limits label beside them.
- Informs: MG-457

**S821** Maria Rosala (Nielsen Norman Group) (2020). *User Control and Freedom (Usability Heuristic #3)*. nngroup.com article (published 2020-11-29). No DOI; <https://www.nngroup.com/articles/user-control-and-freedom/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-459 research))

- Claim (Article body (clear exits; cancellation; undo and redo; do not trap users)): Interfaces should offer clearly marked exits from unwanted states (back, cancel, close) placed where people expect them, make it easy to abandon a task (especially a multistep one) with a clearly labeled Cancel, support visible undo and redo, and never trap users.
- Method: Practitioner guidance (usability heuristic with examples).
- Limitations / opposing findings: General web and application guidance; does not discuss pausing long-running AI work, billing or crash recovery; not an empirical study.
- Provenance / licence: Article paraphrased; nothing copied.
- Design hypothesis: A long AI run needs always-visible, clearly labeled exits: Pause, Resume and Cancel are always shown, a disabled control says why, Cancel is confirmed and keeps finished work, and reopening never traps the person in a run that continues by itself.
- Alternatives: Hide unavailable controls (rejected: the person cannot tell why); cancel without confirmation (rejected: unfinished tasks cannot be restored).
- Test: tests/gui/test_session_controls_bar.cpp lifecycleCloseReopen (reasons on disabled buttons, declined cancel changes nothing, resume after reopening).
- Decision: MG-459: five session controls with reasons for unavailability, confirmed cancel defaulting to No, and an explicit Resume gate after reopening.
- Informs: MG-459

**S822** Microsoft (2026 (page dated 2026-07-08)). *Guidelines for progress controls - Windows apps*. Microsoft Learn (Windows App SDK design guidance). No DOI; <https://learn.microsoft.com/en-us/windows/apps/design/controls/progress-controls>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-460 research))

- Claim (Types of progress; Is this the right control?; No progress indication necessary): A determinate progress control showing percentage completed is for operations whose duration is known; an indeterminate one is for operations with unknown completion time; for background work that does not block the user, plain text can show the status, and sometimes a line of text is needed to explain what is underway.
- Method: Official platform design guidance.
- Limitations / opposing findings: Windows App SDK (WinUI) guidance, not Qt Widgets; says nothing about multi-task AI runs or about counts of tasks.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: An AI song session has no known duration (tasks differ widely and may wait for the person), so a percentage or determinate bar would invent progress; the next-action card shows a sentence of what happens next plus actual counts of finished and unfinished tasks as text.
- Alternatives: A determinate bar from done/total tasks (rejected: tasks are not equal units and some wait for the person, so the bar would imply a predictable end); an estimated time (rejected: AutoCreator section 4 forbids invented ETA).
- Test: tests/core_standalone/next_action_check.cpp honest() and tests/gui/test_next_action_card.cpp (no percentage, ETA or estimate in any text).
- Decision: MG-460: next action as one sentence, waiting reasons per task, and counts 'N of M tasks done; K unfinished' with no progress bar or estimate.
- Informs: MG-460

**S823** Jakob Nielsen (Nielsen Norman Group) (2018 (last reviewed 2026-08-07)). *Confirmation Dialogs Can Prevent User Errors (If Not Overused)*. nngroup.com article. No DOI; <https://www.nngroup.com/articles/confirmation-dialog/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-461 research))

- Claim (Article body (when to confirm; be specific; button labels; defaults; recovery)): Confirmation dialogs help only when reserved for consequential actions (irreversible, destroying work or costing money) and when they are specific: they name what will happen, label buttons with outcomes, avoid a default affirmative, and are backed by recovery where possible; overuse trains people to click through.
- Method: Practitioner guidance from usability research experience.
- Limitations / opposing findings: General guidance; no study of AI provider handoffs or consent for data sharing; the consent prompt itself is MG-486.
- Provenance / licence: Article paraphrased; nothing copied.
- Design hypothesis: Handing tasks to another provider can send song data elsewhere and cost money, so it is confirmed only at the moment it matters (consent for that provider when Hand off is pressed), preceded by a specific preview (which tasks move, which stay and why, the exact context, the budget), and nothing changes when consent is declined.
- Alternatives: Ask for consent while browsing targets (rejected: early prompts are clicked through); no preview (rejected: the decision would not be specific).
- Test: tests/gui/test_provider_handoff_dialog.cpp previewConsentApplyReopen (consent asked only on Hand off, declined changes nothing, preview lists moves and stays).
- Decision: MG-461: specific preview first; consent check only on Hand off for provider targets; offline needs none; declining changes nothing.
- Informs: MG-461
### Round 3 persistent history sources (MG-387..MG-391)

**S870** Git project (living document). *git-log: show commit logs*. Git reference manual (git-scm.com). No DOI; <https://git-scm.com/docs/git-log>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-387 research); Commit Limiting, Commit Ordering and History Simplification read.).

- Claim (Commit Limiting (--author, --since/--until, --first-parent); Commit Ordering; History Simplification (TREESAME)): Commit-limiting options (author, date windows, message patterns) further limit the output when combined; output is reverse chronological by default; path limiting shows a commit when it changed the path relative to its parent (TREESAME), and --first-parent follows only first parents.
- Limitations / opposing findings: Git filters a text repository by regular expressions and dates and can tie on timestamps; it has no notion of musical instruments, sections or decisions, so those categories are an analogy to path limiting.
- Provenance / licence: Git documentation paraphrased; nothing copied.
- Design hypothesis: Filters that only narrow, a unique order key and first-parent touch facts make search results predictable and identical between an index and a full scan.
- Alternatives: OR across filter kinds (rejected: widens unexpectedly); order by time (rejected: ties make paging unstable); touch facts against every merge parent (rejected: a merge would match everything merged in).
- Test: core.workspace_history_search_standalone (planted filters, 200 seeded histories against the reference scan, paging)
- Decision: MG-387: history search combines filters by AND, lists newest first by the unique workspace version sequence (not by time, which can tie), and decides whether a version touched an instrument or section from its change against its first parent.
- Informs: MG-387

**S871** Scott Chacon and Ben Straub (Git project) (2014, living edition). *Pro Git, section 5.3 Distributed Git - Maintaining a Project*. Pro Git, 2nd edition (git-scm.com). No DOI; <https://git-scm.com/book/en/v2/Distributed-Git-Maintaining-a-Project>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-388 research); Working in Topic Branches, Determining What Is Introduced, Integrating Contributed Work read.).

- Claim (Working in Topic Branches; Determining What Is Introduced; Integrating Contributed Work (Merging Workflows)): Contributed work is tried in a temporary topic branch so it can be adjusted or abandoned without disturbing the main line; before integrating, the maintainer reviews only what the topic introduces by comparing it with its common ancestor (triple-dot diff), and merges into the stable line only after review.
- Limitations / opposing findings: Describes text patches and human maintainers in Git projects; it does not address musical content, locks or assistant provenance.
- Provenance / licence: Book text (CC BY-NC-SA 3.0) paraphrased; nothing copied.
- Design hypothesis: Keeping candidates on their own branch and integrating only reviewed, ancestor-based patches keeps the main line untouched until the person accepts and keeps the candidate's identity in the history.
- Alternatives: Apply candidates directly to main (rejected: no review step); two-way overwrite with the candidate score (rejected: would revert later main edits); copy the candidate into a new version (rejected: loses its identity).
- Test: core.workspace_candidate_promotion_standalone; test_studio_promotion
- Decision: MG-388: an assistant's candidate stays on its own draft branch; the person promotes it either to a named alternative (a new branch head at the very candidate version) or as a staged three-way patch against the target from the common ancestor; the target changes only on the person's acceptance, with the candidate as merge parent.
- Informs: MG-388

**S872** SQLite project (living document). *SQLite: VACUUM*. SQLite documentation (sqlite.org). No DOI; <https://www.sqlite.org/lang_vacuum.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-389 research); Description, VACUUM with an INTO clause and How VACUUM works read.).

- Claim (Section 2 Description; Section 2.1 VACUUM with an INTO clause; Section 3 How VACUUM works): Deleting content usually does not shrink the database file: freed pages are kept for reuse unless auto_vacuum is enabled; VACUUM rebuilds the database into minimal space, and VACUUM INTO writes a vacuumed copy to a new file without changing the original.
- Limitations / opposing findings: Engine documentation; says nothing about which data an application may delete.
- Provenance / licence: SQLite documentation (public domain) paraphrased; nothing copied.
- Design hypothesis: Reporting removed content rather than file size keeps the space figures honest.
- Alternatives: Run VACUUM after every cleanup (rejected: long exclusive rebuild of the live file); claim the file shrank (rejected: false).
- Test: core.workspace_storage_budget_standalone; test_studio_storage
- Decision: MG-389: the storage report states freed bytes as the removed content items, not as a smaller file; no automatic VACUUM after cleanup (backups already use VACUUM INTO).
- Informs: MG-389

**S873** Git project (living document). *git-gc: cleanup unnecessary files and optimize the local repository*. Git reference manual (git-scm.com). No DOI; <https://git-scm.com/docs/git-gc>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-389 research); DESCRIPTION, NOTES and CONFIGURATION (gc.pruneExpire) read.).

- Claim (DESCRIPTION; NOTES; CONFIGURATION gc.pruneExpire): Housekeeping compresses revisions and removes only unreachable objects; anything referenced from branches, tags, the index, remote-tracking branches or reflogs is kept, and a grace period (default two weeks) protects recently created unreachable objects.
- Limitations / opposing findings: Git prunes unreachable objects automatically after a grace period; MidiGenesis deliberately never deletes automatically (section 5), so only the reachability rule is adopted.
- Provenance / licence: Git documentation paraphrased; nothing copied.
- Design hypothesis: Removing only unreferenced candidates, explicitly, cannot lose accepted history.
- Alternatives: Automatic expiry after a grace period (rejected: no silent deletion of unique history); hiding candidates instead of removing them (rejected: frees no space).
- Test: core.workspace_storage_budget_standalone (ineligibility reasons, exact preview)
- Decision: MG-389: cleanup offers only assistant candidates that no version, branch, decision, name, checkpoint or kept content references, and removes them only on the person's confirmation of an exact preview.
- Informs: MG-389

**S874** Git project (living document). *git-bundle: move objects and refs by archive*. Git reference manual (git-scm.com). No DOI; <https://git-scm.com/docs/git-bundle>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-390 research); DESCRIPTION, BUNDLE FORMAT, OBJECT PREREQUISITES and OPTIONS (verify) read.).

- Claim (DESCRIPTION; BUNDLE FORMAT; OBJECT PREREQUISITES; OPTIONS verify): A bundle carries the references it moves together with the objects reachable from them; git bundle verify checks that a bundle is valid and complete before use, and a self-contained bundle can be cloned like a repository.
- Limitations / opposing findings: Git bundles move commits of text repositories and may depend on prerequisite commits; a MidiGenesis archive is always self-contained and also carries names and removed-version records that Git has no notion of.
- Provenance / licence: Git documentation paraphrased; nothing copied.
- Design hypothesis: An independent, verified statement of the whole history makes a lost revision or alternative in transit detectable.
- Alternatives: Rely on the database file alone (no statement of what should arrive); a new manifest schema version (rejected: would invalidate older readers).
- Test: core.workspace_history_manifest_standalone; test_history_portability
- Decision: MG-390: every backup and archive manifest lists the branch heads, the whole version graph, names, removed sequences and every referenced content object with a digest; verification recomputes the list from the copied database and checks every object before the archive is accepted.
- Informs: MG-390
### Round 3 agent findings view sources (MG-472)

**S850** Google PAIR (People + AI Research) (n.d.). *People + AI Guidebook: Explainability + Trust*. Google PAIR, People + AI Guidebook (pair.withgoogle.com). No DOI; <https://pair.withgoogle.com/chapter/explainability-trust/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-472 research))

- Claim (Manage influence on user decisions (confidence display formats); Help users calibrate their trust): Explanations should help people calibrate trust; confidence should be shown only when it informs decisions, and a categorical display (for example high, medium, low) needs defined cut-offs; systems should admit gaps in their data rather than overstate certainty.
- Method: Practitioner design guidance from Google's PAIR team.
- Limitations / opposing findings: Guidance, not a controlled study; no publication date shown on the page; general AI products, not music tools.
- Provenance / licence: Paraphrased; nothing copied.
- Design hypothesis: Showing severity only as recorded, as words with fixed cut-offs, and saying 'severity not recorded' otherwise, avoids implying certainty the records do not hold.
- Alternatives: Numeric severity only (rejected: needs context to read); derive a severity for records without one (rejected: invents a judgement).
- Test: tests/core_standalone/agent_findings_check.cpp (levels and 'not recorded'); tests/gui/test_agent_findings_panel.cpp (severity words)
- Decision: MG-472: severity levels high >= 0.67, medium >= 0.34, low otherwise, only from a recorded severity; other findings say 'severity not recorded'.
- Informs: MG-472

**S851** Microsoft (2026). *Visual Studio Code documentation: Code navigation and editing (Errors & warnings)*. code.visualstudio.com documentation. No DOI; <https://code.visualstudio.com/docs/editing/editingevolved>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-472 research))

- Claim (Errors & warnings): Errors and warnings from tasks, language services or linters are rendered inline at their location and in the overview ruler, summarized in the status bar, listed in a Problems panel opened by keyboard shortcut, and stepped through with keyboard commands that show the problem in place.
- Method: Official product documentation.
- Limitations / opposing findings: Describes a code editor, not a music editor; the page does not state that clicking a Problems entry jumps to it.
- Provenance / licence: Paraphrased; nothing copied; no UI code or artwork reused.
- Design hypothesis: A single findings list where every entry carries its exact location and can be activated by keyboard to jump there lets a musician move from a finding to the bars and notes it names without searching.
- Alternatives: Locations as text only (rejected: no direct navigation); overlays only in the roll (deferred: MG-470 timeline and the shell).
- Test: tests/core_standalone/agent_findings_check.cpp (navigation target oracle); tests/gui/test_agent_findings_panel.cpp (Enter and double-click emit the target)
- Decision: MG-472: every finding resolves to a navigation target (track, bars, ticks, sections, present and missing notes) emitted on Enter or double-click.
- Informs: MG-472

### Round 3 agent handoff view source (MG-473)

**S852** Timothy Lebo, Satya Sahoo, Deborah McGuinness (eds.), W3C (2013). *PROV-O: The PROV Ontology*. W3C Recommendation, 30 April 2013. No DOI; <https://www.w3.org/TR/prov-o/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-473 research))

- Claim (Section 3.1 Starting Point Terms; Section 4.1): PROV-O's starting-point terms describe provenance with three classes - Entity, Activity and Agent - and properties such as used, wasGeneratedBy, wasDerivedFrom, wasAssociatedWith and wasInformedBy, so that what an activity consumed, what it produced, who was responsible and which earlier activity informed it can be traced.
- Method: W3C Recommendation (standard specification).
- Limitations / opposing findings: An ontology for provenance interchange, not a user interface guideline; MidiGenesis uses its concepts, not its RDF serialization.
- Provenance / licence: Paraphrased; nothing copied.
- Design hypothesis: Showing each task as an activity that used a base version, generated candidates, was associated with a role and provider profile and was informed by its prerequisite tasks lets the person trace the actual hand-offs without any conversation text.
- Alternatives: Show prior conversations as the hand-off (rejected: section 6 requires structured state; transcripts are optional and off by default); a re-planned graph (rejected: must trace the stored graph).
- Test: tests/core_standalone/agent_handoff_check.cpp (inputs, outputs, stored edges and traces oracle); tests/gui/test_agent_handoff_panel.cpp
- Decision: MG-473: per task the input version, hand-off history, outputs with decisions, stored dependency edges with upstream and downstream traces, and recorded stale labels; no reasoning text.
- Informs: MG-473

### Round 3 task conflict view source (MG-474)

**S853** GitHub (2026). *About merge conflicts (GitHub Docs)*. docs.github.com. No DOI; <https://docs.github.com/en/pull-requests/collaborating-with-pull-requests/addressing-merge-conflicts/about-merge-conflicts>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-474 research))

- Claim (Merge conflicts; Resolving merge conflicts): Merges usually happen automatically, but when competing changes touch the same lines (or one side deletes what the other edits) the tool cannot safely decide which version to keep; the merge stays blocked until a person resolves every conflict by choosing the content that remains.
- Method: Official product documentation.
- Limitations / opposing findings: Text files and version control, not music; describes one product's workflow.
- Provenance / licence: Paraphrased; nothing copied.
- Design hypothesis: Listing each collision of specialist proposals with its exact overlap and offering only compare, rebase (replay when nothing overlaps) and reject keeps the person in charge of conflicting music and never combines it silently.
- Alternatives: Automatic merge of both proposals (rejected: AutoCreator section 5 forbids automatic merging of conflicting notes); last-writer-wins (rejected: silently drops work).
- Test: tests/core_standalone/task_conflicts_check.cpp (exactly compare/rebase/reject, conflict recorded instead of merged); tests/gui/test_task_conflict_panel.cpp (no merge button)
- Decision: MG-474: overlapping scopes and conflicting proposals with exact overlaps; actions are exactly compare, rebase and reject; nothing is merged automatically.
- Informs: MG-474

### Round 3 agent result summaries source (MG-475)

**S854** GitHub (2026). *About pull request reviews (GitHub Docs)*. docs.github.com. No DOI; <https://docs.github.com/en/pull-requests/collaborating-with-pull-requests/reviewing-changes-in-pull-requests/about-pull-request-reviews>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-475 research))

- Claim (Review decision types; review conversations in the timeline): A review ends in one of three decisions - comment, approve or request changes - and review conversations appear in the pull request timeline so the team can track feedback and decisions.
- Method: Official product documentation.
- Limitations / opposing findings: Code review, not music; the page does not describe dismissed reviews or retention details.
- Provenance / licence: Paraphrased; nothing copied.
- Design hypothesis: Summarizing every specialist output as a small set of outcomes (accepted, rejected, revision requested, withdrawn, waiting) with the recorded reason, while the full artifact stays on record, lets the person review a session at a glance without losing the details.
- Alternatives: A free-text narrative written by a model (rejected: could invent reasons); listing only accepted outputs (rejected: hides rejected and withdrawn work).
- Test: tests/core_standalone/result_summaries_check.cpp (outcome and reason oracle, artifacts verified); tests/gui/test_result_summary_panel.cpp
- Decision: MG-475: every output with its outcome and recorded reason (or 'no reason recorded'), referencing the stored artifact; result summaries quoted only under their heading.
- Informs: MG-475

### Round 3 stage history source (MG-476)

**S855** Microsoft (2026). *Event Sourcing pattern (Azure Architecture Center)*. Microsoft Learn, Azure Architecture Center (page dated 2026-03-27). No DOI; <https://learn.microsoft.com/en-us/azure/architecture/patterns/event-sourcing>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-476 research))

- Claim (Solution; Pattern advantages; Problems and considerations (Versioning events, Event ordering)): An append-only event store is the system of record; materialized views are read-only projections that can be regenerated by replaying events; events are immutable and never updated (only compensated by new events); adding timestamps and incremental identifiers keeps the order of events for an entity.
- Method: Vendor architecture guidance.
- Limitations / opposing findings: Architecture guidance for distributed systems, not user interface research; MidiGenesis applies the projection idea to one session's records.
- Provenance / licence: Paraphrased; nothing copied.
- Design hypothesis: A stage history built only as a projection of the stored session events and checkpoints is identical after reopening and cannot show completions or times that were never recorded.
- Alternatives: Infer stage completion from task states (rejected: recomputed history); estimate times (rejected: imaginary history).
- Test: tests/core_standalone/stage_history_check.cpp (entries equal stored events, reopen byte-identical, no completion from tasks); tests/gui/test_stage_history_panel.cpp
- Decision: MG-476: stage rows only from recorded stage changes, timeline of session events and branch checkpoints in stored order with recorded UTC times.
- Informs: MG-476
### Round 3 candidate browser source (MG-497)

**S880** Kathryn Whitenton, Nielsen Norman Group (2014). *Filters vs. Facets: Definitions*. Nielsen Norman Group article. No DOI; <https://www.nngroup.com/articles/filters-vs-facets/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-497 research))

- Claim (Filters vs. Facets (main section)): A filter removes items that do not meet a criterion; faceted navigation is a set of filters, one for each aspect of the content, which also shows people what they can narrow by; facets need metadata on every item and add interaction cost.
- Method: Practitioner usability article (expert analysis with examples).
- Limitations / opposing findings: Web content sites; no study data; does not address zero results or combined-filter semantics.
- Provenance / licence: Article paraphrased; nothing copied.
- Design hypothesis: Five independent facets (task, branch, section, provider, status) drawn from the stored candidate records let the musician narrow many candidates by the aspect they care about, and showing only values that exist avoids dead-end choices.
- Alternatives: Free-text search (rejected: not exact, accuracy unprovable); a single status tab strip (rejected: one aspect only).
- Test: tests/core_standalone/candidate_browser_check.cpp (independent filter oracle for every facet value and combinations); tests/gui/test_candidate_browser_panel.cpp
- Decision: MG-497: the candidate browser offers five facets whose values are the distinct values of the stored candidates, combined by intersection; status is derived from durable decisions only.
- Informs: MG-497

### Round 3 before/after note diff source (MG-498)

**S881** Git project (2025). *git-diff Documentation (--color-moved)*. Git reference manual. No DOI; <https://git-scm.com/docs/git-diff>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-498 research))

- Claim (OPTIONS: --color-moved[=<mode>], --color-moved-ws): With --color-moved, lines that were moved are shown differently from ordinary added and removed lines so a reviewer can see that content was relocated rather than rewritten; several modes trade completeness against block-level readability.
- Method: Official tool documentation.
- Limitations / opposing findings: Text lines of source code, colour-based presentation; no music semantics and no accessibility guidance.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Reporting a note that keeps its identity but changes start or track as one labelled change (with the changed fields) instead of a removal plus an addition makes relocations readable, and words plus symbols carry the distinction without colour.
- Alternatives: Positional comparison (rejected: every timing change reads as delete + insert); colour-only move marking (rejected: not accessible).
- Test: tests/core_standalone/note_diff_check.cpp (track move and start move are single 'Changed' entries with exact fields); tests/gui/test_candidate_diff_panel.cpp
- Decision: MG-498: changes are matched by stable note ID; a moved note is one 'Changed: start' or 'Changed: track' entry with before -> after values, a ~ cue and a word label.
- Informs: MG-498

### Round 3 side-by-side roll source (MG-499)

**S882** Microsoft, Visual Studio Code documentation (2025). *Staging and committing changes (Review changes with the diff editor)*. Visual Studio Code documentation. No DOI; <https://code.visualstudio.com/docs/sourcecontrol/staging-commits>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-499 research))

- Claim (Review changes with the diff editor: Choose a diff layout; Accessible diff viewer): The diff editor compares two versions side by side when there is room and inline when narrow, offers next/previous change navigation and collapsing of unchanged regions, and provides an accessible diff viewer for screen readers that presents changes as a unified list navigated by keyboard.
- Method: Official product documentation.
- Limitations / opposing findings: Text files in a code editor; synchronized scrolling and music semantics are not covered; describes one product, not evidence of usability.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Two complete versions shown together, moving as one, with a keyboard-navigable textual equivalent (the MG-498 change list and the roll's accessible note list), let the musician compare without editing either version.
- Alternatives: Overlay only (kept separately as MG-498); two independent unsynchronized rolls (rejected: positions drift apart).
- Test: tests/core_standalone/compare_sync_check.cpp; tests/gui/test_side_by_side_panel.cpp (synchronized navigation by pointer API and keyboard)
- Decision: MG-499: base and candidate rolls share scroll, zoom and row height and map selections by stable ID; both refuse edits; promotion is a confirmed request to the existing approval path.
- Informs: MG-499

### Round 3 A/B playback source (MG-500)

**S883** International Telecommunication Union, Radiocommunication Sector (ITU-R) (2023). *Recommendation ITU-R BS.1770: Algorithms to measure audio programme loudness and true-peak audio level*. ITU-R Recommendation BS.1770-5 (11/2023). No DOI; <https://www.itu.int/rec/R-REC-BS.1770>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-500 research); recommendation record page only, the PDF was not read)

- Claim (Recommendation record page: title, in-force version and approval date): The recommendation, in force as version BS.1770-5 (approved November 2023), specifies algorithms to measure audio programme loudness and true-peak audio level.
- Method: International standard (measurement algorithms); only the record page was read.
- Limitations / opposing findings: The record page gives title and version only; the algorithms themselves were not read or implemented; it addresses broadcast programme measurement, not comparison design.
- Provenance / licence: Record page paraphrased; nothing copied; no PDF downloaded.
- Design hypothesis: Because loudness measurement exists to equalize perceived level, normalizing each A/B side would erase level differences caused by a candidate's notes; giving both sides identical gains (same volume, pan and trims) keeps the comparison fair without hiding real differences.
- Alternatives: Per-side loudness normalization (rejected for now: hides note-driven level changes; could be added later with explicit labelling).
- Test: tests/core_standalone/ab_audition_check.cpp (identical gains and mix on both sides); tests/gui/test_ab_audition.cpp
- Decision: MG-500: A/B uses the original's per-track volume, pan, mute, solo, instrument and the same preview mix for both sides; no loudness normalization; every replaced candidate setting is reported.
- Informs: MG-500

### Round 3 loop region audition source (MG-501)

**S884** Steinberg Media Technologies (2023). *Pre-Roll and Post-Roll (WaveLab Cast 2 help)*. Steinberg WaveLab Cast 2 operation manual (online help). No DOI; <https://download.steinberg.net/downloads_software/WaveLab_Cast_2/help/en/wavelab/topics/playback/transport_bar_pre_roll_and_post_roll_c.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-501 research))

- Claim (Pre-Roll and Post-Roll (transport bar)): Pre-roll starts playback a short time before a chosen point or range start and post-roll keeps playing a short time after an end point; the reference can be an anchor or a range boundary; the times are shown on the ruler and set from the transport bar.
- Method: Official product documentation.
- Limitations / opposing findings: An audio editor's time-based pre/post roll; no looping semantics or bar grid; describes one product; year of the help page is approximate (WaveLab Cast 2 release era).
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Hearing selected bars with a bar of context before and after (and looping that window) lets the musician judge a passage where it joins its neighbours; counting context in bars keeps the musical grid across tempo changes.
- Alternatives: Seconds-based pre/post roll (rejected: cuts bars at tempo changes); loop only the selected bars (rejected: no context).
- Test: tests/core_standalone/loop_region_check.cpp (hand-written window ticks and seconds across tempo and meter changes); tests/gui/test_loop_region_audition.cpp
- Decision: MG-501: a loop region is selected bars plus 0-8 bars of lead-in and lead-out (default 1 each), clamped to the song, looped as one window on the transport with no reload or re-render.
- Informs: MG-501

### Round 3 task success harness sources (MG-552)

**S930** Jeff Sauro (MeasuringU) (2011). *10 Things To Know About Task Times*. MeasuringU articles. No DOI; <https://measuringu.com/task-times/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-552 research); the reporting methods, the choice of average and the advice on relative use were read.)

- Claim (Items on reporting task time, failed attempts, averages and relative comparison): Task time can be reported as the time of successful attempts only, as time to failure, or as total time on task; for small samples a geometric mean or median is preferred over the arithmetic mean because times are skewed; task times are most useful relatively, comparing designs measured the same way, not as absolute targets.
- Method: Practitioner summary of usability measurement practice with links to supporting studies.
- Limitations / opposing findings: Short list with little data of its own; about people attempting tasks, not scripted input; 2011 practice.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Scripted journey times are only comparable between builds and journeys measured by the same harness on the same host; reporting the median and range of a few runs (and keeping failed runs apart through their outcome) avoids implying an absolute human task time.
- Alternatives: Arithmetic mean of runs (rejected: sensitive to one slow run under host load); a single run (rejected: no spread).
- Test: mg_repo_check task-success (time statistics recomputed from runs; timing null in counts-only reports); usability.task_success_record
- Decision: MG-552: per journey the report gives median, minimum and maximum of the timed runs with the host load, and labels the times as scripted measurements, not human task times.
- Informs: MG-552

**S931** Jakob Nielsen and Raluca Budiu (Nielsen Norman Group) (2001 (reviewed 2021)). *Success Rate: The Simplest Usability Metric*. Nielsen Norman Group articles. No DOI; <https://www.nngroup.com/articles/success-rate-the-simplest-usability-metric/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-552 research); the definition, partial-success levels and limitations were read.)

- Claim (Definition of success rate; partial credit; limitations): Task success is a binary measure reported as the share of users who completed a task; partial success should be reported as separate ordinal levels rather than averaged numbers; the metric is coarse and says nothing about why users fail.
- Method: Expert practitioner article.
- Limitations / opposing findings: The rates come from people attempting tasks in studies; scripted automation shows only that a path exists and what it costs, so the same word must not suggest a human rate.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: A binary run outcome decided by an oracle over the saved workspace, a completion rate over runs and a separate step error rate make scripted journeys comparable over time without implying human success rates.
- Alternatives: Partial-credit scores averaged into one number (rejected by the source itself); counting only completed runs without errors (rejected: hides expected refusals and gaps).
- Test: mg_repo_check task-success (completion and step error rates recomputed; label required); tests/fixtures/usability/task_success_*.json
- Decision: MG-552: each run is completed, completed_with_gaps or failed; the report gives completion rate and step error rate per journey with expected refusals and gaps counted apart, under the label 'scripted automation of the UI; not a usability result'.
- Informs: MG-552

**S830** People + AI Research (PAIR), Google (undated (living guidebook)). *People + AI Guidebook: Errors + Graceful Failure*. pair.withgoogle.com. No DOI; <https://pair.withgoogle.com/chapter/errors-failing/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-462 research))

- Claim (Provide paths forward from failure; Return control to the user; Categorize user-perceived errors): When an AI system fails, provide paths forward; often the easiest is to return control to the person, with the situational awareness, next steps and instructions needed for the handoff; error messages should explain the specific limitation while inviting the person to continue.
- Method: Practitioner design guidance from an industry research group (no empirical study reported in the chapter).
- Limitations / opposing findings: Guidance, not evidence; written for consumer AI products, not music software; no publication date on the page.
- Provenance / licence: Paraphrased; nothing copied (page licensed CC BY-NC-SA 4.0).
- Design hypothesis: After a provider failure the composer offers one explicit path forward (continue offline with native algorithms) naming what failed and what the choice does and does not do; control returns to the person instead of an automatic fallback.
- Alternatives: Automatic offline fallback (rejected: silent, the person may not notice the model is gone); offering another remote provider here (rejected: needs fresh consent, MG-494/MG-461).
- Test: tests/core_standalone/offline_fallback_check.cpp (labels, consequence text, person-only choice); tests/gui/test_offline_fallback_panel.cpp (details and status text).
- Decision: MG-462: offline fallback offers with a fixed label, failure and consequence text; the choice is the person's only.
- Informs: MG-462

**S831** Anthropic (2026 (living documentation)). *Token counting (Claude Platform documentation)*. platform.claude.com. No DOI; <https://platform.claude.com/docs/en/build-with-claude/token-counting>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-463 research))

- Claim (How to count message tokens (note on estimates); Token counts on Claude Fable and Claude Mythos models (billing and migration note)): A pre-send token count is an estimate; the input tokens actually used when the message is created may differ by a small amount, and usage and billing reflect the model's own tokenizer counts, which differ between model generations.
- Method: Vendor documentation.
- Limitations / opposing findings: Describes one provider; local OpenAI-compatible servers report usage differently or not at all; says nothing about how failed or interrupted requests are billed.
- Provenance / licence: Paraphrased; nothing copied.
- Design hypothesis: Token numbers are labelled reported only when the provider returned usage; otherwise the worst-case reservation is shown as an estimate. Locally computed costs are estimates, never the bill.
- Alternatives: Show pre-send estimates as spent tokens (rejected: can differ from the reported usage); hide attempts without usage (rejected: they may have been charged).
- Test: tests/core_standalone/cost_token_view_check.cpp (token and cost sources vs the oracle); tests/gui/test_cost_token_panel.cpp (labels).
- Decision: MG-463: the cost and token view labels every number's source and calls costs estimates from the person's prices.
- Informs: MG-463

**S832** Jakob Nielsen (Nielsen Norman Group) (2018 (reviewed 2026-08-07)). *Confirmation Dialogs Can Prevent User Errors (If Not Overused)*. nngroup.com article. No DOI; <https://www.nngroup.com/articles/confirmation-dialog/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-464 research))

- Claim (Guidelines for Confirmation Dialog Design (guidelines 1-4 and 6-7); closing paragraph on undo): Confirm only actions with serious consequences, state the specific consequence instead of a generic question, avoid routine confirmations that train people to click through, and keep undo available because errors still happen.
- Method: Practitioner guidance (usability heuristics), no new study reported.
- Limitations / opposing findings: Written about dialogs in general; no music-software evidence; thresholds are left to task analysis.
- Provenance / licence: Paraphrased; nothing copied.
- Design hypothesis: A compile asks for an explicit, specific second Apply only when it would replace hand-edited music (or music without an accepted plan); compiling the plan's own output stays one step; undo keeps the previous version.
- Alternatives: Modal Yes/No dialog on every compile (rejected: overuse and generic wording, and it blocks keyboard-only automation); refusing to compile over hand edits (rejected: removes control).
- Test: tests/core_standalone/mgl_compile_guard_check.cpp (decision table); tests/gui/test_mgl_advanced_panel.cpp (second Apply, undo).
- Decision: MG-464: compile guard with a second Apply bound to the dry run, song version and seed.
- Informs: MG-464

**S833** W3C Web Accessibility Initiative (2023 (Understanding WCAG 2.2, living document)). *Understanding SC 4.1.3: Status Messages (Level AA), WCAG 2.2*. w3.org. No DOI; <https://www.w3.org/WAI/WCAG22/Understanding/status-messages.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-465 research))

- Claim (Intent; Examples of status messages; Techniques (situations A-C); note on accessibility APIs): Status messages - results of an action, waiting state, progress, errors - that do not change context must be programmatically determinable so assistive technology can present them without moving focus; the note says this applies generally to accessibility APIs, not only markup.
- Method: Normative standard and its informative Understanding document.
- Limitations / opposing findings: Web-oriented; gives no desktop-specific technique; conformance of a desktop app is not claimed by passing automated checks.
- Provenance / licence: Paraphrased; nothing copied (W3C document).
- Design hypothesis: Composer outcomes (choice made, refused, approval waiting, errors) are posted to the studio's MG-537 alert center so they reach assistive technology without moving focus, and every composer status text says what happened and what to do next.
- Alternatives: Move focus to a dialog on every result (rejected: context changes interrupt keyboard work); rely on visual status only (rejected: not exposed).
- Test: tests/gui/test_composer_accessibility.cpp (alert history after composer actions; status texts).
- Decision: MG-465: composer panels report outcomes as status text and through the alert center.
- Informs: MG-465

### Round 3 compare metrics source (MG-502)

**S890** Joint Committee for Guides in Metrology (JCGM), BIPM (2008). *Evaluation of measurement data - Guide to the expression of uncertainty in measurement (JCGM 100:2008, GUM)*. JCGM guide (GUM 1995 with minor corrections). DOI 10.59161/JCGM100-2008E; <https://www.bipm.org/doi/10.59161/JCGM100-2008E>. Accessed 2026-12-01; verification: full text (Read-only fetch of the BIPM publication page and the official PDF on 2026-12-01 (MG-502 research); PDF not stored in the repository)

- Claim (Clause 7.1.4 (basic principle of reporting, items a-d) and clause 7.2.1 (what to give with a combined standard uncertainty)): When a measurement result is reported, the measurand should be described, the estimate given with its uncertainty and units, and the methods, inputs and corrections documented clearly enough that the calculation can be followed and repeated independently; erring towards too much information is preferable.
- Method: International metrology guide (consensus standard).
- Limitations / opposing findings: Written for physical measurement with probabilistic uncertainty; symbolic music metrics have registry confidences, not standard uncertainties, so only the reporting principle is borrowed.
- Provenance / licence: Guide paraphrased; nothing copied.
- Design hypothesis: A candidate comparison is trustworthy when every number comes with its units, its confidence and unknown reason, and the comparison names its exact inputs and method so it can be repeated (fingerprint).
- Alternatives: A single composite score per candidate (rejected: hides units, unknowns and method, and would claim quality); normalized values without units (rejected: loses the measured quantity).
- Test: tests/core_standalone/compare_metrics_check.cpp (values equal an independent computation, unknown never a number, provenance and reproducible fingerprint); tests/gui/test_compare_metrics_panel.cpp
- Decision: MG-502: each cell shows raw value and units, normalized value, confidence and the registry explanation; unknown stays unknown; provenance names inputs, verified hashes, metric registry and style with a SHA-256 fingerprint; no aggregate score.
- Informs: MG-502

### Round 3 candidate annotations source (MG-503)

**S891** Robert Sanderson, Paolo Ciccarese, Benjamin Young (editors), W3C (2017). *Web Annotation Data Model*. W3C Recommendation. No DOI; <https://www.w3.org/TR/annotation-model/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-503 research))

- Claim (Section 3.2 (Bodies and Targets), Section 3.3.1 (creator), Section 3.3.5 (Motivation and Purpose)): An annotation relates zero or more bodies to one or more targets without changing the target; its creator names the agent responsible, and its motivation records why it was made, including commenting, bookmarking and tagging.
- Method: Standards document (annotation data model).
- Limitations / opposing findings: A web data model; it prescribes no storage, privacy or music semantics, and no local-only behaviour.
- Provenance / licence: W3C document paraphrased; nothing copied.
- Design hypothesis: A candidate annotation is a separate record about the candidate (its target), created by the person, holding three motivations - a comment (note), a bookmark (favourite) and tags - so the candidate and its music never change.
- Alternatives: Store notes inside the content-addressed candidate record (rejected: changes its hash and the record); a free text file next to the song (rejected: not durable through the workspace service).
- Test: tests/core_standalone/candidate_annotations_check.cpp (candidate record and music unchanged; versions; filters); tests/workspace_qt/test_candidate_feedback_sqlite.cpp; tests/gui/test_candidate_annotation_panel.cpp
- Decision: MG-503: annotations are person-only versioned records (annotation blob + candidate.annotation event) about a candidate with note, favourite and tags; latest wins; nothing musical is written; never part of a role context.
- Informs: MG-503

### Round 3 preference feedback source (MG-504)

**S892** Paul Christiano, Jan Leike, Tom B. Brown, Miljan Martic, Shane Legg, Dario Amodei (2017). *Deep reinforcement learning from human preferences*. Advances in Neural Information Processing Systems 30 (NeurIPS 2017); arXiv:1706.03741. No DOI; <https://arxiv.org/abs/1706.03741>. Accessed 2026-12-01; verification: abstract (One read-only page fetch of the arXiv abstract page on 2026-12-01 (MG-504 research))

- Claim (Abstract): Non-expert people can give useful feedback by choosing which of two short behaviour segments is better; such pairwise judgements on a small fraction of examples were enough to learn complex tasks, keeping the human effort per judgement low.
- Method: Machine learning experiments with human and synthetic pairwise preference labels.
- Limitations / opposing findings: About training agents from preferences, not music, and not about interface design; this feature does not train any model and only borrows the claim that pairwise choices are an easy, informative form of feedback.
- Provenance / licence: Abstract paraphrased; nothing copied.
- Design hypothesis: After auditioning two alternatives of one part, choosing the preferred one (or no preference) with an optional reason is a low-effort judgement the person can repeat; the choices stay local and feed only the person's own ranking.
- Alternatives: Star ratings per candidate (rejected: absolute scales drift and are harder to give consistently); thumbs up/down per candidate (rejected: loses the comparison).
- Test: tests/core_standalone/preference_feedback_check.cpp (choices, summary equal to an independent fit, reset keeps music, local only); tests/workspace_qt/test_candidate_feedback_sqlite.cpp; tests/gui/test_preference_feedback_panel.cpp
- Decision: MG-504: person-only pairwise choices (first, second, no preference) with an optional one-line reason as append-only records; per-task reset records retire them while music stays; summary with the existing Bradley-Terry fit and its sufficiency label; never sent anywhere.
- Informs: MG-504

### Round 3 revision request source (MG-505)

**S893** Tongshuang Wu, Michael Terry, Carrie J. Cai (2022). *AI Chains: Transparent and Controllable Human-AI Interaction by Chaining Large Language Model Prompts*. CHI Conference on Human Factors in Computing Systems (CHI '22); arXiv:2110.01691. No DOI; <https://arxiv.org/abs/2110.01691>. Accessed 2026-12-01; verification: abstract (One read-only page fetch of the arXiv abstract page on 2026-12-01 (MG-505 research))

- Claim (Abstract): Breaking work with a language model into steps whose intermediate inputs and outputs people can inspect and edit improved outcomes and made the system feel more transparent and controllable in a 20-person study; people used the steps to set expectations and isolate problems.
- Method: System design and a within-subject user study (20 participants).
- Limitations / opposing findings: Text tasks with a general language model, not music; small study; this feature borrows only the principle of showing the exact intermediate data (the payload) before a request.
- Provenance / licence: Abstract paraphrased; nothing copied.
- Design hypothesis: Showing the person the exact minimized text a provider would receive (region notes, request, and only what they ticked), with its size and fingerprint, and refusing to send when it no longer matches, makes a request in words inspectable and controllable; the result is a separate candidate they can compare.
- Alternatives: Send the whole song with a hidden prompt (rejected: opaque and not minimized); apply provider output directly to the song (rejected: no review, violates explicit promotion).
- Test: tests/core_standalone/revision_request_check.cpp (payload minimization and explicit inclusion; changed payload refused; child of the same task and base); tests/gui/test_revision_request_panel.cpp (preview, consent, scripted sender)
- Decision: MG-505: revision requests are saved first (MG-456 correction request + revision.request), typed edits apply offline as a child candidate, requests in words show the exact payload and are sent only through the host's provider path after consent with a dispatch record first; no automatic resend of uncertain requests; the parent and base never change.
- Informs: MG-505

### Round 3 variant ranking source (MG-506)

**S894** Jaime Carbonell, Jade Goldstein (1998). *The Use of MMR, Diversity-Based Reranking for Reordering Documents and Producing Summaries*. Proceedings of the 21st Annual International ACM SIGIR Conference on Research and Development in Information Retrieval (SIGIR '98), pp. 335-336. DOI 10.1145/290941.291025; <https://doi.org/10.1145/290941.291025>. Accessed 2026-12-01; verification: full text (Read-only fetch of the authors' copy (cs.cmu.edu) on 2026-12-01 (MG-506 research); the ACM page refused automated access; PDF not stored in the repository)

- Claim (Section 2 (Maximal Marginal Relevance), the MMR definition and the discussion of the lambda parameter): Maximal marginal relevance builds a ranked list one item at a time, each time choosing the item that maximizes a weighted difference between its relevance and its highest similarity to the items already selected; the weight is user-tunable, one extreme giving the plain relevance order and the other a maximal-diversity order.
- Method: Method definition with a small pilot study (5 users) and summarization evaluation.
- Limitations / opposing findings: Defined for documents and passages with text similarity; the pilot study is tiny. Here the relevance is the person's chosen criteria and the similarity is the existing melodic-rhythmic fingerprint; no claim about how people perceive musical variety.
- Provenance / licence: Paper paraphrased; nothing copied.
- Design hypothesis: With a variety setting, a near-duplicate of a candidate already placed moves down by variety x similarity, so alternatives that differ appear earlier, and each row can state the penalty and the earlier position it resembles.
- Alternatives: Clustering then round-robin (rejected: harder to explain per position); no diversity (kept: variety 0 is the plain order).
- Test: tests/core_standalone/variant_ranking_check.cpp (penalty = variety x similarity, explanation names the earlier position, variety 0 equals relevance order); tests/gui/test_variant_ranking_panel.cpp
- Decision: MG-506: ranking by the person's chosen criteria (weighted mean of known values, unknowns listed), optional choices criterion, optional variety by maximal marginal relevance with the fingerprint similarity; deterministic tie-breaks, explanations and an inputs fingerprint; writes and approves nothing.
- Informs: MG-506

### Round 3 new user workflow source (MG-553)

**S932** Martin Kleppmann, Adam Wiggins, Peter van Hardenberg, Mark McGranaghan (Ink & Switch) (2019). *Local-first software: you own your data, in spite of the cloud*. Onward! 2019 (ACM SIGPLAN), pp. 154-178. DOI 10.1145/3359591.3359737; <https://www.inkandswitch.com/essay/local-first/>. Accessed 2026-12-01; verification: full text (One read-only fetch of the authors' web version on 2026-12-01 (MG-553 research); citation, the seven ideals and the note on optional servers were read.)

- Claim (Seven ideals for local-first software; note on the role of servers): Local-first software keeps the primary copy of the data on the person's device: work responds without waiting for a server, can be read and written offline, stays accessible if the vendor disappears, is private by default and remains under the person's control; servers may hold secondary copies but are not the source of truth or required for work.
- Method: Design essay with case studies and prototypes by an industrial research lab.
- Limitations / opposing findings: Argues for an architecture; it does not measure first-run behaviour of a desktop music application and much of it concerns sync and collaboration, which MidiGenesis does not offer.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: A first launch that works without any account, key or provider, and that stores the first song in a durable workspace on the person's computer before composing, keeps the song the person's from the first minute.
- Alternatives: Treat an unsaved in-memory song as acceptable at first launch (rejected: work is not durable until a manual save); require a provider sign-in at first launch (rejected: offline default).
- Test: task_success_harness journeys new_user and new_user_workspace; usability.new_user_record (acceptance no_credentials and workspace_before_compose)
- Decision: MG-553: the new-user journeys assert zero credential writes or prompts on both launch paths and a durable committed workspace before the first compose action on the workspace path; the default launch's missing in-app workspace creation is recorded as a gap owned by MG-448.
- Informs: MG-553

### Round 3 professional workflow source (MG-554)

**S933** Page Laubheimer (Nielsen Norman Group) (2020). *Flexibility and Efficiency of Use (Usability Heuristic #7)*. Nielsen Norman Group articles. No DOI; <https://www.nngroup.com/articles/flexibility-efficiency-heuristic/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-554 research); the heuristic, accelerators, customization and the caveats were read.)

- Claim (Multiple methods for one task; accelerators; caveats): A system should serve novices and experts: novices need guidance and labelled menus, experts need faster routes such as keyboard shortcuts; accelerators should be discoverable (for example shown next to the menu command) but stay out of a novice's way; shortcuts rely on memory, so efficiency-only design hurts learnability, and whether an accelerator pays off depends on task frequency and interaction cost.
- Method: Expert practitioner article.
- Limitations / opposing findings: General heuristic, no measurement of music editing; recommends deciding with evidence from one's own users, which scripted automation does not provide.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Scripting the expert path with the studio's accelerators and counting key chords apart from pointer clicks shows what the expert route costs compared with the novice journeys, without claiming that experts find it faster.
- Alternatives: Menu-only professional journey (rejected: that is the novice path); timing only (rejected: interaction counts are the stable measure).
- Test: task_success_harness journey professional; usability.professional_record
- Decision: MG-554: the professional journey uses Ctrl+2, X, Alt+Down and Up for layered edits and reports key chords separately from clicks; shared revision and active-track-only changes are checked per edit.
- Informs: MG-554

### Round 3 regression and CI evidence sources (MG-570)

**S940** Kitware (2026). *ctest(1) command-line reference*. CMake documentation (latest). No DOI; <https://cmake.org/cmake/help/latest/manual/ctest.1.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-570 research))

- Claim (Run Tests: -N, --show-only[=<format>]; --output-on-failure): The -N/--show-only option disables execution and lists the tests that would be run (human or json-v1 format); --output-on-failure prints a failing test's output.
- Method: Official tool documentation.
- Limitations / opposing findings: Describes the latest CMake; the local CMake 4.4 behaviour was checked by running it; the listing reflects configure-time registration only.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: The registered test set of a preset at a commit is obtained without building; comparing it with the names in the gate log detects tests that never ran.
- Alternatives: Count only the summary total (misses a swapped or dropped test); parse CMakeLists (misses globbed and conditional tests).
- Test: mg_repo_check gate-evidence selftest (CTest governance.gate_evidence_negative) (missing and extra test cases); ctest-list evidence in .autonomy/evidence/MG-570/
- Decision: MG-570: verify compares each gate test log with the ctest -N list of the same preset produced at the gated commit and refuses missing, extra or other-revision lists.
- Informs: MG-570

**S941** Kitware (2026). *SKIP_RETURN_CODE test property*. CMake documentation (latest). No DOI; <https://cmake.org/cmake/help/latest/prop_test/SKIP_RETURN_CODE.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-570 research))

- Claim (SKIP_RETURN_CODE (test property)): A test exiting with its SKIP_RETURN_CODE is marked Not Run instead of failed; timeouts and system-level failures still fail.
- Method: Official tool documentation.
- Limitations / opposing findings: Other skip mechanisms (SKIP_REGULAR_EXPRESSION, DISABLED) are separate properties; summary wording depends on the CTest version.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: A green summary can hide skipped tests, so any Not Run, skipped or disabled result must refuse the evidence.
- Alternatives: Trust the percentage line (rejected: skips are not failures there).
- Test: mg_repo_check gate-evidence selftest (CTest governance.gate_evidence_negative) (skipped, not run, disabled cases)
- Decision: MG-570: not-run, skipped, disabled, failed and timeout results on ctest result lines or in the summary list refuse the gate.
- Informs: MG-570

**S942** GitHub (2026). *gh run view*. GitHub CLI manual. No DOI; <https://cli.github.com/manual/gh_run_view>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-570 research))

- Claim (gh run view: options and JSON fields): gh run view shows a workflow run summary; --json exposes fields including databaseId, headSha, status, conclusion, jobs, url and workflowName; --log, --log-failed and --job select logs.
- Method: Official tool documentation.
- Limitations / opposing findings: Needs an authenticated gh; fields and job step names follow the workflow file; it reports what ran, it does not re-run anything.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Reading the run of the exact gated commit read-only gives a verifiable CI verdict without tokens in scripts.
- Alternatives: REST calls with a token in the script (credential handling); web scraping.
- Test: mg_repo_check gate-evidence selftest (CTest governance.gate_evidence_negative) (CI failure, other commit, in progress, job failed, test step missing, no run); live report in .autonomy/evidence/MG-570/
- Decision: MG-570: verify reads windows-ci for the gated commit with gh run list/view --json and refuses a missing, unfinished or unsuccessful run.
- Informs: MG-570

### Round 3 release and packaging sources (MG-579)

**S970** The Qt Company (2026). *Qt for Windows - Deployment*. Qt 6 documentation. No DOI; <https://doc.qt.io/qt-6/windows-deployment.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-579 research))

- Claim (The Windows Deployment Tool; Usage; Shared Libraries): windeployqt collects the Qt libraries, plugins and runtime dependencies of an executable by scanning it for its Qt dependencies; it copies the compiler runtime unless --no-compiler-runtime is given, and the page advises that end-user systems get the official Microsoft Visual C++ Redistributable rather than loose runtime DLLs from a developer machine.
- Method: Official documentation.
- Limitations / opposing findings: Does not list which plugins are selected or document --no-opengl-sw/--exclude-plugins (those come from windeployqt --help); describes the tool, not licensing.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Because deployment follows what is linked, the documented Qt module list must follow the build files; a checker comparing the two keeps the package description accurate.
- Alternatives: Maintain the module list by hand (drifts, as the MG-299 list did after MG-429); inspect a staged package (needs a rebuild).
- Test: scripts/release_docs_check.py --self-test (module missing, extra, wrong group, build gains a module); CTest governance.release_docs
- Decision: MG-579: docs/lab/engineering/release/packaging.md lists the Qt modules in shipped, optional and test-only groups checked against cmake/MidiGenesisQt.cmake, src/ and tests/ CMake files; the VC++ runtime note records the redistributable recommendation.
- Informs: MG-579

**S971** Microsoft (2026). *Redistribute Visual C++ Files*. Microsoft Learn (C++ documentation). No DOI; <https://learn.microsoft.com/en-us/cpp/windows/redistributing-visual-cpp-files>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-579 research))

- Claim (Install the redistributable packages; Install individual redistributable files): Distribution of the redistributable package, merge modules and individual runtime binaries is limited to licensed Visual Studio users; the redistributable package is recommended because it enables automatic updating of the libraries; installing the DLLs in the application-local folder is possible but not recommended for servicing reasons.
- Method: Official documentation.
- Limitations / opposing findings: General guidance; the binding permission list is the Visual Studio distributable-code page (S200); says nothing about this package's exact DLL set.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Recording the servicing caveat next to OD-2 lets the owner weigh app-local DLLs against shipping vc_redist.x64.exe before a release, without re-deciding OD-2 here.
- Alternatives: Ship vc_redist.x64.exe as a prerequisite (owner decision); merge modules (deprecated by Microsoft).
- Test: scripts/release_docs_check.py (OD-2 'verify, then ship' stated); review of docs/lab/engineering/release/packaging.md section 4
- Decision: MG-579: OD-2 stays verify-then-ship (app-local CRT DLLs); the packaging document records Microsoft's central-deployment recommendation as an owner option.
- Informs: MG-579

**S972** Microsoft (2026). *Windows Sandbox*. Microsoft Learn (Windows security documentation). No DOI; <https://learn.microsoft.com/en-us/windows/security/application-security/application-isolation/windows-sandbox/windows-sandbox-overview>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-579 research))

- Claim (Overview; Windows edition and licensing requirements): Windows Sandbox is a disposable, hypervisor-isolated desktop: each launch is a fresh Windows, host-installed software is not available inside, everything is discarded on close, networking is on by default but can be disabled by a configuration file, and it needs Windows Pro, Enterprise or Education.
- Method: Official documentation.
- Limitations / opposing findings: Not available on Windows Home; one instance at a time; a sandbox shares the host's Windows build, so it is not a different-version or different-language test.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: A pristine sandbox without developer tools is a cheap, manual clean-machine check of the ZIP that the owner can run when the Hyper-V script is not wanted.
- Alternatives: Hyper-V VM through scripts/owner/hyperv-clean-vm.ps1 (stronger: no network adapter, power-cut step); dev-host clean PATH (not a clean machine).
- Test: docs/lab/owner/owner-validation.md Windows Sandbox section; scripts/release_docs_check.py (owner-only rows owner-pending)
- Decision: MG-579: the packaging document lists Windows Sandbox (networking disabled) as a manual alternative clean-machine check, owner-pending, separate from automated evidence.
- Informs: MG-579
### Round 3 candidate decision sources (MG-507..MG-511)

**S900** Git project (living document). *git-branch: list, create, or delete branches*. Git reference manual (git-scm.com). No DOI; <https://git-scm.com/docs/git-branch>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-507 research); DESCRIPTION and OPTIONS (-f/--force) read.).

- Claim (DESCRIPTION; OPTIONS -f, --force): Creating a branch at a start point only adds a name for that commit: it does not switch to the branch or change HEAD or the working tree, and without --force an existing branch name is never changed.
- Limitations / opposing findings: Git branches name commits of text repositories; branch names are case-sensitive on most hosts, whereas MidiGenesis refuses names that differ only in ASCII case, and Git records no provenance of why a branch was made.
- Provenance / licence: Git documentation paraphrased; nothing copied.
- Design hypothesis: Branch creation that never moves the current line of work lets musicians keep alternatives without fear of losing the song as it stands.
- Alternatives: Copy the candidate content into a new version on the alternative (rejected: loses identity with the candidate); reuse an existing name by moving it (rejected: silent change).
- Test: core.candidate_branch_promotion_standalone; test_candidate_decisions_panel
- Decision: MG-507: keeping a selected candidate creates a new alternative whose head is the candidate version and changes nothing else (main token identical before and after); a colliding name is refused, never reused; the origin of the alternative is recorded with the candidate's content identity.
- Informs: MG-507

**S901** Apple Inc. (2015). *Logic Pro 10.1 Help: Create and save comps*. Logic Pro Help (help.apple.com). No DOI; <https://help.apple.com/logicpro/mac/10.1/en.lproj/lgcpb193382e.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-508 research); whole page read.).

- Claim (Create and save comps (Quick Swipe Comping; Duplicate Comp; Create New Comp)): With Quick Swipe Comping a musician drags across sections of takes to assemble one comp; selecting a section in one take deselects the same section in the others, and comps can be saved and named so earlier comps remain available.
- Limitations / opposing findings: Audio take folders only; the page does not say how unused takes are retained; MIDI candidate notes have identities and dependencies (tracks, chords) that audio takes do not.
- Provenance / licence: Apple documentation paraphrased; nothing copied.
- Design hypothesis: Section-wise selection from alternatives is a familiar studio idiom; showing the assembled result before committing prevents surprises.
- Alternatives: Note-by-note picking only (slow for whole sections); whole-candidate acceptance only (MG-388; too coarse).
- Test: core.selective_acceptance_standalone
- Decision: MG-508: the person accepts candidate material by track and bar range; the exact resulting version is previewed before anything is written and the candidate itself stays unchanged.
- Informs: MG-508

**S902** Git project (living document). *git-add: add file contents to the index (patch mode)*. Git reference manual (git-scm.com). No DOI; <https://git-scm.com/docs/git-add>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-508 research); OPTIONS --patch, INTERACTIVE MODE (patch) and EDITING PATCHES read.).

- Claim (OPTIONS -p/--patch; INTERACTIVE MODE (patch); EDITING PATCHES): Patch mode lets a person choose individual hunks to stage after reviewing them; only the staged state changes; the manual warns that some hand edits produce a patch that cannot be applied and that partial edits can create confusing staged states.
- Limitations / opposing findings: Text hunks have no musical dependencies; Git does not refuse semantically inconsistent partial staging, it only warns about edits that cannot apply.
- Provenance / licence: Git documentation paraphrased; nothing copied.
- Design hypothesis: Refusing unsafe partial patches up front is safer than letting a musician discover an inconsistent song later.
- Alternatives: Apply and warn (Git's approach for hand edits; rejected for musical consistency); silently widen the selection (rejected: changes more than chosen).
- Test: core.selective_acceptance_standalone
- Decision: MG-508: a partial acceptance is computed as an exact staged version and refused (with reasons) when it would be unsafe - a note taken without its new track, a move across the selection boundary, notes taken without the changed chord they were written against, conflicts or locked material - instead of being applied with a warning.
- Informs: MG-508

**S903** Maria Rosala (Nielsen Norman Group) (2020). *User Control and Freedom (Usability Heuristic #3)*. Nielsen Norman Group articles. No DOI; <https://www.nngroup.com/articles/user-control-and-freedom/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-509 research); all sections read.).

- Claim (Support Undo; Ensure Undo Is Discoverable; Allow Users to Easily Cancel an Action): People should be able to back out of unwanted states and recover from mistakes quickly; undo should exist, be discoverable and cover rapid successive actions, and cancel should be available at any point.
- Limitations / opposing findings: Practitioner guidance from web and app usability work, not a controlled study of music tools.
- Provenance / licence: Article paraphrased; nothing copied.
- Design hypothesis: A reversible rejection encourages musicians to triage candidates quickly without fear of losing one they later want.
- Alternatives: Delete on reject (rejected: irreversible); hide without a record (rejected: not durable or auditable).
- Test: core.candidate_rejection_standalone
- Decision: MG-509: rejecting a candidate only records a decision; the musical material stays, the rejection can be withdrawn (restore) at any time, and removal happens only through the explicit, previewed MG-389 cleanup.
- Informs: MG-509

**S904** J. Kunze, J. Littman, E. Madden, J. Scancella, C. Adams (2018). *RFC 8493: The BagIt File Packaging Format (V1.0)*. IETF RFC 8493 (Informational). DOI 10.17487/RFC8493; <https://www.rfc-editor.org/rfc/rfc8493>. Accessed 2026-12-01; verification: full text (One read-only page fetch on 2026-12-01 (MG-510 research); sections 2.1.3, 2.2.1, 2.4 and 3 read.).

- Claim (2.1.3 Payload Manifest; 2.2.1 Tag Manifest; 2.4 Checksum Algorithms; 3 Complete and Valid Bags): A package lists every payload file exactly once in a manifest with a checksum (SHA-256 and SHA-512 must be supported); a package is complete when every listed file exists and valid when every checksum verifies.
- Limitations / opposing findings: BagIt prescribes a directory layout and tag files that the MidiGenesis export does not adopt; only the manifest-with-digests and completeness ideas are used.
- Provenance / licence: IETF RFC paraphrased; nothing copied.
- Design hypothesis: A manifest with per-file digests ties an exported file to the exact version it came from and makes tampering or mix-ups detectable.
- Alternatives: Embed identities in MIDI meta events only (not verifiable for WAV); no manifest (rejected: no provenance).
- Test: core.candidate_export_standalone
- Decision: MG-510: every candidate export writes a manifest naming the workspace, version, branch, candidate and content identities and the SHA-256 of every exported file; verification recomputes the digests.
- Informs: MG-510

**S905** Microsoft (2025 (page updated 2025-07-01)). *CreateHardLinkW function (winbase.h)*. Microsoft Learn, Win32 API reference. No DOI; <https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-createhardlinkw>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-510 research); Parameters, Return value and Remarks read.).

- Claim (Parameters (lpFileName); Remarks; supported technologies table): A hard link is a new directory entry (lpFileName names the new file) for an existing file on the same volume; supported on NTFS for files only; not supported by ReFS or some SMB configurations.
- Limitations / opposing findings: The page does not state the exact error for an existing lpFileName (verified by test on the build host instead); hard links need the same volume and NTFS, so a fallback is needed elsewhere.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied.
- Design hypothesis: Publishing a finished file under a new name without a replace path guarantees an export never overwrites an existing file.
- Alternatives: Check-then-write (race window); MoveFileEx without replace flag (Win32-only in core).
- Test: core.candidate_export_standalone
- Decision: MG-510: an export file is written completely to a temporary name and then linked to its final name, which fails rather than replaces when the name exists; where hard links are unavailable a checked rename is used and its small race window is documented.
- Informs: MG-510

**S906** Ben Shneiderman (2020). *Human-Centered Artificial Intelligence: Reliable, Safe & Trustworthy*. arXiv:2002.04087 [cs.HC] (UMD HCIL-2020-01). No DOI; <https://arxiv.org/abs/2002.04087>. Accessed 2026-12-01; verification: abstract (One read-only page fetch on 2026-12-01 (MG-511 research); arXiv abstract page read; the journal version was not retrievable (403).).

- Claim (Abstract): Designs can combine high human control with high automation; the framework argues this yields reliable, safe and trustworthy systems that support people's self-efficacy, creativity and responsibility.
- Limitations / opposing findings: Conceptual framework, not an empirical study; only the abstract was verified.
- Provenance / licence: Abstract paraphrased; nothing copied.
- Design hypothesis: Keeping automation high (many candidates) while the person retains every decision supports creative ownership.
- Alternatives: Automatic promotion of the best-ranked candidate (rejected: removes control).
- Test: test_comparison_journey_sqlite
- Decision: MG-511: the comparison journey keeps every candidate, approval and preference under the person's control across restart: assistants only propose, the person promotes or accepts, and nothing is sent on reopen.
- Informs: MG-511

### Round 3 fault-injection sources (MG-558..MG-562)

**S910** Microsoft (2025). *Terminating a Process (Win32 apps)*. Microsoft Learn, Win32 processes and threads documentation. No DOI; <https://learn.microsoft.com/en-us/windows/win32/procthread/terminating-a-process>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-558 research); introduction and 'How Processes are Terminated' read.).

- Claim (Terminating a Process (introduction); How Processes are Terminated): A process ended with TerminateProcess has all its threads stopped at once without running further code: termination handlers do not run and attached DLLs receive no detach notification, unlike ExitProcess; kernel objects are closed and the process object becomes signalled.
- Method: Vendor reference documentation.
- Limitations / opposing findings: Describes process termination only; it says nothing about data the operating system or the drive still holds in caches, so a terminated process is not a model of a power cut.
- Provenance / licence: Microsoft documentation paraphrased; nothing copied.
- Design hypothesis: If no code of the killed program can run after the point, anything found after reopening was durable at that point.
- Alternatives: Graceful exit (rejected: runs clean-up code); in-process simulated restart (rejected: the process does not die); debugger breaks (rejected: not reproducible in CTest).
- Test: test_crash_before_dispatch; test_crash_after_dispatch; test_crash_after_candidate; test_crash_during_approval; test_crash_during_manual_edit
- Decision: MG-558..MG-562: crash points are produced by TerminateProcess (QProcess::kill or the helper terminating itself) so that no destructor, close, flush or atexit code of the killed program can write after the acknowledged point; evidence is labelled process-kill simulation.
- Informs: MG-558, MG-559, MG-560, MG-561, MG-562
**S911** George Candea; Armando Fox (2003). *Crash-Only Software*. 9th Workshop on Hot Topics in Operating Systems (HotOS IX), USENIX. No DOI; <https://www.usenix.org/conference/hotos-ix/crash-only-software>. Accessed 2026-12-01; verification: abstract (USENIX paper page with abstract, read-only fetch on 2026-12-01 (MG-558 research); PDF not downloaded.).

- Claim (Abstract): Crash-only software stops only by crashing and starts only by running recovery, so the recovery path is the ordinary startup path and is exercised constantly; this is argued to give more reliable code and faster recovery.
- Method: Position paper with design argument for Internet services.
- Limitations / opposing findings: Position paper, abstract-level verification; Internet services rather than a desktop editor; does not measure desktop crash recovery.
- Provenance / licence: Copyrighted paper; citation and own-words paraphrase only.
- Design hypothesis: Testing the real startup path after a kill finds recovery defects that a dedicated recovery function test would miss.
- Alternatives: Call the core recovery function directly (kept as an inner check only).
- Test: test_crash_before_dispatch (reopenInStudio); test_crash_after_dispatch; test_crash_after_candidate
- Decision: MG-558..MG-562: every crash test reopens the song through the studio's ordinary startup (StudioDocument::attachWorkspace with its scan and default Recover), not through a separate test-only recovery routine.
- Informs: MG-558, MG-559, MG-560
**S912** Mai Zheng; Joseph Tucek; Dachuan Huang; Feng Qin; Mark Lillibridge; Elizabeth S. Yang; Bill W. Zhao; Shashank Singh (2014). *Torturing Databases for Fun and Profit*. 11th USENIX Symposium on Operating Systems Design and Implementation (OSDI '14). No DOI; <https://www.usenix.org/conference/osdi14/technical-sessions/presentation/zheng_mai>. Accessed 2026-12-01; verification: abstract (USENIX presentation page with abstract, read-only fetch on 2026-12-01 (MG-558 research); PDF not downloaded.).

- Claim (Abstract): A framework that injects simulated power faults under ACID-exercising workloads found erroneous behaviour in all eight databases it tested, including reproducible data loss in commercial systems.
- Method: Record/replay power-fault injection with ranked fault points and multi-layer tracing.
- Limitations / opposing findings: Power faults at the block-device level; MidiGenesis tests kill processes only and cannot reproduce such faults; the tested systems and versions differ from the SQLite build used here.
- Provenance / licence: Copyrighted paper; citation and own-words paraphrase only.
- Design hypothesis: Durability claims hold only for the fault model that was actually injected; naming the model prevents overclaiming.
- Alternatives: Claim crash safety from process kills alone (rejected: different fault model).
- Test: test_crash_during_approval (every statement of the approval transaction); test_crash_during_manual_edit
- Decision: MG-558..MG-562: the evidence states that a process kill is not a power fault; the hardware power cut stays an owner step (MG-351). Each fault test enumerates its kill points systematically and each has a sensitivity check so a silent loss cannot pass.
- Informs: MG-558, MG-561, MG-562
**S913** C. Mohan; Don Haderle; Bruce Lindsay; Hamid Pirahesh; Peter Schwarz (1992). *ARIES: A Transaction Recovery Method Supporting Fine-Granularity Locking and Partial Rollbacks Using Write-Ahead Logging*. ACM Transactions on Database Systems 17(1), pp. 94-162. DOI 10.1145/128765.128770; <https://doi.org/10.1145/128765.128770>. Accessed 2026-12-01; verification: bibliographic record (Crossref metadata for the DOI read on 2026-12-01 (MG-561 research); publisher page refused automated access; full text not read.).

- Claim (Title and bibliographic record (write-ahead logging, transaction recovery)): The paper defines a write-ahead-logging recovery method in which a transaction's effects are either completely redone or completely undone after a crash, so recovery never exposes a partly applied transaction.
- Method: Recovery algorithm design for database systems.
- Limitations / opposing findings: Bibliographic verification only; MidiGenesis relies on SQLite's own journal rather than implementing ARIES; the claim is used only as the all-or-nothing oracle for a committed approval.
- Provenance / licence: Bibliographic citation; nothing copied.
- Design hypothesis: Checking the all-or-nothing outcome at every statement boundary is the observable form of transaction atomicity.
- Alternatives: Check only before and after the commit (rejected: misses partial states inside the transaction).
- Test: test_crash_during_approval
- Decision: MG-561: after a kill at any statement of the approval transaction the reopened song shows either the old head with the candidate still waiting or the new head with the decision recorded, never a mixture; an acknowledged approval is never lost.
- Informs: MG-561
### Round 3 disk full and access failure source (MG-563)

**S920** Microsoft (2025). *How AccessCheck Works*. Microsoft Learn, Win32 security and identity documentation. No DOI; <https://learn.microsoft.com/en-us/windows/win32/secauthz/how-dacls-control-access-to-an-object>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-563 research))

- Claim (DACLs (sequence of ACE evaluation and the Thread A / Thread B example)): The system examines the ACEs of an object's DACL in order and stops at the first access-denied ACE that denies any requested right to a trustee in the thread's token, or when allowed ACEs grant all requested rights; otherwise access is implicitly denied, so ACE order matters.
- Method: Official platform documentation.
- Limitations / opposing findings: Describes the access check generally; does not cover the SQLite engine's behaviour when a write is denied (read-only fallback) or privileges such as backup that bypass checks.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: An explicit deny ACE for the current user placed first in a temporary file's DACL produces a real 'permission denied' for writes (and, on a folder, for creating the journal file) without other accounts or administrator rights, and the owner can always restore the original DACL.
- Alternatives: Running the test as another user (rejected: credentials); only the read-only attribute (kept, but it is not an access-control check).
- Test: tests/workspace_qt/test_fault_disk_access.cpp (permissionFaults)
- Decision: MG-563: permission faults are produced for real with the read-only attribute and explicit deny ACEs on the song file and its folder inside a test temporary folder, always undone; each must give a typed refusal with nothing written and never a 'saved' indicator.
- Informs: MG-563

### Round 3 corruption recovery source (MG-564)

**S921** SQLite project (2025). *Database File Format (section 4, The Write-Ahead Log)*. SQLite documentation. No DOI; <https://www.sqlite.org/fileformat2.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-564 research))

- Claim (4.1 WAL File Format; 4.2 Checksum Algorithm; 4.5 Reader Algorithm): A write-ahead log frame is valid only if its two salt values match the log header and its cumulative checksum, computed over the header and every frame up to it, matches; a frame whose page-count field is non-zero is a commit frame, and readers use a page only from the last valid frame that is or is followed by a commit frame.
- Method: Official file format specification.
- Limitations / opposing findings: The page does not spell out the exact scan-stop logic of recovery (left to the WAL-index document); the cumulative checksum implies that frames after the first invalid one cannot validate. Says nothing about application-level records.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Reopening a song whose journal was cut short or partly damaged lands exactly on the last fully written commit, which is an acknowledged version, with exactly the history before it.
- Alternatives: Killing a writer process mid-commit (covered by MG-351 and MG-558..562); trusting recovery without checking the landing version (rejected).
- Test: tests/workspace_qt/test_fault_corruption.cpp (incompleteJournal: every frame boundary, every mid-frame cut, three damaged frames)
- Decision: MG-564: interrupted journals are reproduced by copying the song file and its journal while open, then cutting or damaging the journal copy; every case must recover to an acknowledged version with its exact history and a clean integrity check.
- Informs: MG-564

### Round 3 concurrent edit race sources (MG-565)

**S922** Madanlal Musuvathi, Shaz Qadeer, Thomas Ball, Gerard Basler, Piramanayagam Arumuga Nainar, Iulian Neamtiu (2008). *Finding and Reproducing Heisenbugs in Concurrent Programs*. 8th USENIX Symposium on Operating Systems Design and Implementation (OSDI '08), pp. 267-280. No DOI; <https://www.usenix.org/conference/osdi-08/finding-and-reproducing-heisenbugs-concurrent-programs>. Accessed 2026-12-01; verification: full text (Read-only fetch of the USENIX page and the paper's first page (abstract and introduction) on 2026-12-01 (MG-565 research))

- Claim (Abstract; section 1 Introduction): Taking control of thread scheduling and systematically enumerating interleavings finds concurrency errors that stress testing misses and reproduces each erroneous interleaving exactly, without raising thread counts to provoke races.
- Method: Tool paper with evaluation on large code bases.
- Limitations / opposing findings: Only the abstract and introduction were read; the tool controls Win32 scheduling directly, which this project does not; preemption bounding is not used here.
- Provenance / licence: Paraphrased; nothing copied.
- Design hypothesis: Enumerating every interleaving of the person's and the assistant's steps on the single writer queue, each on a fresh copy of the song, checks the stale-approval rule deterministically and reproducibly.
- Alternatives: Random stress only (kept as a complement, rejected as the sole method).
- Test: tests/workspace_qt/test_fault_edit_race.cpp (everyInterleaving)
- Decision: MG-565: all 21 interleavings of the two step sequences, with disjoint and colliding edits, are run deterministically.
- Informs: MG-565

**S923** Sebastian Burckhardt, Pravesh Kothari, Madanlal Musuvathi, Santosh Nagarakatte (2010). *A Randomized Scheduler with Probabilistic Guarantees of Finding Bugs*. Microsoft Research technical report MSR-TR-2010-3 (also ASPLOS 2010). No DOI; <https://www.microsoft.com/en-us/research/publication/a-randomized-scheduler-with-probabilistic-guarantees-of-finding-bugs/>. Accessed 2026-12-01; verification: abstract (Read-only fetch of the Microsoft Research publication page (abstract) on 2026-12-01 (MG-565 research))

- Claim (Abstract): With a bug's depth defined as the number of ordering constraints needed to trigger it, a randomized priority scheduler finds a depth-d bug in one run with n threads and k steps with probability at least 1/(n k^(d-1)); many common bugs have small depth.
- Method: Algorithm with a probabilistic guarantee and an empirical evaluation.
- Limitations / opposing findings: Abstract only; this project uses seeded random delays with real threads rather than the priority scheduler, so the bound does not transfer exactly.
- Provenance / licence: Paraphrased; nothing copied.
- Design hypothesis: Seeded randomized runs with real threads complement the exhaustive two-actor enumeration; recorded seeds make every failing run reproducible.
- Alternatives: Unseeded stress (rejected: not reproducible).
- Test: tests/workspace_qt/test_fault_edit_race.cpp (randomizedThreads, seeds printed)
- Decision: MG-565: 40 randomized runs with real threads and recorded seeds follow the deterministic enumeration.
- Informs: MG-565

### Round 3 provider consent and privacy race source (MG-566)

**S924** European Parliament and Council of the European Union (2016). *Regulation (EU) 2016/679 (General Data Protection Regulation), Article 7(3) and Article 5(1)(c)*. Official Journal of the European Union, L 119. No DOI; <https://eur-lex.europa.eu/eli/reg/2016/679/oj/eng>. Accessed 2026-12-01; verification: full text (Read-only fetches on 2026-12-01 (MG-566 research): the EUR-Lex page returned no text to the fetcher, so Article 7 was read from the gdpr-info.eu reproduction)

- Claim (Article 7(3); Article 5(1)(c)): Consent may be withdrawn at any time; withdrawal does not affect the lawfulness of processing based on consent before it, and withdrawing must be as easy as giving consent. Article 5(1)(c) requires data to be adequate, relevant and limited to what is necessary.
- Method: Primary legal text.
- Limitations / opposing findings: Read through an unofficial reproduction; no legal compliance claim is made; musical prompts are usually not personal data. Used as a design principle only.
- Provenance / licence: Paraphrased; nothing copied.
- Design hypothesis: After the person revokes consent nothing new is sent (queued requests refused before the transport, the running one cancelled), results completed before the revocation stay stored, and requests carry only the minimized, redacted payload.
- Alternatives: Discarding completed results on revocation (rejected: destroys the person's work); keeping queued requests alive until restart (rejected).
- Test: tests/qt/test_fault_consent_race.cpp
- Decision: MG-566: revocation stops every new transmission at once, keeps completed results, survives restart (the persistent grant is gone), and the transmitted body equals the minimized preview.
- Informs: MG-566

### Round 3 archive portability source (MG-567)

**S925** SQLite project (2025). *Single File Database*. SQLite documentation. No DOI; <https://www.sqlite.org/onefile.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-567 research))

- Claim (Single File Database (whole page)): An SQLite database is a single ordinary disk file whose format is cross-platform: it can be copied between 32-bit and 64-bit machines and between big-endian and little-endian architectures; journal files exist only during transactions.
- Method: Official documentation.
- Limitations / opposing findings: Does not cover application-level dependencies (paths, keys, encrypted columns) inside the file; no second Windows machine or account was used.
- Provenance / licence: Paraphrased; nothing copied.
- Design hypothesis: A song archive whose snapshot carries no absolute paths, keys or DPAPI-protected content opens unchanged in another folder, process and user profile, so it is portable to another machine.
- Alternatives: Copying the live workspace folder (rejected: journal side files, paths).
- Test: tests/qt/test_fault_archive_portability.cpp
- Decision: MG-567: the archive is imported by a separate process with another user profile into a path with spaces and non-ASCII characters; the canonical state must be byte-identical; no transcript, key text or source path may travel.
- Informs: MG-567

### Round 4 AI-first onboarding research sources (MG-583)

**S990** Anthropic (2026). *List Models (Claude API reference)*. Claude Platform documentation (API reference). No DOI; <https://platform.claude.com/docs/en/api/models/list>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-583 research))

- Claim (GET /v1/models: description; Query parameters (lifecycle, limit); Returns (ModelInfo fields)): The models list returns available models with the most recently released first; each entry has id, display_name, created_at, lifecycle (active, deprecated, retired; retired only when requested), line (for example opus; not to be inferred from the id; may be null), max_input_tokens, max_tokens and a capabilities object (effort levels, thinking types, structured outputs, image and PDF input, batch).
- Method: Official API reference.
- Limitations / opposing findings: Reference page only; no live response inspected (no provider call in research); example values on the page are illustrative; fields may be null and the API version can add fields.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Validating a pasted key with the model list costs nothing and also yields everything needed to choose the newest Opus and its limits automatically.
- Alternatives: Hard-coded model ID and limits (rejected: stale when models change); a test generation call (rejected: billable).
- Test: scripts/round4_research_check.py --feature MG-583 (CTest docs.round4_research_mg583); MG-587/MG-588 fake-server fixtures
- Decision: MG-583 R4-D05, R4-D06, R4-D07, R4-D24: key validation by listing models; newest active Opus by line and lifecycle; parameters from max_input_tokens/max_tokens; lifecycle changes announced.
- Informs: MG-583, MG-587, MG-588, MG-590, MG-591

**S991** Anthropic (2026). *Get a Model (Claude API reference)*. Claude Platform documentation (API reference). No DOI; <https://platform.claude.com/docs/en/api/models/retrieve>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-583 research))

- Claim (GET /v1/models/{model_id}: description; Path parameters; Returns): Get a Model returns the same model object for a model ID or alias and can resolve an alias to a model ID; lifecycle, deprecated_at and retires_at describe retirement, and a retired model fails inference.
- Method: Official API reference.
- Limitations / opposing findings: Reference page only; no live call; retirement dates can be revised before retirement as the page notes.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Re-reading the selected model's lifecycle lets the app announce deprecation instead of failing at generation time.
- Alternatives: Rely on errors at generation time (rejected: surprise failure).
- Test: scripts/round4_research_check.py --feature MG-583 (CTest docs.round4_research_mg583); MG-588 deprecated-model fixture
- Decision: MG-583 R4-D06, R4-D24: alias resolution and lifecycle-based announcement.
- Informs: MG-583, MG-588, MG-590

**S992** Anthropic (2026). *Context windows (Claude Platform documentation)*. Claude Platform documentation (Build with Claude). No DOI; <https://platform.claude.com/docs/en/build-with-claude/context-windows>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-583 research))

- Claim (How the context window works; Context window sizes by model; Context window overflow behavior): Everything in a request counts toward the context window, including tool definitions and the generated output with thinking; input above the window is refused with HTTP 400; on Claude 4.5 and newer, input plus max_tokens above the window is accepted and generation stops with model_context_window_exceeded; token counting estimates usage before sending.
- Method: Official documentation.
- Limitations / opposing findings: Sizes per model change with new releases; the page states sizes for current models only; behaviour differs for earlier models.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Budgeting input from max_input_tokens minus max_tokens and counting before sending avoids refused or truncated requests.
- Alternatives: Send and react to errors (rejected: wasted cost and confusing failures).
- Test: scripts/round4_research_check.py --feature MG-583 (CTest docs.round4_research_mg583); MG-588 over-length and stop-reason fixtures
- Decision: MG-583 R4-D07, R4-D08: input budget and local refusal of over-long input; truncation shown as such.
- Informs: MG-583, MG-588, MG-590

**S993** Anthropic (2026). *Effort (Claude Platform documentation)*. Claude Platform documentation (Build with Claude). No DOI; <https://platform.claude.com/docs/en/build-with-claude/effort>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-583 research))

- Claim (Set the effort level; How effort works (Effort levels table); Recommended effort levels; Best practices): output_config.effort takes low, medium, high, xhigh or max; omitting it applies the model's default (medium on the newest Opus, high on most others); not every model supports every level; at high effort and above a large max_tokens is advised because it caps thinking plus response text; the page recommends evaluating levels on one's own tasks.
- Method: Official documentation.
- Limitations / opposing findings: Defaults and supported levels are model-specific and change with releases; the recommendation to run evaluations conflicts with a fully automatic choice, which is therefore a documented default, not an optimum.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Choosing effort per task profile from the model's supported levels, or omitting it for the model default, gives automatic parameters without invalid requests.
- Alternatives: Always max (rejected: cost and latency); a user-facing effort control on the connect screen (rejected by OD-R4-2; may live in advanced settings).
- Test: scripts/round4_research_check.py --feature MG-583 (CTest docs.round4_research_mg583); MG-588 fixture without effort support
- Decision: MG-583 R4-D07: effort limited to supported levels or omitted; conflict recorded.
- Informs: MG-583, MG-588

**S994** LM Studio (Element Labs) (2026). *LM Studio REST API: List models (GET /api/v1/models)*. LM Studio developer documentation. No DOI; <https://lmstudio.ai/docs/developer/rest/list>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-583 research))

- Claim (Response fields (type, key, display_name, max_context_length, format, loaded_instances with config context_length)): GET /api/v1/models lists the LLMs, embedding and other models on the machine with type, key, display name, format, max_context_length and loaded_instances; an empty loaded_instances list means the model is not loaded, and each loaded instance's config gives the context_length it was loaded with.
- Method: Official documentation.
- Limitations / opposing findings: Reference page only; no local call made in research; the REST API is versioned separately from the OpenAI-compatible endpoints and may change; the page states no default port.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Treating a model as usable only when it has a loaded instance, and using that instance's context length, prevents offering a local model that cannot answer or overrunning its loaded context.
- Alternatives: OpenAI-compatible /v1/models only (rejected: no loaded state or loaded context length).
- Test: scripts/round4_research_check.py --feature MG-583 (CTest docs.round4_research_mg583); MG-589 fake local server fixtures
- Decision: MG-583 R4-D09: LM Studio detection and context budget from the loaded instance.
- Informs: MG-583, MG-589

**S995** Microsoft (Visual Studio Code) (2026). *Command Palette (VS Code extension UX guidelines)*. Visual Studio Code extension API documentation. No DOI; <https://code.visualstudio.com/api/ux-guidelines/command-palette>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-583 research))

- Claim (Command Palette guideline: Do and Don't lists): Commands in the palette should have clear names, be grouped under a shared category, carry keyboard shortcuts where sensible, avoid emoji in names and not override existing shortcuts.
- Method: Official design guidance.
- Limitations / opposing findings: Written for VS Code extension authors; no evidence base is cited on the page.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Category prefixes and plain names make the palette scannable and shortcuts stable.
- Alternatives: Free-form command names (rejected: hard to scan).
- Test: scripts/round4_research_check.py --feature MG-583 (CTest docs.round4_research_mg583); MG-598 palette completeness test
- Decision: MG-583 R4-D15: category prefix, plain names, no shortcut override.
- Informs: MG-583, MG-598

**S996** Microsoft (Visual Studio Code) (2026). *Walkthroughs (VS Code extension UX guidelines)*. Visual Studio Code extension API documentation. No DOI; <https://code.visualstudio.com/api/ux-guidelines/walkthroughs>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-583 research))

- Claim (Walkthroughs: description; Do and Don't lists): Walkthroughs are short multi-step getting-started checklists; each step should offer an action whose label starts with a verb; too many steps or several walkthroughs are discouraged.
- Method: Official design guidance.
- Limitations / opposing findings: Extension-author guidance; no step limit or evidence given.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: An opt-in tour of a few action steps teaches by doing without blocking first use.
- Alternatives: Multi-page startup tutorial (rejected by S1000/S1001).
- Test: scripts/round4_research_check.py --feature MG-583 (CTest docs.round4_research_mg583); MG-603 tour test
- Decision: MG-583 R4-D02: opt-in tour of a few action steps.
- Informs: MG-583, MG-599, MG-603

**S997** Microsoft (Visual Studio Code) (2026). *Views (VS Code extension UX guidelines), including Welcome views*. Visual Studio Code extension API documentation. No DOI; <https://code.visualstudio.com/api/ux-guidelines/views>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-583 research))

- Claim (Views; View containers; The Panel; Welcome views (Do and Don't)): Views live in containers that users can move; authors should keep views few, give each an icon and short name and not duplicate functionality; welcome views appear when a view is empty, prefer links, keep buttons for primary actions, use specific link text, stay short and avoid promotion.
- Method: Official design guidance.
- Limitations / opposing findings: Extension-author guidance for one editor; no evidence base cited.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: An empty panel that says what it is for and offers one primary action turns a blank area into a next step.
- Alternatives: Blank panels (rejected: no pathway); full tutorial inside each panel (rejected: noise).
- Test: scripts/round4_research_check.py --feature MG-583 (CTest docs.round4_research_mg583); MG-599 empty-state test
- Decision: MG-583 R4-D13, R4-D19, R4-D20: few named panels, help per panel, guided empty states.
- Informs: MG-583, MG-584, MG-597, MG-599, MG-605

**S998** Microsoft (Visual Studio Code) (2026). *User interface (Visual Studio Code documentation)*. Visual Studio Code documentation. No DOI; <https://code.visualstudio.com/docs/getstarted/userinterface>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-583 research))

- Claim (Basic layout; Command Palette; Views): VS Code arranges the activity bar, primary and secondary side bars and a panel; the Command Palette (Ctrl+Shift+P) gives keyboard access to nearly every function and shows shortcuts; any view can be opened by name and shown, hidden or reordered.
- Method: Official product documentation.
- Limitations / opposing findings: Describes one code editor; layout conventions of DAWs differ.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: A palette over all commands with visible shortcuts and open-by-name panels makes every function findable without menus.
- Alternatives: Menu-only discovery (rejected by OD-R4-4).
- Test: scripts/round4_research_check.py --feature MG-583 (CTest docs.round4_research_mg583); MG-598 palette tests
- Decision: MG-583 R4-D13, R4-D15, R4-D16, R4-D17: palette with shortcuts and panel entries.
- Informs: MG-583, MG-584, MG-597, MG-598

**S999** Microsoft (Visual Studio Code) (2026). *Custom layout (Visual Studio Code documentation)*. Visual Studio Code documentation. No DOI; <https://code.visualstudio.com/docs/configure/custom-layout>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-583 research))

- Claim (Moving views and panels; Panel alignment; Maximize panel size; Resetting the layout (Reset View Locations)): Views and panels can be moved by drag or by keyboard commands, the panel can be maximised, and a single command resets every view to its default location.
- Method: Official product documentation.
- Limitations / opposing findings: One editor's layout model; MidiGenesis anchors panels instead of free docking.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Anchored areas plus a reset command keep panels findable even after changes.
- Alternatives: Free floating docks without reset (rejected: panels get lost).
- Test: scripts/round4_research_check.py --feature MG-583 (CTest docs.round4_research_mg583); MG-596 reset-layout test
- Decision: MG-583 R4-D12, R4-D14: anchored panel areas and Reset layout.
- Informs: MG-583, MG-584, MG-596, MG-597

**S1000** Page Laubheimer (Nielsen Norman Group) (2023). *Onboarding Tutorials vs. Contextual Help*. Nielsen Norman Group articles. No DOI; <https://www.nngroup.com/articles/onboarding-tutorials/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-583 research))

- Claim (Tutorials: Disruptive, Often Skipped, and Easily Forgotten; Why Tutorials Don't Work; What Works: Pull Revelations; Guidelines): Push tutorials interrupt people who want to start (the paradox of the active user), are often skipped and forgotten and do not reliably improve performance; pull revelations shown when the person reaches a feature work better, should be easy to dismiss and recall, and walkthroughs suit genuinely novel interactions.
- Method: Practitioner research article (NN/g).
- Limitations / opposing findings: Practitioner research, mostly mobile and web apps; not peer-reviewed; populations not MidiGenesis users.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Contextual, dismissible help at first use teaches more than a startup tutorial for an AI MIDI studio.
- Alternatives: Mandatory first-run tutorial (rejected).
- Test: scripts/round4_research_check.py --feature MG-583 (CTest docs.round4_research_mg583); MG-603 and MG-599 tests
- Decision: MG-583 R4-D02, R4-D19: pull-style help, opt-in tour.
- Informs: MG-583, MG-599, MG-603, MG-605

**S1001** Alita Kendrick (Nielsen Norman Group) (2020). *Mobile-App Onboarding: An Analysis of Components and Techniques*. Nielsen Norman Group articles. No DOI; <https://www.nngroup.com/articles/mobile-app-onboarding/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-583 research))

- Claim (Skip Onboarding Whenever Possible; When Does a Mobile App Need Onboarding?; Onboarding components (feature promotion, customization, instructions)): Onboarding should be skipped when the interface can stand alone because it adds interaction cost and the authors' research found tutorials did not improve task performance; when needed it should be short, focused on unfamiliar parts and skippable; content customization can come early, appearance choices later.
- Method: Practitioner research article (NN/g).
- Limitations / opposing findings: Mobile apps; practitioner research, not peer-reviewed.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: A start screen with two clear choices and no setup wizard serves first-time and returning users.
- Alternatives: Setup wizard at first launch (rejected).
- Test: scripts/round4_research_check.py --feature MG-583 (CTest docs.round4_research_mg583); MG-606 zero-setup journey
- Decision: MG-583 R4-D01: no blocking setup.
- Informs: MG-583, MG-586, MG-606

**S1002** Google People + AI Research (PAIR) (2021). *Errors + Graceful Failure (People + AI Guidebook)*. People + AI Guidebook. No DOI; <https://pair.withgoogle.com/chapter/errors-failing/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-583 research))

- Claim (Define errors and failure; Identify error sources; Provide paths forward): AI systems fail in user, system and context errors and failstates; every failure should offer a path forward, return control to the person with the context needed, and be communicated honestly and humbly.
- Method: Industry design guidance (Google PAIR).
- Limitations / opposing findings: Guidance, not empirical results; written for consumer AI products; the publication year is that of the guidebook's current edition as shown on the site and may differ per chapter.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Naming the cause and offering the offline alternative in every AI failure keeps the person working and trusting the tool.
- Alternatives: Generic error dialogs (rejected); silent fallback (rejected by project rules).
- Test: scripts/round4_research_check.py --feature MG-583 (CTest docs.round4_research_mg583); MG-590 fault-injection matrix
- Decision: MG-583 R4-D21, R4-D22, R4-D23: announced fallback and actionable error classes.
- Informs: MG-583, MG-586, MG-590, MG-592, MG-595

**S1003** Apple (2026). *Onboarding (Apple Human Interface Guidelines)*. Apple Human Interface Guidelines. No DOI; <https://developer.apple.com/design/human-interface-guidelines/onboarding>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-583 research))

- Claim (Best practices; Additional requests (postpone nonessential setup; request permissions at the right time)): Onboarding should teach by doing, prefer short contextual tips to one long walkthrough, keep required onboarding brief, make tutorials optional and not repeat a skipped one, postpone nonessential setup behind sensible defaults, and request permissions when the feature that needs them is first used unless the app cannot work without them.
- Method: Official design guidance (read through the page's documentation JSON at developer.apple.com because the HTML page renders with JavaScript).
- Limitations / opposing findings: Apple platform guidance; sign-in is not covered on the page; no evidence base cited.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Asking for AI consent and a key at first AI use, with offline defaults, removes setup from first launch.
- Alternatives: Ask for consent and key at first launch (rejected: MidiGenesis works offline).
- Test: scripts/round4_research_check.py --feature MG-583 (CTest docs.round4_research_mg583); MG-585 probe and MG-606 journey
- Decision: MG-583 R4-D01, R4-D02, R4-D03: deferred setup, optional tour, consent at first AI use.
- Informs: MG-583, MG-585, MG-586, MG-599, MG-603, MG-606

**S1004** Microsoft (2026). *Tab View (Windows apps design guidance)*. Microsoft Learn (Windows apps). No DOI; <https://learn.microsoft.com/en-us/windows/apps/design/controls/tab-view>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-583 research))

- Claim (Is this the right control? (static vs document tabs); Recommendations: Tab selection, Keyboard navigation; Keyboard guidance for developers): Static tabs have a fixed set and order; there should always be an active tab; Ctrl+Tab and Ctrl+Shift+Tab cycle tabs, Ctrl+1..8 select by position and Ctrl+9 the last; arrow keys move focus within the tab strip and Tab leaves it.
- Method: Official design guidance.
- Limitations / opposing findings: WinUI guidance; MidiGenesis uses Qt Widgets, so behaviour must be implemented and tested there; shortcut collisions with existing commands must be checked.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Two static, non-closable top-level tabs with Ctrl+1/Ctrl+2 give one-step switching that matches Windows conventions.
- Alternatives: Document-style closable tabs (rejected: panels could be lost).
- Test: scripts/round4_research_check.py --feature MG-583 (CTest docs.round4_research_mg583); MG-596 tab test; MG-608 accessibility gate
- Decision: MG-583 R4-D11, R4-D27: static Studio and Panels tabs with Windows keyboard behaviour.
- Informs: MG-583, MG-596, MG-597, MG-608

**S1005** Microsoft (2025). *Teaching tips (Windows apps design guidance)*. Microsoft Learn (Windows apps). No DOI; <https://learn.microsoft.com/en-us/windows/apps/design/controls/dialogs-and-flyouts/teaching-tip>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-583 research))

- Claim (Is this the right control?; Recommendations): Teaching tips are transient, contextual and for non-critical information; they should not report errors or important status, should be shown rarely and staggered across sessions, and be succinct because people read only a few words before deciding to interact.
- Method: Official design guidance.
- Limitations / opposing findings: The page cites research for the reading claim without a reference; WinUI-specific control.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Rare, short first-use tips help without nagging and keep errors in proper status areas.
- Alternatives: Modal tips (rejected: interrupt).
- Test: scripts/round4_research_check.py --feature MG-583 (CTest docs.round4_research_mg583); MG-599 help tests
- Decision: MG-583 R4-D02, R4-D19: rare, short, dismissible tips; never for errors.
- Informs: MG-583, MG-599, MG-603, MG-605

**S1006** Bitwig GmbH (2026). *Bitwig Studio User Guide: The Window Body*. Bitwig Studio User Guide. No DOI; <https://www.bitwig.com/userguide/latest/the_window_body/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-583 research))

- Claim (Central panel; secondary panel area; access panel area; Inspector panel): The window body has a central panel that cannot be hidden, a secondary panel area below it, access panels on the right for content beyond the project (browser, project, monitoring, mappings) and an inspector on the left; empty areas give their space to the central panels.
- Method: Official product documentation.
- Limitations / opposing findings: One DAW's layout; display profiles alter placement; no usability evidence.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Fixed panel areas around a central workspace make every panel's location predictable.
- Alternatives: Free floating windows (rejected: discoverability).
- Test: scripts/round4_research_check.py --feature MG-583 (CTest docs.round4_research_mg583); MG-597 Panels tab test
- Decision: MG-583 R4-D12, R4-D13: anchored panel areas.
- Informs: MG-583, MG-584, MG-597

**S1007** Bitwig GmbH (2026). *Bitwig Studio User Guide: The Window Footer*. Bitwig Studio User Guide. No DOI; <https://www.bitwig.com/userguide/latest/the_window_footer/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-583 research))

- Claim (Panel icons; View words): Footer icons toggle panels and several have single-key shortcuts (for example Inspector, Detail Editor, Mixer, Browser); only one panel per icon cluster shows at a time, and the cluster's position determines where the panel appears.
- Method: Official product documentation.
- Limitations / opposing findings: One DAW; view switching is not described on the page.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: One visible toggle and shortcut per anchored panel gives one-step switching.
- Alternatives: Panels only in menus (rejected by OD-R4-4).
- Test: scripts/round4_research_check.py --feature MG-583 (CTest docs.round4_research_mg583); MG-597 Panels tab test
- Decision: MG-583 R4-D12: one toggle per panel, one panel per area cluster.
- Informs: MG-583, MG-584, MG-597

**S1008** Tovi Grossman, George Fitzmaurice, Ramtin Attar (2009). *A Survey of Software Learnability: Metrics, Methodologies and Guidelines*. Proceedings of the SIGCHI Conference on Human Factors in Computing Systems (CHI 2009). DOI 10.1145/1518701.1518803; <https://research.autodesk.com/publications/a-survey-of-software-learnability-metrics-methodologies-and-guidelines>. Accessed 2026-12-01; verification: abstract (Read-only fetches on 2026-12-01 (MG-583 research): institution page abstract and Semantic Scholar record)

- Claim (Abstract (authors' institution publication page); bibliographic record via the Semantic Scholar metadata service): Learnability lacks agreed definitions and metrics; the authors survey them, propose a question-suggestion protocol that found significantly more learnability problems than think-aloud in their study, derive a classification of learnability issues and show how it can guide design.
- Method: Peer-reviewed conference paper; abstract read (full text not read; the ACM page refused automated fetches).
- Limitations / opposing findings: Abstract level only; the study population and software are not described in the abstract; the issue categories were not read.
- Provenance / licence: Abstract paraphrased; nothing copied.
- Design hypothesis: Treating learnability as distinct from first use justifies investing in findability (palette, panel entries) and paths to faster methods (visible shortcuts).
- Alternatives: Rely on first-run tutorials only (rejected: S1000/S1001).
- Test: scripts/round4_research_check.py --feature MG-583 (CTest docs.round4_research_mg583); MG-598 palette tests; MG-607 owner review
- Decision: MG-583 R4-D16, R4-D17, R4-D18, R4-D26: findability and shortcut visibility; learnability not claimed from automation.
- Informs: MG-583, MG-584, MG-597, MG-598, MG-602, MG-607

**S1009** Google People + AI Research (PAIR) (2021). *Mental Models (People + AI Guidebook)*. People + AI Guidebook. No DOI; <https://pair.withgoogle.com/chapter/mental-models/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-583 research))

- Claim (Onboarding guidance: set expectations for adaptation; explain the benefit, not the technology; onboard in stages; be upfront about limits; plan for co-learning): AI onboarding should start from how people already work, explain benefits rather than technology, introduce features in stages when relevant, state limits early without overstating capability, and keep a non-AI path when the AI fails.
- Method: Industry design guidance (Google PAIR).
- Limitations / opposing findings: Guidance, not empirical results; consumer-product focus; edition year as shown on the site.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: An AI offer that states plainly what the AI does and keeps an equal offline path sets accurate expectations.
- Alternatives: AI-only start (rejected by OD-R4-1's offline fallback).
- Test: scripts/round4_research_check.py --feature MG-583 (CTest docs.round4_research_mg583); MG-586 start-screen review; MG-592 journeys
- Decision: MG-583 R4-D03, R4-D04, R4-D18, R4-D21: consent with benefits and limits, staged disclosure, equal offline path.
- Informs: MG-583, MG-584, MG-585, MG-586, MG-592, MG-602, MG-604

### Round 3 features (sources added so far)

| Feature | Sources or rationale |
| MG-539 | S780, S781, S782 |
| MG-540 | S783, S784 |
| MG-541 | S781, S785 |
|---|---|
| MG-302 | S300, S301, S302 |
| MG-303 | S303 |
| MG-309 | S380, S381, S382, S383 |
| MG-310 | S380, S384, S327, S310 |
| MG-311 | S387, S388, S382 |
| MG-312 | S388, S389, S390, S391, S392, S393, S394, S395 |
| MG-313 | S380, S327, S310, S396, S397, S398 |
| MG-397 | S720, S721 |
| MG-398 | S722 |
| MG-399 | S723 |
| MG-400 | S724 |
| MG-401 | S725 |
| MG-416 | S560, S561 |
| MG-417 | S562, S563 |
| MG-418 | S564, S565 |
| MG-419 | S566, S567 |
| MG-420 | S568, S569 |
| MG-316 | S450, S451, S452, S453, S454, S456, S457, S458, S459, S460, S461, S463, S464, S465 |
| MG-337 | S550, S551, S552 |
| MG-338 | S551, S552, S553 |
| MG-339 | S553, S554, S555 |
| MG-340 | S554, S555, S556 |
| MG-341 | S556, S557 |
| MG-342 | S640, S641, S463 |
| MG-343 | S642, S643, S640 |
| MG-344 | S644, S645, S360, S361 |
| MG-345 | S646, S647 |
| MG-346 | S648, S649 |
| MG-347 | S700, S701 |
| MG-348 | S702, S703 |
| MG-349 | S704, S705 |
| MG-350 | S706, S707 |
| MG-351 | S708, S709 |
| MG-482 | S400, S401, S402, S403 |
| MG-483 | S404, S405, S403 |
| MG-484 | S406, S400 |
| MG-372 | S740, S741, S742 |
| MG-373 | S743 |
| MG-374 | S744 |
| MG-375 | S745 |
| MG-462 | S830 (reused: S310, S396) |
| MG-463 | S831 (reused: S065, S074, S396) |
| MG-464 | S832 (reused: S380) |
| MG-465 | S833 (reused: S781, S310) |

| MG-407 | S420, S421, S422, S423, S424, S429 |
| MG-408 | S420, S424, S425, S428 |
| MG-409 | S426 |
| MG-410 | S427, S388, S390, S391 |
| MG-527 | S490, S491, S492, S493 |
| MG-528 | S491, S494, S495 |
| MG-529 | S496, S497 |

| MG-314 | S430, S431, S432, S433, S434 |
| MG-322 | S473 |
| MG-323 | S470, S471, S472, S478 |
| MG-324 | S470, S473 |
| MG-325 | S471, S474, S475, S476 |
| MG-326 | S473, S477 |
| MG-486 | S435 |
| MG-487 | S436, S437 |
| MG-488 | S438, S437, S441 |
| MG-489 | S439, S440, S441, S442, S443, S444 |
| MG-512 | S480, S481 |
| MG-513 | S481, S085 |
| MG-514 | S482, S483 |
| MG-515 | S484, S151, S482 |
| MG-516 | S485, S150 |
| MG-411 | S501, S426 |
| MG-412 | S500, S426 |
| MG-413 | S502, S504, S426, S500 |
| MG-414 | S505, S501, S502, S504, S426 |
| MG-415 | S503, S505 |
| MG-421 | S610, S611 |
| MG-422 | S612, S613 |
| MG-423 | S614, S615 |
| MG-424 | S616, S617 |
| MG-425 | S618, S619 |
| MG-432 | S510, S511 |
| MG-433 | S510, S513 |
| MG-434 | S510, S427 |
| MG-435 | S510, S513 |
| MG-436 | S510, S511, S512, S514 |
| MG-485 | S530, S531, S376 |
| MG-490 | S532 |
| MG-491 | S533, S534, S454 |
| MG-492 | S454, S337 |
| MG-493 | S400, S531 |
| MG-361 | S580, S581, S582, S583, S584, S585, S586 |

| MG-327 | S520, S521, S523 |
| MG-329 | S523 |
| MG-328 | S522 |
| MG-330 | S524 |
| MG-331 | S525 |
| MG-517 | S540, S480 |
| MG-518 | S541, S542 |
| MG-519 | S543, S480 |
| MG-520 | S300, S151 |
| MG-437 | S570 |
| MG-438 | S571, S505 |
| MG-439 | S572 |
| MG-440 | S573 |
| MG-441 | S062, S310 |
| MG-332 | S590, S591 |
| MG-333 | S592 |
| MG-334 | S593 |
| MG-335 | S594, S595 |
| MG-336 | S596 |
| MG-377 | S650, S651, S652 |
| MG-381 | S652, S656 |
| MG-378 | S653 |
| MG-442 | S620, S322, S481 |
| MG-443 | S621, S620 |
| MG-444 | S622, S310 |
| MG-445 | S623, S510 |
| MG-446 | S624, S085 |
| MG-379 | S654 |
| MG-362 | S630, S631 |
| MG-363 | S372 |
| MG-364 | S633 |
| MG-365 | S634 |
| MG-366 | S634, S520 |
| MG-380 | S655, S657 |
| MG-521 | S600, S601, S602, S151 |
| MG-522 | S605, S601 |
| MG-523 | S603, S604, S602, S151 |
| MG-524 | S606, S607 |
| MG-525 | S608, S609 |
| MG-426 | S660, S661 |
| MG-427 | S662, S663 |
| MG-428 | S664, S665 |
| MG-429 | S666, S667 |
| MG-430 | S668, S669 |
| MG-392 | S670, S671 |
| MG-393 | S672, S673 |
| MG-394 | S674, S675 |
| MG-395 | S676, S677 |
| MG-396 | S678, S679 |
| MG-367 | S680, S681 |
| MG-368 | S682, S681 |
| MG-369 | S683, S681 |
| MG-370 | S684, S680 |
| MG-371 | S685, S686, S070, S680 |
| MG-531 | S690, S691, S336 |
| MG-526 | S480 |
| MG-532 | S391, S427 |
| MG-533 | S692, S389, S395 |
| MG-534 | S693, S694, S428, S424 |
| MG-402 | S760, S761 |
| MG-403 | S762, S763 |
| MG-404 | S764, S765 |
| MG-405 | S766, S767 |
| MG-530 | S710, S711 |
| MG-535 | S712 |
| MG-536 | S713 |
| MG-537 | S714 |
| MG-538 | S715 |
| MG-382 | S730 |
| MG-383 | S731 |
| MG-384 | S732 |
| MG-385 | S733 |
| MG-386 | S734 |
| MG-494 | S790, S791, S792 (reused: S740, S556, S631, S651, S744) |
| MG-496 | S793, S794 (reused: S584, S631, S651, S792) |
| MG-352 | S770, S700, S459 |
| MG-353 | S771, S700 |
| MG-354 | S772, S773, S771 |
| MG-355 | S774, S454 |
| MG-356 | S459 |
| MG-406 | S768, S769 |
| MG-452 | S810 (reused: S310, S680) |
| MG-453 | S811 (reused: S560) |
| MG-454 | S812 (reused: S310) |
| MG-455 | S813 (reused: S310) |
| MG-456 | S814 (reused: S811) |
| MG-481 | S867 |
| MG-480 | S866 (reused: S807) |
| MG-479 | S864 (reused: S311) |
| MG-478 | S862, S863 (reused: S791) |
| MG-477 | S860, S861 |
| MG-447 | S800 (reused: S327, S641) |
| MG-448 | S801 (reused: S607, S674, S368) |
| MG-449 | S802, S803 (reused: S439, S441, S800) |
| MG-450 | S804, S805 (reused: S534) |
| MG-451 | S806, S807 (reused: S310) |
| MG-457 | S820 (reused: S326, S327, S398, S622) |
| MG-458 | (reused: S310, S311, S680) |
| MG-459 | S821 (reused: S310, S398, S622) |
| MG-460 | S822 (reused: S398, S622) |
| MG-461 | S823 (reused: S310, S790, S821) |
| MG-387 | S870 |
| MG-388 | S871 |
| MG-389 | S872, S873 |
| MG-390 | S874 |
| MG-507 | S900 |
| MG-508 | S901, S902 |
| MG-509 | S903 |
| MG-510 | S904, S905 |
| MG-472 | S850, S851 (reused: S310, S744) |
| MG-473 | S852 (reused: S813, S814) |
| MG-474 | S853 (reused: S812) |
| MG-475 | S854 (reused: S744, S813) |
| MG-476 | S855 (reused: S744) |
| MG-497 | S880 (reused: S812) |
| MG-498 | S881 (reused: S427) |
| MG-499 | S882 (reused: S427) |
| MG-500 | S883 (reused: S038, S151, S480, S604) |
| MG-501 | S884 |
| MG-552 | S930, S931 (reused: S430, S431, S432) |
| MG-467 | S840 (reused: S720, S427) |
| MG-468 | S841, S842 |
| MG-469 | S843 (reused: S622, S691) |
| MG-470 | S844 (reused: S510) |
| MG-471 | S845 (reused: S842, S624) |
| MG-502 | S890 (reused: S310) |
| MG-503 | S891 (reused: S310, S814) |
| MG-504 | S892 (reused: S039, S310) |
| MG-505 | S893 (reused: S327, S814, S438, S791) |
| MG-506 | S894 (reused: S111, S039, S310) |
| MG-553 | S932 (reused: S931) |
| MG-554 | S933 (reused: S931) |
| MG-568 | No external source needed (reused: S410, S411, S412, S783, S784, S785) |
| MG-569 | No external source needed (reused: S410, S411, S412, S413) |
| MG-570 | S940, S941, S942 |
| MG-511 | S906 |
| MG-558 | S910, S911, S912 |
| MG-559 | S910, S911 |
| MG-560 | S910, S911 |
| MG-561 | S910, S912, S913 |
| MG-562 | S910, S912 |
| MG-563 | S920 (reused: S550) |
| MG-564 | S921 (reused: S360, S368) |
| MG-565 | S922, S923 |
| MG-566 | S924 (reused: S435, S438) |
| MG-567 | S925 (reused: S081) |

### Round 4 features (sources added so far)

| Feature | Sources or rationale |
|---|---|
| MG-583 | S990, S991, S992, S993, S994, S995, S996, S997, S998, S999, S1000, S1001, S1002, S1003, S1004, S1005, S1006, S1007, S1008, S1009 |
| MG-584 | S997, S998, S999, S1006, S1007, S1008, S1009 |
| MG-585 | S1003, S1009 |
| MG-586 | S1001, S1002, S1003, S1009 |
| MG-587 | S990 |
| MG-588 | S990, S991, S992, S993 |
| MG-589 | S994 |
| MG-590 | S990, S991, S992, S1002 |
| MG-591 | S990 |
| MG-592 | S1002, S1009 |
| MG-595 | S1002 |
| MG-596 | S999, S1004 |
| MG-597 | S997, S998, S999, S1004, S1006, S1007, S1008 |
| MG-598 | S995, S998, S1008 |
| MG-599 | S996, S997, S1000, S1003, S1005 |
| MG-602 | S1008, S1009 |
| MG-603 | S996, S1000, S1003, S1005 |
| MG-604 | S1009 |
| MG-605 | S997, S1000, S1005 |
| MG-606 | S1001, S1003 |
| MG-607 | S1008 |
| MG-608 | S1004 |
### Round 4 one-step Claude connect sources (MG-587)

**S1030** Anthropic (2026). *List Models*. Claude API reference (platform.claude.com). No DOI; <https://platform.claude.com/docs/en/api/models/list>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-587 research); no API request was made)

- Claim (Query parameters; Returns (ModelInfo fields); example response): GET /v1/models lists the models a credential can use, more recently released models first; limit 1..1000 (default 20), after_id/before_id cursors, has_more/first_id/last_id; each model has id, display_name, created_at (RFC 3339 release time, may be an epoch placeholder), lifecycle (active, deprecated, retired; retired only on request), line (opus, sonnet, haiku, ...; null when none, not to be inferred from the id), max_input_tokens, max_tokens and a capabilities object (effort levels, structured_outputs, thinking, ...).
- Method: Official API reference.
- Limitations / opposing findings: Field set as documented on the access date; older API versions may omit line or capabilities; the real response is checked only by MG-606 under an owner cap.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Listing models both validates a pasted key without spending tokens and gives the catalogue to pick the newest Opus by the provider's own line, lifecycle, release date and order.
- Alternatives: A one-token Messages request (billable, needs a model id); a hard-coded model id (owner: never).
- Test: core.claude_connect; test_claude_connect; test_connect_claude_dialog
- Decision: MG-587: validate with GET /v1/models?limit=1000 (at most 10 pages), select line == opus, active before deprecated, newest created_at, then list order; null line is not Opus.
- Informs: MG-587, MG-588

**S1031** Anthropic (2026). *Claude API errors*. Claude API reference (platform.claude.com). No DOI; <https://platform.claude.com/docs/en/api/errors>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-587 research))

- Claim (HTTP errors): HTTP errors carry a typed body: 400 invalid_request_error, 401 authentication_error (malformed, revoked or expired key), 402 billing_error, 403 permission_error, 404 not_found_error, 429 rate_limit_error, 500 api_error, 504 timeout_error, 529 overloaded_error.
- Method: Official API reference.
- Limitations / opposing findings: Other statuses may reuse invalid_request_error; the mapping is by status and type, never by message text.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Mapping 401, 403, 429/529 and transport failures to distinct connect errors gives the person one clear, actionable sentence per failure.
- Alternatives: One generic failure message (not actionable); parsing message text (fragile).
- Test: core.claude_connect; test_claude_connect typedFailuresStoreNothing
- Decision: MG-587: 401 invalid key, 403 no access, 429/529 rate limited (no automatic retry), other HTTP errors provider error, transport failures network.
- Informs: MG-587

### Round 4 automatic provider parameter sources (MG-588)

**S1032** Anthropic (2026). *Models overview*. Claude API documentation (platform.claude.com). No DOI; <https://platform.claude.com/docs/en/about-claude/models/overview>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-588 research); no API request was made)

- Claim (Latest models comparison; All models table; Using the Models API): The comparison tables list per model the context window and the synchronous maximum output: 1M context and 128K output for the current Fable, Mythos, Opus, Sonnet and Haiku 5.x models and for Opus 4.6-4.8 and Sonnet 4.6; 200K and 64K for Opus 4.5, Sonnet 4.5, Sonnet 4 and Haiku 4.5; 200K and 32K for Opus 4 and 4.1. All current models support tool use. The Models API reports max_input_tokens, max_tokens and a capabilities object for every model and should be queried for capabilities and token limits; read line instead of inferring it from the id.
- Method: Official documentation.
- Limitations / opposing findings: A snapshot of the lineup on the access date; new models change it, so the table is only a fallback when the Models API omits a field.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Taking limits from the model list and falling back to a cited family table removes every manual parameter while staying correct for models released after the table.
- Alternatives: A hand-maintained table only (stale for new models); asking the person to enter limits (owner rejected).
- Test: core.model_parameters (table fallback, longest prefix, version boundary); test_provider_parameters
- Decision: MG-588: context and output maximum from max_input_tokens/max_tokens, else the cited family table, else 200K/32K; tool use on for Claude.
- Informs: MG-588

**S1033** Anthropic (2026). *Effort*. Claude API documentation (platform.claude.com). No DOI; <https://platform.claude.com/docs/en/build-with-claude/effort>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-588 research))

- Claim (Set the effort level; Effort levels table; Recommended effort levels; Availability): Effort is set as output_config.effort (low, medium, high, xhigh, max) on supported models; without it the model default applies (medium on Opus 5.5 and Haiku 5.5, high on the others); xhigh is not available on every model that supports max; max_tokens is a hard limit on total output including thinking; lower effort reduces tokens and cost.
- Method: Official documentation.
- Limitations / opposing findings: Effort is a behavioural signal, not a token budget; the quality effect varies by task and is not measured here.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Defaulting to medium where offered matches the newest Opus default and lowers cost on models whose default is high, while the person can raise it in Advanced.
- Alternatives: Not sending effort (cost varies by model); high (more spend by default).
- Test: core.model_parameters (effort default, unsupported, medium not offered); test_provider_parameters (effort reaches ClaudeConfig)
- Decision: MG-588: effort medium when the model offers it, otherwise not sent; offered levels from capabilities.effort or the cited table.
- Informs: MG-588

### Round 4 local model detection sources (MG-589)

**S1040** LM Studio (Element Labs) (2026). *List Models (LM Studio REST API v1)*. LM Studio developer documentation. No DOI; <https://lmstudio.ai/docs/developer/rest/list>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-589 research); response fields and example read)

- Claim (List Models: response fields; loaded_instances; example response): GET /api/v1/models returns models[] with type (llm, embedding or decision), key, display_name, max_context_length, capabilities.trained_for_tool_use and loaded_instances[]; each loaded instance has an id and config.context_length, the context length the instance was loaded with, separate from the model maximum; an unloaded model has an empty loaded_instances list. The v1 API ships with LM Studio 0.4.0 and is the recommended one.
- Method: Official API documentation.
- Limitations / opposing findings: Describes the response shape only; nothing about what an older LM Studio build returns (it answers 404), and no guarantee the field set stays stable across releases.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Reading the loaded instance's context length gives the window the server really uses, so a detected model needs no manual context entry and is never offered with an overstated window.
- Alternatives: max_context_length (overstates the loaded window); the OpenAI-compatible /v1/models list (no loaded state, no context); asking the person (status quo, MG-178).
- Test: test_local_detect ownerQwenV1, embeddingsNeverOffered, noChatModelLoaded
- Decision: MG-589: the detector asks /api/v1/models first, offers the first llm with a loaded instance, takes its config.context_length and excludes embedding and decision models.
- Informs: MG-589

**S1041** LM Studio (Element Labs) (2026). *REST API v0 (LM Studio)*. LM Studio developer documentation. No DOI; <https://lmstudio.ai/docs/developer/rest/endpoints>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-589 research); models endpoint example read)

- Claim (REST API v0: GET /api/v0/models example response): The beta REST API lists loaded and downloaded models at GET /api/v0/models with id, object, type (examples: llm, vlm, embeddings), publisher, arch, compatibility_type, quantization, state (example: not-loaded) and max_context_length.
- Method: Official API documentation.
- Limitations / opposing findings: The page does not list every type or state value and does not show loaded_context_length; the owner's LM Studio reports loaded_context_length (66048 for qwen/qwen3.8-27b), which is therefore an observed, undocumented field.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Older LM Studio builds without the v1 API still expose loaded state and, on current builds, the loaded context, so a v0 fallback keeps detection working there.
- Alternatives: v1 only (older builds show nothing); OpenAI-compatible list only (no loaded state).
- Test: test_local_detect ownerQwenV0Fallback, malformedAnswers
- Decision: MG-589: after a 404 or an unexpected shape from v1 the detector reads /api/v0/models, treats state loaded as loaded and uses loaded_context_length when present (unknown otherwise).
- Informs: MG-589
### Round 4 connection status source (MG-590)

**S1042** W3C Web Accessibility Initiative (2023). *Understanding Success Criterion 4.1.3: Status Messages*. Understanding WCAG 2.2 (W3C). No DOI; <https://www.w3.org/WAI/WCAG22/Understanding/status-messages.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-590 research); Intent and Status message examples read)

- Claim (Intent; Examples > Status message examples; Techniques Situation B): Level AA: status messages must be programmatically determinable through role or properties so assistive technology can present them without moving focus; errors and warnings (Situation B), results and progress are status messages; changes of context such as dialogs are excluded.
- Method: Standards explanatory document.
- Limitations / opposing findings: Written for web content; desktop toolkits map it through their accessibility APIs (Qt announcement events, S714), which the document does not cover; no evidence about how specific screen readers voice the messages.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: A text status with an accessible description plus an announcement for each change tells a screen-reader user about the offline fallback without stealing focus from the composition.
- Alternatives: Modal message box on failure (a change of context that interrupts work); colour-only indicator (fails use of colour).
- Test: test_connection_status_indicator startsOfflineWithoutRetry, everyFailureFallsBackAnnouncedWithRetry; test_ai_connection_wiring realSendsFeedTheStatus
- Decision: MG-590: the connection status is a keyboard-reachable status-bar text with its accessible description, and every fallback is announced through the MG-537 alert center (assertive) without moving focus.
- Informs: MG-590
### Round 4 credential removal source (MG-591)

**S1043** Microsoft (2024). *CredDeleteW function (wincred.h)*. Microsoft Learn (Win32 security API reference). No DOI; <https://learn.microsoft.com/en-us/windows/win32/api/wincred/nf-wincred-creddeletew>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-591 research); syntax, parameters and return value read)

- Claim (Syntax; Parameters; Return value): CredDelete deletes a credential from the credential set of the current logon session; it takes the target name, a CRED_TYPE_* type and zero flags, returns TRUE on success and FALSE on failure with ERROR_NOT_FOUND when no credential has that target name.
- Method: Official API documentation.
- Limitations / opposing findings: Says nothing about other copies of a secret (memory, other stores) or roaming; a deleted credential may still exist in backups outside the API's view.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: Reading the target back after the delete is an independent check that the stored key is really gone from the current user's credential set.
- Alternatives: Trusting the return value only; overwriting the secret with an empty value (leaves an entry behind).
- Test: test_ai_account removalDeletesTheCredentialManagerEntry (real Credential Manager, unique fake target), removeKeyReportsLeftovers
- Decision: MG-591: removing the Claude key calls the MG-169 store's delete (CredDeleteW, generic type) and then reads the target back; a still-readable entry is reported as cred.remove_failed.
- Informs: MG-591
### Round 4 AI song flow sources (MG-594, MG-595)

**S1060** Microsoft (2026). *Menus and context menus - Windows apps*. Microsoft Learn (Windows app design). No DOI; <https://learn.microsoft.com/en-us/windows/apps/design/controls/menus-and-context-menus>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-594 research))

- Claim (When should you use a menu or a context menu?; Context menus): Context menus are attached to a single element, show secondary commands for it and are opened by right click or an equivalent action; frequently used commands deserve their own visible element as well.
- Method: Platform design guidance.
- Limitations / opposing findings: WinUI guidance, not Qt Widgets; does not address AI commands or disabled-item wording.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: AI actions placed on the note, section or track they act on (context menu) plus a visible toolbar reduce the distance from the selection to the action.
- Alternatives: A separate AI panel only (today's Regions and Variants tabs); a menu-bar menu only.
- Test: tests/gui/test_context_ai_actions.cpp menusToolbarAndCreate
- Decision: MG-594: Regenerate, Vary and Revise in the editors' context menus and an AI actions toolbar with shortcuts.
- Informs: MG-594

**S1061** The Qt Company (2026). *QContextMenuEvent Class*. Qt 6 documentation. No DOI; <https://doc.qt.io/qt-6/qcontextmenuevent.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-594 research))

- Claim (Detailed Description; enum QContextMenuEvent::Reason): Context menu events are sent for a right click and for the dedicated menu key (reason Keyboard; on Windows the menu button) as well as other platform shortcuts, so one handler serves pointer and keyboard users.
- Method: Framework API documentation.
- Limitations / opposing findings: Says nothing about Shift+F10 explicitly; behaviour of other shortcuts is platform dependent.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: An event filter for QEvent::ContextMenu installed from outside the editors gives pointer and keyboard access without touching their paint or input code.
- Alternatives: customContextMenuRequested (changes each widget's policy); editing every editor's contextMenuEvent.
- Test: tests/gui/test_context_ai_actions.cpp (keyboard-reason events on three editors)
- Decision: MG-594: ContextAiActions::eventFilter handles QEvent::ContextMenu and positions keyboard-opened menus inside the editor.
- Informs: MG-594

**S1062** Microsoft (Amershi et al. guidelines) (2026). *HAX Toolkit Design Library: Guidelines for Human-AI Interaction (G1, G8, G9, G11, G17)*. Microsoft HAX Toolkit. No DOI; <https://www.microsoft.com/en-us/haxtoolkit/library/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-594 research))

- Claim (Guidelines G1, G8, G9, G11, G17): AI features should make clear what the system can do (G1), make dismissal (G8) and correction (G9) efficient, let the user see why it acted (G11) and offer global controls (G17).
- Method: Design guidance derived from a published study (Amershi et al., CHI 2019).
- Limitations / opposing findings: General guidance validated with design practitioners, not with music software; no measured effect sizes here.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: A read-only preview with exact counts, results as dismissible candidates and a disabled-with-reason menu make AI edits predictable and cheap to reject.
- Alternatives: Apply and undo (writes the song first); silent background generation.
- Test: tests/core_standalone/contextual_actions_check.cpp (preview writes nothing; candidates wait for approval)
- Decision: MG-594: every action previews first and creates approvable candidates; MG-595 links every activity row to its details.
- Informs: MG-594, MG-595

**S1063** The Qt Company (2026). *QStatusBar Class*. Qt 6 documentation. No DOI; <https://doc.qt.io/qt-6/qstatusbar.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-595 research))

- Claim (Detailed Description; addPermanentWidget()): Status bars hold temporary, normal and permanent indicators; a permanent widget sits at the right and is never hidden by temporary messages, which suits important mode indicators.
- Method: Framework API documentation.
- Limitations / opposing findings: Placement guidance only; no accessibility guidance.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: A permanent status-bar button stays reachable in every workspace and is not covered by status messages.
- Alternatives: A normal status widget (hidden by messages); a View menu entry only (menus are not allowed as the only path).
- Test: tests/gui/test_ai_activity_view.cpp
- Decision: MG-595: the AI activity button is a permanent status-bar widget.
- Informs: MG-595

**S1064** Aurora Harley (Nielsen Norman Group) (2018). *Visibility of System Status (Usability Heuristic #1)*. Nielsen Norman Group articles. No DOI; <https://www.nngroup.com/articles/visibility-system-status/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-595 research))

- Claim (Summary; Communicate clearly; Transparency builds trust): Systems should keep users informed about what is going on with timely feedback, surface backstage state that affects decisions, and explain state changes instead of hiding them.
- Method: Practitioner article on a usability heuristic.
- Limitations / opposing findings: Heuristic guidance, not a controlled study; nothing specific to AI agents.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: One view of what the AI is doing now (tasks, counts, cost, approvals) with unknown states named reduces surprise.
- Alternatives: Separate panels only (task cards, cost view, inbox) reachable through menus.
- Test: tests/core_standalone/ai_activity_check.cpp
- Decision: MG-595: one AI activity view built from durable records only.
- Informs: MG-595

**S1065** Microsoft (2026). *Guidelines for progress controls - Windows apps*. Microsoft Learn (Windows app design). No DOI; <https://learn.microsoft.com/en-us/windows/apps/design/controls/progress-controls>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-595 research))

- Claim (Types of progress; Is this the right control?): Determinate progress should be shown only when the duration or end is known; otherwise progress is indeterminate, and a line of text often explains what is underway.
- Method: Platform design guidance.
- Limitations / opposing findings: Speaks of percentages for determinate progress; says nothing about counted work items.
- Provenance / licence: Documentation paraphrased; nothing copied.
- Design hypothesis: AI work has no known duration, so the view shows counted steps (N of M tasks) and text, never a percentage or time estimate.
- Alternatives: Percent bars from task counts (implies a duration); spinners only (no information).
- Test: tests/core_standalone/ai_activity_check.cpp (no percent sign, no estimate words)
- Decision: MG-595: progress as 'N of M' counts with text states.
- Informs: MG-595

### Round 5 song craft sources (MG-613)

**S1100** Qixin Deng; Qikai Yang; Ruibin Yuan; Yipeng Huang; Yi Wang; Xubo Liu; Zeyue Tian; Jiahao Pan; Ge Zhang; Hanfeng Lin; Yizhi Li; Yinghao Ma; Jie Fu; Chenghua Lin; Emmanouil Benetos; Wenwu Wang; Guangyu Xia; Wei Xue; Yike Guo (2024). *ComposerX: Multi-Agent Symbolic Music Composition with LLMs*. arXiv preprint arXiv:2404.18081 (v2, 30 Apr 2024). DOI 10.48550/arXiv.2404.18081; <https://arxiv.org/abs/2404.18081>. Accessed 2026-12-02; verification: abstract (One read-only page fetch on 2026-12-02 (MG-613 research))

- Claim (Abstract): LLMs struggle to produce well-structured music even with in-context learning and chain-of-thought prompting; a multi-agent framework markedly improves GPT-4's composition quality and yields coherent polyphonic pieces that follow user instructions.
- Method: System paper with author evaluation (details in the full paper, not read).
- Limitations / opposing findings: Abstract only: agent roles, listener numbers, success rates and costs quoted in the lab review were not re-verified here; the LLM writes every note in ABC; no external tools.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Role specialization helps an LLM compose, and in MidiGenesis the specialists should plan and propose while engines write notes.
- Alternatives: Single coordinator prompt (today's flow); LLM writing notes directly (rejected: notes not grounded in tools).
- Test: scripts/round5_research_check.py (CTest docs.round5_research_mg613); owning feature tests per the Round 5 note
- Decision: MG-614: run the generation specialists per track in the AI song flow.
- Informs: MG-614

**S1101** Peiling Lu; Xin Xu; Chenfei Kang; Botao Yu; Chengyi Xing; Xu Tan; Jiang Bian (2023). *MuseCoco: Generating Symbolic Music from Text*. arXiv preprint arXiv:2306.00110 (v1, 31 May 2023). DOI 10.48550/arXiv.2306.00110; <https://arxiv.org/abs/2306.00110>. Accessed 2026-12-02; verification: abstract (One read-only page fetch on 2026-12-02 (MG-613 research))

- Claim (Abstract): Text-to-music is split into text-to-attribute understanding and attribute-to-music generation, with musical attributes as an explicit intermediate layer; the authors report about 20% higher objective control accuracy than baselines.
- Method: System paper with objective and subjective evaluation.
- Limitations / opposing findings: The attribute-to-music stage is a trained model (out of scope); fixed attribute set; abstract-level verification.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: An explicit, checkable attribute layer (MGL plan, lint and realized directives) gives an LLM controllable output.
- Alternatives: Free-text prompts straight to engines (today's preset fallback).
- Test: scripts/round5_research_check.py (CTest docs.round5_research_mg613); owning feature tests per the Round 5 note
- Decision: MG-619 lint, MG-625 plan prompts, MG-637 realized directives.
- Informs: MG-619, MG-625, MG-637

**S1102** Peiwen Xing; Aske Plaat; Niki van Stein (2025). *CoComposer: LLM Multi-agent Collaborative Music Composition*. arXiv preprint arXiv:2509.00132 (v1, 29 Aug 2025). No DOI; <https://arxiv.org/abs/2509.00132>. Accessed 2026-12-02; verification: abstract (One read-only page fetch on 2026-12-02 (MG-613 research))

- Claim (Abstract): Five cooperating agents modelled on the composition process, tested with GPT-4o, DeepSeek-V3 and Gemini-2.5-Flash and scored with an automatic audio aesthetics tool, beat earlier LLM multi-agent systems; MusicLM still sounded better, but CoComposer was more interpretable and editable.
- Method: System paper with automatic aesthetics scoring.
- Limitations / opposing findings: Evaluation by an aesthetics predictor, not listeners; abstract-level verification.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Separate revision and review roles keep critique actionable and editable.
- Alternatives: One combined critic-reviser role.
- Test: scripts/round5_research_check.py (CTest docs.round5_research_mg613); owning feature tests per the Round 5 note
- Decision: MG-614: specialist and reviewer roles kept separate.
- Informs: MG-614

**S1103** Xia Liang; Xingjian Du; Jiaju Lin; Pei Zou; Yuan Wan; Bilei Zhu (2024). *ByteComposer: a Human-like Melody Composition Method based on Language Model Agent*. arXiv preprint arXiv:2402.17785 (v2, 7 Mar 2024). No DOI; <https://arxiv.org/abs/2402.17785>. Accessed 2026-12-02; verification: abstract (One read-only page fetch on 2026-12-02 (MG-613 research))

- Claim (Abstract): A four-stage agent workflow (conception analysis, draft composition, self-evaluation and modification, aesthetic selection) combining LLMs with symbolic generation models was rated by professional composers at about novice-composer level.
- Method: System paper with expert multi-dimensional ratings.
- Limitations / opposing findings: Melody only; small expert panel; abstract-level verification.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Generating several drafts and then selecting is a distinct stage worth budgeting in campaigns.
- Alternatives: One draft per brief.
- Test: scripts/round5_research_check.py (CTest docs.round5_research_mg613); owning feature tests per the Round 5 note
- Decision: MG-633: campaign stages include variants then selection.
- Informs: MG-633

**S1104** Ruibin Yuan; Hanfeng Lin; Yi Wang; Zeyue Tian; Shangda Wu; and 30 further authors (2024). *ChatMusician: Understanding and Generating Music Intrinsically with LLM*. arXiv preprint arXiv:2402.16153 (v1, 25 Feb 2024). No DOI; <https://arxiv.org/abs/2402.16153>. Accessed 2026-12-02; verification: abstract (One read-only page fetch on 2026-12-02 (MG-613 research))

- Claim (Abstract): General-purpose LLMs do not yet transfer well to music; a LLaMA2 model continually trained on ABC notation composes structured pieces conditioned on chords, motifs and form and beats LLaMA2 and GPT-3.5 zero-shot on a college-level theory benchmark.
- Method: Model paper with benchmark evaluation.
- Limitations / opposing findings: A fine-tuned model (training is out of scope here); abstract-level verification.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Without music training, an LLM needs explicit music rules and computed facts in its prompt.
- Alternatives: Fine-tuning a music model (out of scope by project rule).
- Test: scripts/round5_research_check.py (CTest docs.round5_research_mg613); owning feature tests per the Round 5 note
- Decision: MG-628: songwriter rules in role prompts.
- Informs: MG-628

**S1105** Ziya Zhou; Yuhang Wu; Zhiyue Wu; Xinyue Zhang; Ruibin Yuan; Yinghao Ma; Lu Wang; Emmanouil Benetos; Wei Xue; Yike Guo (2024). *Can LLMs "Reason" in Music? An Evaluation of LLMs' Capability of Music Understanding and Generation*. ISMIR 2024 (arXiv:2407.21531). No DOI; <https://arxiv.org/abs/2407.21531>. Accessed 2026-12-02; verification: abstract (One read-only page fetch on 2026-12-02 (MG-613 research))

- Claim (Abstract): Current LLMs struggle with song-level multi-step musical reasoning and often fail to apply the music knowledge they have learned.
- Method: Benchmark evaluation of several LLMs.
- Limitations / opposing findings: 2024-era models; prompting only; abstract-level verification.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: LLM claims about what notes do must be checked by tools, and rules must be given explicitly.
- Alternatives: Trusting the model's own description of its music.
- Test: scripts/round5_research_check.py (CTest docs.round5_research_mg613); owning feature tests per the Round 5 note
- Decision: MG-613 method; MG-628 rules in prompts.
- Informs: MG-613, MG-628

**S1106** Kun Fang; Ziyu Wang; Gus Xia; Ichiro Fujinaga (2025). *Exploring GPT's Ability as a Judge in Music Understanding*. arXiv preprint arXiv:2501.13261 (v1, 22 Jan 2025). No DOI; <https://arxiv.org/abs/2501.13261>. Accessed 2026-12-02; verification: abstract (One read-only page fetch on 2026-12-02 (MG-613 research))

- Claim (Abstract): GPT detected annotation errors in symbolic music at about 65% (beats), 65% (chords) and 60% (keys), above chance, and detection tended to improve when more music-concept information was given in the prompt.
- Method: Experimental evaluation on three MIR tasks.
- Limitations / opposing findings: Three tasks; preprint; model version not stated in the abstract.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Critique and repair prompts should carry computed facts (lint findings, chord tones, metrics).
- Alternatives: Raw notes only in the critic prompt.
- Test: scripts/round5_research_check.py (CTest docs.round5_research_mg613); owning feature tests per the Round 5 note
- Decision: MG-625: lint report and facts in repair and critic turns.
- Informs: MG-625

**S1107** Boyang Wang; Yash Vishe; Xin Xu; Zachary Novack; Xunyi Jiang; Julian McAuley; Junda Wu (2025). *CSyMR: Benchmarking Compositional Music Information Retrieval in Symbolic Music Reasoning*. arXiv preprint arXiv:2601.11556 (v1 16 Dec 2025, v2 27 Feb 2026). No DOI; <https://arxiv.org/abs/2601.11556>. Accessed 2026-12-02; verification: abstract (One read-only page fetch on 2026-12-02 (MG-613 research))

- Claim (Abstract): On 126 multi-step symbolic music questions, a tool-augmented agent (ReAct controller with deterministic music21 analysis operators) beats LLM-only approaches by about 5-7 absolute accuracy points.
- Method: Benchmark with a tool-augmented baseline.
- Limitations / opposing findings: Analysis questions, not composition; multiple choice; abstract-level verification.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Agents working through MidiGenesis's deterministic MCP tools should outperform unaided reasoning, so MCP tools must let them finish and keep work.
- Alternatives: Prose-only agent interaction.
- Test: scripts/round5_research_check.py (CTest docs.round5_research_mg613); owning feature tests per the Round 5 note
- Decision: MG-626 authoring over MCP; MG-627 MCP usability.
- Informs: MG-626, MG-627

**S1108** Yichen Xu (2026). *Libretto: Giving LLM Agents a Sense of Musical Structure*. arXiv preprint arXiv:2606.22708 (v1, 21 Jun 2026). No DOI; <https://arxiv.org/abs/2606.22708>. Accessed 2026-12-02; verification: abstract (One read-only page fetch on 2026-12-02 (MG-613 research))

- Claim (Abstract): LLM agents write and revise symbolic music in an LLM-oriented grammar with timing slots, voices and bars; each piece is placed in a corpus-calibrated space over rhythm, harmony, melody, texture, form and variation, used for retrieval, diagnosis, copy-risk control and self-revision.
- Method: System paper.
- Limitations / opposing findings: Abstract only: gate pass-rate changes and corpus size quoted in the lab review were not visible and are not claimed; no listening study stated.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Measure against calibrated bands and revise only on detected failures; treat positions in the space as descriptive, not quality.
- Alternatives: Optimizing metric scores directly (gameable).
- Test: scripts/round5_research_check.py (CTest docs.round5_research_mg613); owning feature tests per the Round 5 note
- Decision: MG-613 method; MG-619 lint before compile; MG-622 guards as alarms.
- Informs: MG-613, MG-619, MG-622

**S1109** Aman Madaan; Niket Tandon; Prakhar Gupta; Skyler Hallinan; Luyu Gao; Sarah Wiegreffe; Uri Alon; Nouha Dziri; Shrimai Prabhumoye; Yiming Yang; Shashank Gupta; Bodhisattwa Prasad Majumder; Katherine Hermann; Sean Welleck; Amir Yazdanbakhsh; Peter Clark (2023). *Self-Refine: Iterative Refinement with Self-Feedback*. arXiv preprint arXiv:2303.17651 (v2, 25 May 2023). No DOI; <https://arxiv.org/abs/2303.17651>. Accessed 2026-12-02; verification: abstract (One read-only page fetch on 2026-12-02 (MG-613 research))

- Claim (Abstract): One LLM generating, critiquing and revising its own output over several rounds improved task performance by about 20% absolute on average across seven tasks, without extra training.
- Method: Experimental, seven text tasks, human and automatic evaluation.
- Limitations / opposing findings: Text tasks where the model can judge its own output; no music.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: A bounded repair turn helps when it carries specific feedback.
- Alternatives: No repair turn.
- Test: scripts/round5_research_check.py (CTest docs.round5_research_mg613); owning feature tests per the Round 5 note
- Decision: MG-625: repair turn with the full lint report.
- Informs: MG-625

**S1110** Jie Huang; Xinyun Chen; Swaroop Mishra; Huaixiu Steven Zheng; Adams Wei Yu; Xinying Song; Denny Zhou (2024). *Large Language Models Cannot Self-Correct Reasoning Yet*. ICLR 2024 (arXiv:2310.01798). No DOI; <https://arxiv.org/abs/2310.01798>. Accessed 2026-12-02; verification: abstract (One read-only page fetch on 2026-12-02 (MG-613 research))

- Claim (Abstract): Without external feedback, LLMs generally cannot correct their own reasoning and their accuracy sometimes drops after trying.
- Method: Experimental, reasoning benchmarks.
- Limitations / opposing findings: Reasoning tasks, not creative work; abstract-level verification.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Repair must be grounded in external checks (validator, lint, metrics), not in self-critique alone.
- Alternatives: Free self-critique rounds.
- Test: scripts/round5_research_check.py (CTest docs.round5_research_mg613); owning feature tests per the Round 5 note
- Decision: MG-625: repair driven by validator and lint output.
- Informs: MG-625

**S1111** Pedro Neto; Martin Hartmann; Geoff Luck; Petri Toiviainen (2024). *The algorithmic nature of song-sequencing: statistical regularities in music albums*. arXiv preprint arXiv:2408.04383 (v1, 8 Aug 2024). DOI 10.48550/arXiv.2408.04383; <https://arxiv.org/abs/2408.04383>. Accessed 2026-12-02; verification: abstract (One read-only page fetch on 2026-12-02 (MG-613 research))

- Claim (Abstract): In professional albums, songs with higher valence, energy and loudness tend to open the album and consecutive tracks often alternate up and down in valence and energy; the regularities were used to automate sequencing.
- Method: Corpus study of album track order.
- Limitations / opposing findings: Album count not stated on the abstract page; audio features, not symbolic; weak-to-moderate support per the authors.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: A default arc template (strong opener, alternating energy) is a defensible, testable sequencing rule.
- Alternatives: Sequencing by similarity; learned sequencing (out of scope).
- Test: scripts/round5_research_check.py (CTest docs.round5_research_mg613); owning feature tests per the Round 5 note
- Decision: MG-629 arc template.
- Informs: MG-629

**S1112** Pedro Neto; Martin Hartmann; Geoff Luck; Petri Toiviainen (2025). *An album is a story: Feature arcs in sequences of tracks*. PLOS ONE 20(7): e0316963. DOI 10.1371/journal.pone.0316963; <https://journals.plos.org/plosone/article?id=10.1371/journal.pone.0316963>. Accessed 2026-12-02; verification: abstract (One read-only page fetch on 2026-12-02 (MG-613 research))

- Claim (Abstract): 130 music professionals sequenced a hypothetical album: tempo followed an inverted U across positions, valence, arousal and loudness a U; key showed no sequencing pattern except one position pair; agreement was highest on the opener.
- Method: Behavioural sequencing experiment with feature analysis.
- Limitations / opposing findings: Hypothetical album sets and audio features; small effects per the lab review (not re-read).
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Use a tempo peak mid-album and energy U-shape as the arc template, with key flow only a soft tie-break.
- Alternatives: Hard key-flow constraints (not supported).
- Test: scripts/round5_research_check.py (CTest docs.round5_research_mg613); owning feature tests per the Round 5 note
- Decision: MG-629 arc and key tie-break; MG-630 curves.
- Informs: MG-629, MG-630

**S1113** Vincent Herrmann; Dylan R. Ashley; Juergen Schmidhuber (2024). *Automatic Album Sequencing*. ISMIR 2024 late-breaking demo (arXiv:2411.07772, v2 26 Nov 2024). No DOI; <https://arxiv.org/abs/2411.07772>. Accessed 2026-12-02; verification: abstract (One read-only page fetch on 2026-12-02 (MG-613 research))

- Claim (Abstract): A tool sequences uploaded tracks with a narrative-essence method; a direct transformer orderer beats random but not the narrative method.
- Method: Demo paper.
- Limitations / opposing findings: Learned audio features (training out of scope); no numbers in the abstract.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Explicit hand-defined arc templates over computable features are a practical substitute for learned ordering.
- Alternatives: Learned sequencer (out of scope).
- Test: scripts/round5_research_check.py (CTest docs.round5_research_mg613); owning feature tests per the Round 5 note
- Decision: MG-629 explicit arc templates.
- Informs: MG-629

**S1114** J. A. Burgoyne; D. Bountouridis; J. M. H. van Balen; H. Honing (2013). *Hooked: A Game for Discovering What Makes Music Catchy*. Proceedings of the 14th International Society for Music Information Retrieval Conference (ISMIR 2013). No DOI; <https://research-portal.uu.nl/en/publications/hooked-a-game-for-discovering-what-makes-music-catchy/>. Accessed 2026-12-02; verification: abstract (One read-only page fetch on 2026-12-02 (MG-613 research); the ISMIR PDF returned binary content, metadata and abstract read from the Utrecht research portal)

- Claim (Abstract (Utrecht research portal record)): A recognition game showed that recall times differ across song segments and that players were less accurate than expected at predicting their own recall.
- Method: Game-based pilot study.
- Limitations / opposing findings: Known commercial songs; recognition, not first-listen appeal; pilot scale.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Hook recurrence should be measured, and a single listener's self-report of catchiness is weak evidence.
- Alternatives: Asking the model or listener whether a hook is catchy.
- Test: scripts/round5_research_check.py (CTest docs.round5_research_mg613); owning feature tests per the Round 5 note
- Decision: MG-615 recurrence measurable; MG-623 hook metrics; MG-632 owner ratings framed as preference.
- Informs: MG-615, MG-623, MG-632

**S1115** J. Van Balen; J. A. Burgoyne; D. Bountouridis; D. Muellensiefen; R. C. Veltkamp (2015). *Corpus Analysis Tools for Computational Hook Discovery*. ISMIR 2015: Proceedings of the 16th International Society for Music Information Retrieval Conference, pp. 227-233. No DOI; <https://dare.uva.nl/id/0e1ecfa0-23fe-451d-bc60-3d5f73d8209f>. Accessed 2026-12-02; verification: abstract (One read-only page fetch on 2026-12-02 (MG-613 research); UvA repository record read)

- Claim (Abstract (UvA repository record)): Corpus-relative (second-order) audio descriptors and audio bigram distributions explain song recognition data from a music game about as well as symbolic features and improve the model when combined with them.
- Method: Corpus analysis with recognition data.
- Limitations / opposing findings: Audio of known commercial pop; recognition, not appeal.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: A hook metric should measure distinctiveness relative to the rest of the song as well as recurrence.
- Alternatives: Recurrence only.
- Test: scripts/round5_research_check.py (CTest docs.round5_research_mg613); owning feature tests per the Round 5 note
- Decision: MG-623 hook distinctiveness.
- Informs: MG-623

**S1116** Elizabeth Hellmuth Margulis (2013). *On Repeat: How Music Plays the Mind*. Oxford University Press (print 9 Dec 2013; Oxford Academic online 23 Jan 2014). DOI 10.1093/acprof:oso/9780199990825.001.0001; <https://academic.oup.com/book/9924>. Accessed 2026-12-02; verification: publisher page (One read-only page fetch on 2026-12-02 (MG-613 research))

- Claim (Book landing page: abstract): Repetition is treated as central to how people experience music, drawing on cognitive science, ritual, infant-directed speech and neuroscience to explain why people enjoy hearing music again.
- Method: Book-length synthesis.
- Limitations / opposing findings: No prescriptive repetition ratios; publisher abstract only; mostly Western evidence.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Recurrence of themes within a song and of motifs across an album is worth measuring as a descriptor.
- Alternatives: Ignoring recurrence (today's 0 reading).
- Test: scripts/round5_research_check.py (CTest docs.round5_research_mg613); owning feature tests per the Round 5 note
- Decision: MG-615 theme recurrence; MG-630 cross-track motifs.
- Informs: MG-615, MG-630

**S1117** Lianmin Zheng; Wei-Lin Chiang; Ying Sheng; and 10 further authors (2023). *Judging LLM-as-a-Judge with MT-Bench and Chatbot Arena*. NeurIPS 2023 Datasets and Benchmarks Track (arXiv:2306.05685). No DOI; <https://arxiv.org/abs/2306.05685>. Accessed 2026-12-02; verification: abstract (One read-only page fetch on 2026-12-02 (MG-613 research))

- Claim (Abstract): LLM judges show position bias, verbosity bias, self-enhancement bias and limited reasoning; the authors propose mitigations for some of these.
- Method: Benchmark study.
- Limitations / opposing findings: Text chat tasks; the mitigation method is not described in the abstract.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Any LLM A/B between song candidates must control for answer position.
- Alternatives: Single-order judging.
- Test: scripts/round5_research_check.py (CTest docs.round5_research_mg613); owning feature tests per the Round 5 note
- Decision: MG-631 two-order judge.
- Informs: MG-631

**S1118** Peiyi Wang; Lei Li; Liang Chen; Zefan Cai; Dawei Zhu; Binghuai Lin; Yunbo Cao; Qi Liu; Tianyu Liu; Zhifang Sui (2023). *Large Language Models are not Fair Evaluators*. arXiv preprint arXiv:2305.17926 (v2, 30 Aug 2023). No DOI; <https://arxiv.org/abs/2305.17926>. Accessed 2026-12-02; verification: abstract (One read-only page fetch on 2026-12-02 (MG-613 research))

- Claim (Abstract): Swapping the order of candidates can change an LLM judge's ranking; the proposed calibration uses evidence before rating, balanced position calibration over both orders, and human-in-the-loop review of hard cases.
- Method: Experimental study with human annotations.
- Limitations / opposing findings: Text responses; abstract-level verification.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Run each A/B in both orders, aggregate, and escalate disagreements to the owner.
- Alternatives: Random order once.
- Test: scripts/round5_research_check.py (CTest docs.round5_research_mg613); owning feature tests per the Round 5 note
- Decision: MG-631 both orders, tie or escalation.
- Informs: MG-631

**S1119** Lin Shi; Chiyu Ma; Wenhua Liang; Xingjian Diao; Weicheng Ma; Soroush Vosoughi (2025). *Judging the Judges: A Systematic Study of Position Bias in LLM-as-a-Judge*. AACL-IJCNLP 2025 (arXiv:2406.07791, v9 11 Nov 2025). No DOI; <https://arxiv.org/abs/2406.07791>. Accessed 2026-12-02; verification: abstract (One read-only page fetch on 2026-12-02 (MG-613 research))

- Claim (Abstract): Across 15 judges and over 150,000 evaluations, position bias is not random, varies by judge and task, and depends strongly on the quality gap between candidates; repetition stability, position consistency and preference fairness are used as measures.
- Method: Large-scale empirical study.
- Limitations / opposing findings: Text and code tasks; no music.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Close song candidates are where judges flip most, so the flip rate must be recorded per provider.
- Alternatives: Assuming bias is random noise.
- Test: scripts/round5_research_check.py (CTest docs.round5_research_mg613); owning feature tests per the Round 5 note
- Decision: MG-631 flip rate per provider.
- Informs: MG-631

**S1120** David Temperley (2007). *The melodic-harmonic 'divorce' in rock*. Popular Music 26(2), 323-342 (Cambridge University Press). DOI 10.1017/S0261143007001249; <https://www.cambridge.org/core/journals/popular-music/article/melodicharmonic-divorce-in-rock/33D93CFAE1EDBC800B86318078D35F7C>. Accessed 2026-12-02; verification: abstract (One read-only page fetch on 2026-12-02 (MG-613 research))

- Claim (Abstract): Rock melodies often separate from the harmony (non-chord tones that do not resolve by step), mainly in pentatonic melodies and in verses rather than choruses; a common pattern is a stratified verse followed by a unified chorus.
- Method: Music-theoretic analysis of rock examples.
- Limitations / opposing findings: Rock repertoire; abstract-level verification.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Melody-chord fit guards and snapping must be optional and style- and section-aware (stricter in choruses).
- Alternatives: One strict chord-tone rule for every style.
- Test: scripts/round5_research_check.py (CTest docs.round5_research_mg613); owning feature tests per the Round 5 note
- Decision: MG-620, MG-621 optional fit realizations; MG-623 section-aware fit; MG-635 genre conventions.
- Informs: MG-620, MG-621, MG-623, MG-635

**S1121** David Temperley; Trevor de Clercq (2013). *Statistical Analysis of Harmony and Melody in Rock Music*. Journal of New Music Research 42(3), 187-204. DOI 10.1080/09298215.2013.788039; <https://api.crossref.org/works/10.1080/09298215.2013.788039>. Accessed 2026-12-02; verification: bibliographic record (One read-only page fetch on 2026-12-02 (MG-613 research); Crossref record (publisher page refused automated access))

- Claim (Crossref metadata record): The article presents a statistical analysis of harmony and melody in a rock corpus (title, authors, journal, volume, issue and pages confirmed).
- Method: Corpus study.
- Limitations / opposing findings: Bibliographic record only: no abstract or numbers were read; cited for its existence as a rock corpus source.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Genre presets and section-aware fit metrics should cite corpus statistics where they exist.
- Alternatives: Uncited conventions.
- Test: scripts/round5_research_check.py (CTest docs.round5_research_mg613); owning feature tests per the Round 5 note
- Decision: MG-623 section-aware fit; MG-635 rock preset conventions.
- Informs: MG-623, MG-635

**S1122** David R. Hunter (2004). *MM algorithms for generalized Bradley-Terry models*. The Annals of Statistics 32(1), 384-406. DOI 10.1214/aos/1079120141; <https://api.crossref.org/works/10.1214/aos/1079120141>. Accessed 2026-12-02; verification: abstract (One read-only page fetch on 2026-12-02 (MG-613 research); Crossref record with abstract)

- Claim (Abstract (Crossref record)): Minorization-maximization gives iterative maximum likelihood algorithms for a wide class of Bradley-Terry generalizations, with simple conditions that guarantee convergence to the unique maximum likelihood estimator.
- Method: Statistical methods paper.
- Limitations / opposing findings: Estimation method only; says nothing about listener reliability.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Owner A/B ratings can be fitted with a convergent Bradley-Terry estimator; disconnected comparison graphs need handling.
- Alternatives: Win counts only.
- Test: scripts/round5_research_check.py (CTest docs.round5_research_mg613); owning feature tests per the Round 5 note
- Decision: MG-632 Bradley-Terry ratings.
- Informs: MG-632

**S1123** Mozilla sccache contributors (2026). *sccache - Shared Compilation Cache (README)*. GitHub repository mozilla/sccache. No DOI; <https://github.com/mozilla/sccache>. Accessed 2026-12-02; verification: official page (One read-only page fetch on 2026-12-02 (MG-613 research))

- Claim (README: Usage (CMake; MSVC debug info), Installation): sccache is a ccache-like compiler cache supporting MSVC among others; with CMake 3.4+ it is set through CMAKE_C_COMPILER_LAUNCHER and CMAKE_CXX_COMPILER_LAUNCHER; MSVC builds need /Z7 debug info (CMake 3.25+: CMAKE_MSVC_DEBUG_INFORMATION_FORMAT with CMP0141 NEW); Windows installs via scoop, winget or cargo; Apache-2.0.
- Method: Project documentation.
- Limitations / opposing findings: No performance figures; behaviour with the Visual Studio generator not stated.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Use sccache only when already installed (never downloaded by the build) and switch debug info to embedded for cached configurations.
- Alternatives: No cache; a different launcher.
- Test: scripts/round5_research_check.py (CTest docs.round5_research_mg613); owning feature tests per the Round 5 note
- Decision: MG-639 build cache.
- Informs: MG-639

**S1124** Kitware (CMake documentation) (2026). *<LANG>_COMPILER_LAUNCHER (target property)*. CMake documentation (latest). No DOI; <https://cmake.org/cmake/help/latest/prop_tgt/LANG_COMPILER_LAUNCHER.html>. Accessed 2026-12-02; verification: official page (One read-only page fetch on 2026-12-02 (MG-613 research))

- Claim (Property description): The property gives a launcher command line that the build runs with the compiler and its arguments (examples distcc, ccache); it is supported by the Makefile and Ninja generators, added in CMake 3.4 and initialized from CMAKE_<LANG>_COMPILER_LAUNCHER.
- Method: Tool documentation.
- Limitations / opposing findings: Visual Studio generators are not listed as supported.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Enable the launcher only for Ninja/Makefile presets and only when the cache tool is found.
- Alternatives: Wrapper scripts replacing cl.exe.
- Test: scripts/round5_research_check.py (CTest docs.round5_research_mg613); owning feature tests per the Round 5 note
- Decision: MG-639 build cache.
- Informs: MG-639

**S1125** Kitware (CMake documentation) (2026). *CMAKE_MSVC_DEBUG_INFORMATION_FORMAT*. CMake documentation (latest). No DOI; <https://cmake.org/cmake/help/latest/variable/CMAKE_MSVC_DEBUG_INFORMATION_FORMAT.html>. Accessed 2026-12-02; verification: official page (One read-only page fetch on 2026-12-02 (MG-613 research))

- Claim (Variable description; values; CMP0141 note): Since CMake 3.25 the variable selects Embedded (-Z7), ProgramDatabase (-Zi) or EditAndContinue (-ZI) per configuration and only takes effect when policy CMP0141 is NEW before the first project() call.
- Method: Tool documentation.
- Limitations / opposing findings: Says nothing about compiler caches.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Embedded debug info makes MSVC objects cacheable without changing program behaviour.
- Alternatives: Keeping /Zi (not cacheable per S1123).
- Test: scripts/round5_research_check.py (CTest docs.round5_research_mg613); owning feature tests per the Round 5 note
- Decision: MG-639 build cache.
- Informs: MG-639

**S1126** Qwen team (Alibaba) (2026). *Qwen3.8-27B model card (thinking control)*. Hugging Face model card Qwen/Qwen3.8-27B. No DOI; <https://huggingface.co/Qwen/Qwen3.8-27B>. Accessed 2026-12-02; verification: official page (One read-only page fetch on 2026-12-02 (MG-613 research))

- Claim (Qwen3.8 Highlights (Flexible Thinking Control); Instruct (or Non-Thinking) Mode; Best Practices): Thinking is on by default and can be switched off per request with enable_thinking false; reasoning depth is set with reasoning_effort (default xhigh, also medium and low); separate sampling settings are recommended for thinking and non-thinking modes.
- Method: Vendor model documentation.
- Limitations / opposing findings: Whether LM Studio forwards these chat-template arguments was not checked; no thinking token budget is described.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: The plan stage for local Qwen should request low reasoning effort or non-thinking mode to cut the 94% reasoning share seen in pilot P1a.
- Alternatives: Leaving default thinking (4-14 minutes per plan).
- Test: scripts/round5_research_check.py (CTest docs.round5_research_mg613); owning feature tests per the Round 5 note
- Decision: MG-625 Qwen reasoning control; MG-642 real run settings.
- Informs: MG-625, MG-642

**S1127** Anthropic (2026). *Batch processing (Message Batches API)*. Claude Platform documentation. No DOI; <https://platform.claude.com/docs/en/build-with-claude/batch-processing>. Accessed 2026-12-02; verification: official page (One read-only page fetch on 2026-12-02 (MG-613 research))

- Claim (Message Batches API; Batch limitations; Pricing; Retrieving batch results): Batches run Messages requests asynchronously at 50% of standard prices, up to 100,000 requests or 256 MB; results are available when all complete or after 24 hours, expire if unfinished in 24 hours, are kept 29 days, and may come back in any order, matched by custom_id.
- Method: Official API documentation.
- Limitations / opposing findings: Not eligible for zero data retention; asynchronous results do not suit interactive stages.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Campaign checkpoints must key every request by a stable id so resume never duplicates spend, whether or not batches are used.
- Alternatives: Synchronous requests only.
- Test: scripts/round5_research_check.py (CTest docs.round5_research_mg613); owning feature tests per the Round 5 note
- Decision: MG-633 campaigns.
- Informs: MG-633

**S1128** Diataxis documentation framework (2026). *How-to guides (Diataxis)*. diataxis.fr. No DOI; <https://diataxis.fr/how-to-guides/>. Accessed 2026-12-02; verification: official page (One read-only page fetch on 2026-12-02 (MG-613 research))

- Claim (Key principles (Address real-world complexity; Omit the unnecessary; Provide a set of instructions; Describe a logical sequence; Pay attention to naming)): A how-to guide is goal-oriented: a logical sequence of actions for a real-world task, without explanation or reference digressions, titled by what it achieves.
- Method: Documentation framework guidance.
- Limitations / opposing findings: No empirical evaluation; author not named on the page.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: The song and album chapter is a sequence of reachable commands per stage, with explanations linked rather than inline.
- Alternatives: Narrative tutorial chapter.
- Test: scripts/round5_research_check.py (CTest docs.round5_research_mg613); owning feature tests per the Round 5 note
- Decision: MG-640 song and album guide.
- Informs: MG-640

### Round 5 genre preset sources (MG-635)

**S1250** Adam Scott Neal (2022). *Lo-fi Today*. Organised Sound 27(1), 32-40 (Cambridge University Press). DOI 10.1017/S1355771822000188; <https://www.cambridge.org/core/journals/organised-sound/article/lofi-today/73B4DDB240C2B2DC0A0E64249AB44325>. Accessed 2026-12-03; verification: full text (One read-only page fetch on 2026-12-03 (MG-635 research))

- Claim (1. Introduction; 2.1 Meaning through production values; 3.1 'Floating Away'): Lo-fi hip hop is described as sparse beats between about 60 and 80 BPM with deliberate imperfections (record-dust noise, rolled-off highs); the analysed track sits near 80 BPM with dry, close drums and a diatonic major four-chord loop; today's practice is mostly digital, recreating the sound of sampled records.
- Method: Analytical essay with case studies of individual tracks.
- Limitations / opposing findings: Few case studies; tempo range stated as description, not measured over a corpus; no swing measurement.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: A lo-fi hip-hop preset should default to a slow tempo band of about 60-84 BPM, sparse drums and a short diatonic chord loop.
- Alternatives: A general hip-hop tempo band (85-100 BPM).
- Test: tests/core_standalone/genre_presets_check.cpp (CTest core.genre_presets); docs/lab/engineering/rounds/round5/research/genre-presets.md
- Decision: MG-635 lofi_hiphop tempo band 60-84 BPM (default 74), sparse loop form.
- Informs: MG-635

**S1251** Emma Winston; Laurence Saywood (Crossref lists 'Lawrence') (2019). *Beats to Relax/Study To: Contradiction and Paradox in Lofi Hip Hop*. IASPM Journal 9(2), 40-54. DOI 10.5429/2079-3871(2019)v9i2.4en; <https://iaspmjournal.net/index.php/IASPM_Journal/article/view/949>. Accessed 2026-12-03; verification: abstract (One read-only page fetch on 2026-12-03 (MG-635 research); Crossref record for pages and DOI)

- Claim (Abstract): An introductory study defines lofi hip hop stylistically and aesthetically as an internet-born genre and examines its relation to nostalgia; listeners navigate its paradoxes with ease.
- Method: Cultural and stylistic study.
- Limitations / opposing findings: Abstract-level verification; no musical parameters were read.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Treat lofi hip hop as a distinct, documented genre rather than a variant of downtempo or general hip hop.
- Alternatives: Fold it into the existing downtempo profile.
- Test: tests/core_standalone/genre_presets_check.cpp (CTest core.genre_presets); docs/lab/engineering/rounds/round5/research/genre-presets.md
- Decision: MG-635 separate lofi_hiphop profile.
- Informs: MG-635

**S1252** Andrew V. Frane (2017). *Swing Rhythm in Classic Drum Breaks From Hip-Hop's Breakbeat Canon*. Music Perception 34(3), 291-302. DOI 10.1525/mp.2017.34.3.291; <https://api.crossref.org/works/10.1525/mp.2017.34.3.291>. Accessed 2026-12-03; verification: abstract (One read-only page fetch on 2026-12-03 (MG-635 research); Crossref record with abstract)

- Claim (Abstract): In 30 classic drum breaks, sixteenth-note swing was common but usually subtle, with a median swing ratio of about 1.2:1; swing did not correlate with tempo; a delayed backbeat snare appeared often on beat 2 and rarely on beat 4.
- Method: Timing measurement of 30 recorded drum breaks.
- Limitations / opposing findings: Source breaks, not finished productions; abstract-level verification.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Sample-based hip-hop beats use light sixteenth swing; a ratio near 1.2:1 maps to the swing_16th groove at amount 0.25 (ratio 1.18:1).
- Alternatives: Triplet (2:1) swing; no swing.
- Test: tests/core_standalone/genre_presets_check.cpp (CTest core.genre_presets); docs/lab/engineering/rounds/round5/research/genre-presets.md
- Decision: MG-635 lofi_hiphop groove swing_16th at 0.25.
- Informs: MG-635

**S1253** Anne Danielsen; Mats Johansson; Ragnhild Brovig; Bjornar Sandvik; Kjetil Klette Bohler (2023). *Shaping rhythm: timing and sound in five groove-based genres*. Popular Music 42(1), 20-41. DOI 10.1017/S0261143023000041; <https://www.cambridge.org/core/product/BBC410F9849DB982AEBFACEA14D38F32/core-reader>. Accessed 2026-12-03; verification: full text (One read-only page fetch on 2026-12-03 (MG-635 research))

- Claim ('The elastic feel of hip-hop: choosing, combining, manipulating and moving sounds'; 'Five genres - five ways of shaping microrhythm'): Hip-hop and contemporary R'n'B producers shape an elastic feel by moving sounds early or late against the grid, giving wide beat bins; one producer reports keeping some styles off the grid while southern trap stays close to quantized.
- Method: Interviews with producers and musicians across five genres.
- Limitations / opposing findings: Interview-based, Norwegian practitioners; no measured offsets for hip-hop.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Hip-hop and R&B presets use laid-back or swung placement with generous humanization; the trap preset stays on the grid with little humanization.
- Alternatives: Identical straight timing for every urban-pop preset.
- Test: tests/core_standalone/genre_presets_check.cpp (CTest core.genre_presets); docs/lab/engineering/rounds/round5/research/genre-presets.md
- Decision: MG-635 rnb laid_back groove; lofi_hiphop humanization; trap straight groove with low humanization.
- Informs: MG-635

**S1254** Ethan Hein (NYU Music Experience Design Lab) (2016). *Visualizing trap beats with the Groove Pizza*. NYU Music Experience Design Lab blog (wp.nyu.edu/musedlab), 27 July 2016. No DOI; <https://wp.nyu.edu/musedlab/?p=60>. Accessed 2026-12-03; verification: official page (One read-only page fetch on 2026-12-03 (MG-635 research))

- Claim (Paragraphs on the common skeleton, the doubled-tempo workaround, syncopation, and the closing paragraph on triplets and sound design (the post has no subheadings)): Trap beats are programmed at double the felt tempo (about 70 BPM felt, 140 programmed), which places the snare on beat three of the programmed bar; hi-hats run in 32nd notes with rolls and triplets; trap uses syncopation rather than swing.
- Method: Educator's analysis of example beats on a rhythm-visualisation tool.
- Limitations / opposing findings: University lab blog post, not peer reviewed; a few examples.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: A trap preset programs about 140 BPM with a half-time snare, straight (unswung) timing and a triplet percussion layer over the hi-hat grid.
- Alternatives: Programming at the felt tempo of about 70 BPM.
- Test: tests/core_standalone/genre_presets_check.cpp (CTest core.genre_presets); docs/lab/engineering/rounds/round5/research/genre-presets.md
- Decision: MG-635 trap tempo 130-160 (default 140), drums_half_time, straight groove, rg_hemiola percussion.
- Informs: MG-635

**S1255** Ben Duinker (2019). *Good things come in threes: triplet flow in recent hip-hop music*. Popular Music 38(3), 423-456. DOI 10.1017/S026114301900028X; <https://www.cambridge.org/core/journals/popular-music/article/good-things-come-in-threes-triplet-flow-in-recent-hiphop-music/99BC46987A0BF369A0A3CCFC54F1CDBB>. Accessed 2026-12-03; verification: abstract (One read-only page fetch on 2026-12-03 (MG-635 research))

- Claim (Abstract): Triplet flow is among the most salient features of contemporary hip hop and is tied to the popularity of trap music, which is characterized by sparse, slow beats; a 50-song mini-corpus surveys its traits.
- Method: Corpus survey (50 songs) and two analyses.
- Limitations / opposing findings: About vocal flow, not beats; abstract-level verification.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: A trap preset keeps the beat sparse and slow-feeling and gives triplet figures a place in the texture.
- Alternatives: Dense sixteenth-note textures.
- Test: tests/core_standalone/genre_presets_check.cpp (CTest core.genre_presets); docs/lab/engineering/rounds/round5/research/genre-presets.md
- Decision: MG-635 trap sparse roles and triplet (hemiola) layer.
- Informs: MG-635

**S1256** Stephen Hudson (2023). *Reverse Extensions and Multi-Layered Experiences of Harmony in Drake's Harmonic Loops*. Current Musicology 109/110, 74-99. DOI 10.52214/cm.v109i.10139; <https://api.crossref.org/works?query.bibliographic=Reverse+Extensions+Multi-Layered+Experiences+of+Harmony+Harmonic+Loops+Hudson&rows=3>. Accessed 2026-12-03; verification: abstract (One read-only page fetch on 2026-12-03 (MG-635 research); Crossref record with abstract (publisher page refused automated access))

- Claim (Abstract): In fixed harmonic loops of contemporary hip-hop/R&B, the bass often moves a third or more below the chord root, so the loop can be heard as extended chords or as separate harmonic and bass layers; chord identity draws on jazz chord-substitution ideas.
- Method: Music-theoretic analysis of one recording catalogue.
- Limitations / opposing findings: One catalogue; abstract-level verification; the work is analysed, never imitated.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: An R&B preset uses short fixed loops of extended (seventh and ninth) chords from the jazz grammar with an independent bass line.
- Alternatives: Triadic pop harmony.
- Test: tests/core_standalone/genre_presets_check.cpp (CTest core.genre_presets); docs/lab/engineering/rounds/round5/research/genre-presets.md
- Decision: MG-635 rnb jazz grammar, one chord per bar, anticipating bass.
- Informs: MG-635

**S1257** Trevor de Clercq (2017). *Embracing Ambiguity in the Analysis of Form in Pop/Rock Music, 1982-1991*. Music Theory Online 23(3). DOI 10.30535/mto.23.3.4; <https://www.mtosmt.org/ojs/index.php/mto/article/view/117/108>. Accessed 2026-12-03; verification: full text (One read-only page fetch on 2026-12-03 (MG-635 research); Crossref record for the DOI)

- Claim (Paragraphs 1.2, 1.7, 2.3, 2.4, 2.6): Verse-chorus form was the dominant pop/rock blueprint by 1982; the chorus is thicker in texture, higher in register and repeats its lyric and title; a prechorus is a transitional, less stable section; a bridge is a contrasting, often unstable section before the final chorus.
- Method: Music-theoretic analysis of a repertoire with competing readings.
- Limitations / opposing findings: 1982-1991 repertoire; section lengths vary by song (examples of 4-, 8- and 16-bar sections).
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Pop and rock presets use verse, prechorus, chorus and bridge sections, with chorus energy and texture above the verse.
- Alternatives: Strophic or AABA forms.
- Test: tests/core_standalone/genre_presets_check.cpp (CTest core.genre_presets); docs/lab/engineering/rounds/round5/research/genre-presets.md
- Decision: MG-635 pop form intro, verse, prechorus, chorus x2, bridge, chorus, outro; rock verse-chorus with solo.
- Informs: MG-635

**S1258** Trevor de Clercq; David Temperley (2011). *A corpus analysis of rock harmony*. Popular Music 30(1), 47-70. DOI 10.1017/S026114301000067X; <https://api.crossref.org/works?query.bibliographic=A+corpus+analysis+of+rock+harmony+de+Clercq+Temperley&rows=2>. Accessed 2026-12-03; verification: abstract (One read-only page fetch on 2026-12-03 (MG-635 research); Crossref record with abstract)

- Claim (Abstract): In a 100-song rock corpus (top 20 per decade, 1950s-1990s) analysed by two analysts with over 90 percent agreement, IV is the most common chord after I and is especially frequent immediately before the tonic.
- Method: Corpus study with statistical analysis.
- Limitations / opposing findings: Song list from one magazine ranking; abstract-level verification; no copied material used.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Pop and rock presets favour the diatonic major grammar with frequent IV, one chord per bar.
- Alternatives: Modal (dorian/mixolydian) harmony as default.
- Test: tests/core_standalone/genre_presets_check.cpp (CTest core.genre_presets); docs/lab/engineering/rounds/round5/research/genre-presets.md
- Decision: MG-635 pop and rock use the pop grammar in major keys.
- Informs: MG-635

### Round 5 features (sources added so far)

| Feature | Sources or rationale |
|---|---|
| MG-613 | S1105, S1108 |
| MG-614 | S1100, S1102 |
| MG-615 | S1114, S1116 |
| MG-619 | S1101, S1108 |
| MG-620 | S1120 |
| MG-621 | S1120 |
| MG-622 | S1108 |
| MG-623 | S1114, S1115, S1120, S1121 |
| MG-625 | S1101, S1106, S1109, S1110, S1126 |
| MG-626 | S1107 |
| MG-627 | S1107 |
| MG-628 | S1104, S1105 |
| MG-629 | S1111, S1112, S1113 |
| MG-630 | S1112, S1116 |
| MG-631 | S1117, S1118, S1119 |
| MG-632 | S1114, S1122 |
| MG-633 | S1103, S1127 |
| MG-635 | S1120, S1121, S1250, S1251, S1252, S1253, S1254, S1255, S1256, S1257, S1258 |
| MG-637 | S1101 |
| MG-639 | S1123, S1124, S1125 |
| MG-640 | S1128 |
| MG-642 | S1126 |

### Round 6 paraphrase typology source (MG-713)

**S1259** Rahul Bhagat; Eduard Hovy (2013). *What Is a Paraphrase?*. Computational Linguistics 39(3), 463-472 (ACL Anthology J13-3001). DOI 10.1162/COLI_a_00166; <https://aclanthology.org/J13-3001/>. Accessed 2026-12-05; verification: full text (Research source check of the full paper on 2026-12-05 (research/paper 13d53346, redteam-verification.md, section 'MG-713 source check'))

- Claim (section 2 pp. 464-469; Table 1 p. 470): Quasi-paraphrases fall into 25 lexical classes, each defined by the change it makes (for example synonym substitution, function word variation, change of voice, verb/noun conversion, change of modality); function word variation changes only function words.
- Method: Typology built from manual analysis of paraphrase pairs in existing corpora, with class frequencies.
- Limitations / opposing findings: English only; class boundaries are definitional and some rewrites fit more than one class; frequencies come from the authors' samples.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Rewrite templates tagged with one strictly meaning-preserving class each keep every explicit brief target, so parser differences on the paraphrases are parser faults, not brief changes.
- Alternatives: Model-written paraphrases; untyped ad hoc rewrites.
- Test: scripts/experiments/validity.py paraphrase check-typology (CTest governance.r6_paraphrase_typology); tests/r6/metamorphic/briefs/README.md; experiment E42
- Decision: MG-713 (E42) tags each paraphrase template with one used class (synonym_substitution or change_of_voice) or the untyped scope form filler_insertion; generator version 2 retagged fw_filler, fw_tempo_of, fw_key_of and vn_length to fit the paper's definitions.
- Informs: MG-713

### Round 6 key-profile source (MG-876)

**S1260** Joshua Albrecht; Daniel Shanahan (2013). *Pitch Distributions in Melodies and Harmonies of Major and Minor Keys (key-finding profiles)*. Music Perception 31(1). DOI 10.1525/mp.2013.31.1.59; <https://doi.org/10.1525/mp.2013.31.1.59>. Accessed 2026-12-06; verification: bibliographic record (MG-876 plan step 2026-12-06: the DOI resolves to a closed-access publisher page (HTTP 403 to an automated fetch) and the scholarly index lists no open full text, so the profile table was not read; bibliographic record only)

- Claim (profile table (major and minor key profiles); not read, pending verification): Key profiles derived from a corpus of the first and last eight measures of pieces, matched by Euclidean distance; values not recorded here because the table was not read.
- Method: Corpus-derived pitch-class distributions; Euclidean matching (per MG-736 red-team findings 1 and 5).
- Limitations / opposing findings: Not verified: the profile values must be checked verbatim against the article's table before any use; the model reads the first and last eight measures, not whole passages.
- Provenance / licence: Cited only; no values or text copied.
- Design hypothesis: A third profile with Euclidean matching gives key experiments a profile-sensitivity check beside Krumhansl-Kessler and Temperley.
- Alternatives: Krumhansl-Kessler 1982 and Temperley 1999 profiles (shipped in MG-736).
- Test: core.r6_key_as_profile_verified (planned, blocked until the table is read); core.r6_key_modes keeps `as` refused (key.unknown_option)
- Decision: MG-876 blocked at plan: `as` stays refused until a person or agent reads the article's table and records the 24 values in the verification fixture.
- Informs: MG-876

### Round 6 features (sources added so far)

| Feature | Sources or rationale |
|---|---|
| MG-713 | S1259 |
| MG-876 | S1260 |

## Excluded candidates (not counted)

| Candidate | Reason |
|---|---|
| Pearce (2005) PhD thesis, City University London | Not located in this pass; Pearce 2018 (S006) used instead. |
| Pearce & Wiggins (2001) AISB evaluation framework paper | No record of the paper or proceedings pages found. |
| Horner & Goldberg (1991) GA computer-assisted composition, ICGA | Not searched in time; replaced by S050. |
| Goodchild & McAdams (2018) Perceptual processes in orchestration (Oxford Handbook) | DOI only in a secondary list; preprint unreadable; S060 used. |
| Voss & Clarke (1978) JASA 63:258 (1/f music pleasingness) | Not verified; pleasingness claim therefore not made. |
| Bjorklund SNS timing paper (Euclidean algorithm origin) | Not verified. |
| Miranda CAMUS cellular automata work | Not verified. |
| MCP revision 2025-11-25 (legacy) pages | Not fetched separately; must be fetched before implementing legacy initialize fallback (MG-182). |
| Anthropic Usage Policy and privacy.claude.com retention articles | Linked from S072 but not fetched. |
| SMF RP-001 and GM1 technical content | Requires downloading MIDI Association PDFs (owner action); only pages S085/S086 verified. |
| Initial survey R10: Recent advances in music generation (Artif. Intell. Review 2026) | Not re-verified in the MG-140 pass; remains in the initial survey only. |
| Initial survey R11: Constraining Generative Models survey (IJCAI 2026) | Not re-verified in the MG-140 pass. |
| Initial survey R12: Pachet research notes page | Not re-verified; primary papers S045/S046 used instead. |
| Initial survey R19: Briot, Hadjeres & Pachet, Deep Learning Techniques for Music Generation | Not re-verified; out of active scope (no neural training). |
| Initial survey R20: Empirical study on perception of AI-generated music (CIKM 2022) | Not re-verified in the MG-140 pass. |
| Cubase Pro 16 help: Handling Several MIDI Parts (Steinberg) | Automated retrieval (2026-11-30, MG-409) returned only the site navigation, not the article body; not relied on. |
| Logic Pro User Guide: Arrangement markers overview (Apple) | Automated retrieval (2026-11-30, MG-432) returned only the guide's table of contents, not the article body; not relied on. |
| Cubase Pro 14 help: Arranger Track (Steinberg) | Automated retrieval (2026-11-30, MG-432) returned only the site navigation, not the article body; not relied on. |
| Bitwig Studio user guide: arranger chapter | Guessed URL returned HTTP 404 (2026-11-30, MG-432); not searched further. |
| Scarr, Cockburn, Gutwin and Quinn, Dips and ceilings (CHI 2011) | Publisher page refused automated fetch (HTTP 403, 2026-12-01, MG-583) and the metadata record had no abstract; not relied on. |
| Kelleher and Pausch, Stencils-based tutorials (CHI 2005) | Publisher page refused automated fetch (HTTP 403, 2026-12-01, MG-583) and the metadata record had no abstract; not relied on. |
| Logic Pro User Guide: Main window interface (Apple) | Automated retrieval (2026-12-01, MG-583) returned only the guide's navigation, not the article body; not relied on. |
| Adams, On the Metrical Techniques of Flow in Rap Music (Music Theory Online 15.5, 2009) | Fetched 2026-12-02 (MG-613); concerns rap vocal delivery, not instrumental preset conventions; not relied on. |
| Wickelmaier and Umbach (2009) AES 126th Convention paired-comparison paper | Exact title not captured in the lab review and not re-fetched (MG-613); Bradley-Terry sources S039 and S1122 used instead. |

**S815** The Qt Company (living document (Qt 6)). *QThreadPool Class (Qt 6)*. Qt 6 documentation. DOI none; <https://doc.qt.io/qt-6/qthreadpool.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-547 research); start, tryStart, maxThreadCount and tryTake descriptions read.)

- Claim (QThreadPool::start, tryStart, maxThreadCount, tryTake): start() runs a runnable on a free thread or otherwise adds it to a run queue (ordered by an optional priority) without a documented size bound; tryStart() never queues and returns false when no thread is free; maxThreadCount bounds the threads (at least one); tryTake() removes a runnable that has not started.
- Method: Framework API documentation.
- Limitations / opposing findings: Describes the pool, not the process-wide QtConcurrent usage pattern; the absence of a stated queue bound is read from the documentation, not measured.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: A studio job list needs a bounded waiting queue that refuses at once and a cancellation that removes waiting work, which the global pool does not provide; an own fixed pool in the Qt-free core gives both and is testable in the core-only build.
- Alternatives: QThreadPool with maxThreadCount plus tryTake (no queue bound or refusal; Qt dependency in the core); std::async (unbounded threads).
- Test: core.jobs_standalone (bounds, refusal, cancel before start); test_async_jobs
- Decision: MG-547: mg::jobs::JobScheduler (1..16 workers, 1..4096 waiting, jobs.queue.full) replaces QtConcurrent::run in the studio job list.
- Informs: MG-547

**S816** The Qt Company (living document (Qt 6)). *Threads and QObjects (Qt 6)*. Qt 6 documentation. DOI none; <https://doc.qt.io/qt-6/threads-qobject.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-547 research); QObject reentrancy, per-thread event loop and signals and slots across threads read.)

- Claim (QObject Reentrancy; Per-Thread Event Loop; Signals and Slots Across Threads): Widget classes are not reentrant and are used only from the main thread, where the application's event loop runs; a queued connection or a posted event runs in the receiver's thread when its event loop reaches it, which is how worker threads hand results to the main thread.
- Method: Framework API documentation.
- Limitations / opposing findings: States the threading rules, not responsiveness targets; does not forbid long work on the main thread, it only explains the consequences of the event-loop model.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Job bodies and the durable store run on worker or writer threads and report back by queued calls to the owning widget or document, so the UI thread only paints and processes input (autocreator.md section 4).
- Alternatives: Blocking waits on futures from the UI thread (freeze); polling timers (latency, wake-ups).
- Test: test_async_jobs (UI turnaround under saturated workers); test_studio_autosave offThreadStoreIsHonest
- Decision: MG-547: JobManager and StudioDocument receive worker results with QMetaObject::invokeMethod(..., Qt::QueuedConnection).
- Informs: MG-547

**S817** Microsoft (living document (page updated 2025)). *TerminateThread function (processthreadsapi.h)*. Microsoft Learn, Win32 API reference. DOI none; <https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-terminatethread>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-547 research); Remarks read.)

- Claim (TerminateThread, Remarks): Terminating a thread gives it no chance to run user-mode code; locks it holds (critical sections, the heap lock) are not released and process or DLL state can become inconsistent, so the function is for extreme cases only.
- Method: Platform API documentation.
- Limitations / opposing findings: Windows-specific; argues against forced termination but gives no guidance on cooperative designs.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Cancellation must never kill a worker; a running job is asked to stop and shutdown joins every worker, so the database writer, heap and SQLite locks stay consistent.
- Alternatives: Killing a worker on timeout (rejected); running jobs in child processes (heavier; used only for the existing sandboxed workers).
- Test: core.jobs_standalone shutdown with running and waiting jobs; test_async_jobs destructionDrains
- Decision: MG-547: no pre-emptive cancellation (non-goal in the spec); shutdown cancels waiting jobs, flags running ones and joins.
- Informs: MG-547

**S818** Microsoft (living document (page updated 2025)). *Memory Limits for Windows and Windows Server Releases*. Microsoft Learn, Win32 memory management. DOI none; <https://learn.microsoft.com/en-us/windows/win32/memory/memory-limits-for-windows-releases>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-548 research); address-space table and Windows 11 physical memory limits read.)

- Claim (Memory and Address Space Limits table; Physical Memory Limits: Windows 11): A 64-bit process on current x64 Windows has 128 TB of user-mode address space; physical memory limits depend on the edition (for example 128 GB for Windows 11 Home, 2 TB for Pro).
- Method: Platform documentation.
- Limitations / opposing findings: Gives ceilings, not the RAM of a given machine; the practical bound is installed RAM plus paging file (commit limit), which varies per host.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Address space is never the constraint for the studio; installed memory is, so caps are byte budgets the owner can set (16 MB to 64 GB) rather than fixed step counts.
- Alternatives: Caps as a fraction of installed RAM (changes behaviour between machines without the owner choosing); no caps (200 copies of a 1M-note song can exceed typical RAM).
- Test: core.memory_budget_standalone (validation range); test_memory_budget
- Decision: MG-548: undo history 512 MB and rendered audio 256 MB by default, each 16 MB..64 GB from settings.
- Informs: MG-548

**S819** Microsoft (living document (page updated 2025)). *Detecting the Remote Desktop Services environment*. Microsoft Learn, Win32 Remote Desktop Services. DOI none; <https://learn.microsoft.com/en-us/windows/win32/termserv/detecting-the-terminal-services-environment>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-549 research); the SM_REMOTESESSION example and the RemoteFX vGPU caveat with the GlassSessionId check read.)

- Claim (IsRemoteSession example; RemoteFX vGPU note; IsCurrentSessionRemoteable example): Applications in a remote session should drop unnecessary graphic effects; GetSystemMetrics(SM_REMOTESESSION) detects a remote session, but on Windows 8 and later a session using RemoteFX vGPU is reported as local, so the process's session id should also be compared with HKLM\System\CurrentControlSet\Control\Terminal Server\GlassSessionId.
- Method: Platform documentation with sample code.
- Limitations / opposing findings: Describes detection, not notification of a session that changes while running; polling or WTS session notifications are needed for that.
- Provenance / licence: Cited and paraphrased only; no text copied.
- Design hypothesis: Checking both conditions every 2 s while the accelerated path is in use detects a Remote Desktop connection made after start, including RemoteFX sessions, at negligible cost.
- Alternatives: WTSRegisterSessionNotification with a native event filter (event-driven, more plumbing); SM_REMOTESESSION alone (misses RemoteFX, MG-429's previous check).
- Test: test_render_fallback remoteSessionStartingLaterFallsBack (simulated reader); real RDP owner-pending
- Decision: MG-549: gui::isRemoteSessionNow() = SM_REMOTESESSION or session id != GlassSessionId, used by the probe and the 2 s watch.
- Informs: MG-549
