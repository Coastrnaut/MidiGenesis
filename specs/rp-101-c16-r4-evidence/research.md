# Research: Evidence C16-R4 (RP-101)

## R1. Baseline
- Decision: 3 counted / 1 direct (Gouyon and Dixon indirect, Dixon et al. indirect, Yang and Lerch direct); the
  ballroom pair is one line of evidence. Ledger and matrix agree.

## R2. Candidates and checks
- Nelias et al. 2022 (doi:10.1038/s42005-022-00995-z): Crossref + OpenAlex; hash prefix `248a479c203b`; read Fig. 1,
  Fig. 2 and text p. 3 (downbeat delay and swing ratio vs tempo; nonlinear trend peaking near 160 bpm).
- Srinivasamurthy et al. 2017 (doi:10.3389/fdigh.2017.00020): Crossref; hash prefix `b90624e143ae`; read Sec 3
  (tempo classes, p. 5), Tables 4-5 (p. 6): 151 excerpts, lay classes 10-60 / 60-150 / >150 matras per minute, cycle
  durations 2.2-69.7 s.
- Polak et al. (doi:10.3758/s13423-016-1093-7): Crossref (online 2016, issue 2017); hash prefix `82f0042f1e32`; read
  Abstract and Results/Discussion pp. 476-479 (15 jembe performances; onset frequency vs metrical accent).
- Rationale: FR-002; numbers checked in the text.

## R3. Directness and entailment
- Decision: Nelias proposed direct (symbolic transcriptions), entailment narrowed: a single fixed swing or delay value
  misfits even within one style, which supports "avoid universal thresholds" but not "condition on genre" by itself.
  Srinivasamurthy and Polak proposed indirect (audio-derived annotations), entailment: typical tempo or onset
  statistics are tradition-specific, so universal thresholds misjudge some traditions. All `music_domain: true`;
  scout labels (direct) kept in a note.
- Rationale: umbrella definition and the reviewer's indirect labels for the audio ballroom studies.

## R4. Argument note
- Decision: <= 4 sentences: the counted ballroom line (one corpus) plus Yang and Lerch's reference-distribution
  evaluation carry the reason; the new non-Western and within-style lines are pending re-review; the counterevidence
  (54 of 698 outliers; moderate syncopation optimal) is answered by soft, tolerance-based, style-relative ranges and
  non-monotone targets; the 79% figure stays attributed to the other paper.

## R5. No new search
- Decision: verification queries only (tag RP-101).

## Audit trace (filled in Phase B)

| Work | Identity | sha256 match | Locator read | Directness | Decision | Reason |
|---|---|---|---|---|---|---|
| doi:10.1038/s42005-022-00995-z Nelias 2022 | Crossref + OpenAlex W4302362833; match | yes (248a479c...) | Fig. 1-2, p. 3; Methods | direct (symbolic transcriptions) | merged (revision 3, scout-theory), pending re-review | Entailment narrowed to within-style (tempo) dependence (FR-012); context corrected to the corpus |
| doi:10.3389/fdigh.2017.00020 Srinivasamurthy 2017 | Crossref + OpenAlex W2765705850; match | yes (b90624e1...) | Sec 3 p. 5; Tables 3-5 p. 6 | indirect (audio annotations; scout said direct) | merged (revision 3, scout-theory), pending re-review | Finding corrected: the 2.2-69.7 s range is for ektal cycles, not all tals |
| doi:10.3758/s13423-016-1093-7 Polak 2016/2017 | Crossref (online 2016-07-06; vol 24, 2017, pp. 474-480) + OpenAlex W2468584096; match | yes (82f0042f...) | Abstract; pp. 476-479 | indirect (audio onset data; scout said direct) | merged (revision 3, scout-theory), pending re-review | First author is London (London, Polak, Jacoby); year 2016 kept with issue year noted in venue |

## Round-3 review (review-round3-C16.json) applied

- C16-R4 `revised_text` adopted: "Because style- and tempo-conditioned reference ranges avoid universal thresholds."
  (lead decision 2; logged in `wording_log`). Status stays "supported".
- Nelias et al. 2022 revised for R4: tempo dependence within one genre, trend unchanged across bebop, swing and
  hardbop (p. 3), soloist swing ratios mostly below 1.5; counts on R4 only under the new wording. Directness rule
  stated in its limitations: a note-level symbolic dataset is direct; onset or beat annotations of audio are indirect.
- Srinivasamurthy et al. 2017: "far wider than common Western defaults" removed; overlapping lay boundaries and lay as
  a within-tradition conditioning variable added; ektal 14.43-69.73 s (HMR1) and 2.23-4.11 s (HMRs).
- London, Polak and Jacoby: "15 performances of three pieces" (about 42,297 onsets); the Western contrast is a
  literature comparison.
- argument_note revised (no "pending"; Nelias as tempo conditioning within a genre; soft, non-monotone answer kept).
- Round-3 counts for C16-R4: 6 counted (Gouyon and Dixon, Dixon et al., Yang and Lerch, Srinivasamurthy, London et
  al., Nelias), 2 direct (Yang and Lerch, Nelias); 5 independent lines (ballroom, Yang-Lerch, Hindustani, Malian,
  jazz). Contrary: Witek et al. 2014 (moderate syncopation), Gouyon and Dixon (54 of 698 outside range; 79% cited).

## Red team RP-153 (redteam-C16.json) answered

- Verdict narrow accepted: C16-R4 `revised_text` set to the red team's proposed wording (soft defaults, noisy labels,
  closeness reported as fidelity, not quality); logged; status narrowed.
- Verified merges (contrary, `merged_from` "redteam-RP-153", revision 3, awaiting re-review):
  - Sturm 2013: OpenAlex W3102568015; docs/pdf/repro-sturm-gtzan-1306.1461.pdf sha256 ce8c32d8...; Sec 2.4 and
    Sec 4.2 read.
  - Multitrack Music Transformer (also under C16-R2): sha256 fb163d62...; Sec 4.3 and Tables 2-3 read.
  - Loughran and O'Neill 2017: Crossref and OpenAlex W2755104607; docs/pdf/jcms2017-limitations-generative-eval.pdf
    sha256 901119b9...; Sec 3 read.
- Yang and Lerch entailment narrowed to reference-relative evaluation.
- must_answer: MidiGenesis preset tempo ranges are hand-set general-practice conventions (genre_profiles source label),
  not corpus-derived; out-of-range tempos are allowed with a note (song.cpp). No corpus label noise enters them; they
  are not validated against a corpus. Inside a range = conformity (fidelity), not quality.
- Counts unchanged: C16-R4 6 counted, 2 direct; contrary 2 + 3 merged pending re-review.

## Review round 4 (review-round4-C16.json, 2026-12-03)

- Code facts re-counted at the pin (git show 6e97dd06:src/generators/genre_profiles.cpp, parsed per profile block):
  52 profiles, 24 labelled 'general practice convention' (19 of the 42 in newProfiles, 5 of the 10 historical) and 28
  citing source-register entries (S001, S017, S020, S021, S048, S049, S052-S055, S058, S059: theory, method or
  single-study sources, none a tempo corpus). The reviewer's '19 of 40, 21 sourced' counts only part of the list; the
  record states the full count. HEAD adds 5 profiles after the pin (not counted).
- Tolerance by component: song.cpp:105 allows out-of-range tempo with a note; ai.cpp:345 warns beyond +-10%;
  genre_specialist.cpp:55-70 scores tempo met/missed with 0.01 BPM tolerance and 495-510 proposes clamping. Stated in
  argument_note and the must_answer response. 'non-monotone targets' dropped (no code or experiment reference).
- Sturm: 22-point drop from artist filtering and repetitions (Sec 4.2 re-read), not the mislabelings; the 'JNMR 2014
  journal version' claim dropped (DataCite IsVersionOf target has a different title).
- MMT: 'did not reliably track listener ratings'; published DOI 10.1109/icassp49357.2023.10094628 (Crossref).
- Nelias: direct, supports the tempo half of R4 only (lead decision 2026-12-03; review round 4 records supports).
  R4: 6 links, 5 independent lines, 2 direct.
- source_url added to the three R4 merges (Loughran and O'Neill galley PDF sha256 matches the cache); answer_type
  codes on every R4 item.

## Review round 5 (review-round5-C16.json, 2026-12-03)

- Review round 5 confirmed the R4 count: 6 links in 5 independent lines, 2 direct (Yang-Lerch; Nelias tempo half). It also confirmed the code facts at 6e97dd06 (song.cpp:105, ai.cpp:345-347, genre_specialist.cpp:55-70 and 495-510) and the profile count of 52/24/28.
- T033: the Nelias directness_note now cites the umbrella definition in specs/rp-001-evidence-round2/spec.md (the study tests the mechanism on symbolic music or on LLM-driven music generation). The former "music-claim rule" wording, which would have made JukeDrummer direct, is gone from C16.json.
- T034: the argument_note and the must_answer response now say "theory, method, composer-writing or single-study sources" (S059 is Reich's collected writings).
- T035: the revision-3 Gouyon 54/698 contrary entry (ismir:2004-151) now carries source_url https://archives.ismir.net/ismir2004/paper/000151.pdf, cache_sha256 a5f76452... (the same as the parent link) and access full_text.
- Counts unchanged: R4 6/2.

## Lead paper-vs-code audit: tempo ranges (2026-12-03, main 9f61236b)

- Verified in src/ at main 9f61236b:
  - `src/orchestration/genre_specialist.cpp:55-70` scores tempo as met or missed against [tempoMin - 0.01, tempoMax + 0.01].
  - 181-200 treats a hard user tempo outside the range as an explicit exception record.
  - 495-545 proposes a staged plan revision that clamps every tempo into the range.
  - `src/generators/song.cpp:105` keeps an out-of-range tempo with a note.
  - `src/ai/ai.cpp:345-347` warns only beyond 0.9 x min or 1.1 x max and keeps the explicit choice.
- T037: R4 revised_text no longer calls the ranges soft throughout; it states the per-component behaviour. Logged in wording_log.
- T038: the argument_note and red-team response item 9 were made component-specific in the same way. Item 8 already stated the hard check.
- Counts unchanged (R4 6/2).

## Review round 7 (review-round7-C16.json, 2026-12-03)

- **T040.** argument_note: the duplicated tempo clause is removed, so the tempo behaviour is stated once. Code citations are now exact at main 9f61236b:
  - genre_specialist.cpp:56-71 (met/missed at 0.01 BPM);
  - genre_specialist.cpp:497-545 (staged clamp candidate, only when the status is 'missed');
  - ai.cpp:345-347;
  - the exception path, genre_specialist.cpp:181-200 and 327-343: a hard user tempo or a stated exception is recorded as 'excepted'.
- **T041.** revised_text and the must_answer red-team item now carry the exception path and 'staged, not applied'. wording_log entry added.
- **T042.** Three R4 red-team contrary entries (Sturm, MMT, Loughran and O'Neill) now read 'reviewed (review rounds 4-5)'. Counts unchanged: R4 6/2.
