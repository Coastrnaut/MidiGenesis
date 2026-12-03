# Research: Evidence C16-R2 (RP-099)

## R1. Baseline
- Decision: 2 counted / 0 direct (PopMAG, JukeDrummer, both indirect); SyncTrack and Lattner and Grachten in `links`
  as partial, not counted. Ledger and matrix agree.

## R2. Candidate Makris et al. 2022 (doi:10.1007/978-3-031-03789-4_12; arXiv 2202.04464)
- Decision: identity via Crossref (published chapter, EvoMUSART 2022, LNCS) and OpenAlex W4225759400; read the
  arXiv preprint (open access) at Sec 3 (p. 5), Sec 5 metrics (p. 9) and Tables 3-4 (pp. 11-13); compare the two
  cached copies (`arxiv-2202.04464.pdf`, `ax-2202.04464.pdf`) against `cache_sha256` (prefix `e89b8a4ff2e0`).
- Rationale: FR-002; same study in preprint and published form counts once; published record wins for identity.
- Alternatives: read the Springer chapter (rejected: not open access).

## R3. Verdict rule
- Decision: "supports" only if a reported measure relates generated drums to the bass/guitar conditioning tracks
  (e.g. a groove-consistency term computed across tracks, or listener grooviness "with the given accompaniment");
  "partial" if all measures are within-track or against reference drums. The candidate's own limitation (groove
  consistency mixes within- and cross-track similarity) is kept. The 41-listener result is cited as that system's
  listening result only.
- Rationale: mirrors the reviewer's treatment of Lattner and Grachten (reconstruction vs reference, not counted).
- Alternatives: accept the scout verdict (rejected: the reviewer already rejected a similar inference once).

## R4. Directness
- Decision: direct (symbolic drum generation conditioned on symbolic tracks, Lakh MIDI subset); `music_domain: true`.
- Rationale: umbrella definition; no reviewer label for this work.

## R5. No-direct closure (conditional)
- Decision: only if the candidate is dropped or merged as partial/indirect. Sources: OpenAlex search and Crossref
  query (optionally arXiv listing via OpenAlex); >= 6 queries such as "conditional drum generation symbolic bass",
  "multi-track symbolic rhythm alignment between tracks", "accompaniment generation onset alignment MIDI",
  "inter-track rhythmic consistency generation", "groove consistency multitrack MIDI", "drum accompaniment
  conditioned on bass symbolic". Each logged with `RP-099`; one-line closure string in C16.json.
- Rationale: umbrella rule (>= 6 queries, >= 2 sources); lead rule: one-line string, trail in the search log.

## R6. Argument note and proposed rewording
- Decision: note names PopMAG and JukeDrummer (counted), Lattner and Grachten only as "partial, not counted", and
  Makris 2022 as "pending re-review" with its measure caveat; concedes MuseGAN overshoot, Makris 2019 metre-only
  adequacy and JukeDrummer's single-reference limit. The reason's `revised_text` and the claim's "no symbolic
  evidence" clause stay; if Makris 2022 is merged as supports, a proposed rewording ("one symbolic study, pending
  re-review, ...") is recorded below for the lead.

## Audit trace (filled in Phase B)

| Work | Identity (registry, id) | sha256 match | Locator read | Directness | Verdict | Decision | Reason |
|---|---|---|---|---|---|---|---|
| doi:10.1007/978-3-031-03789-4_12 Makris 2022 | Crossref (LNCS 13221 pp. 179-194, 2022) and OpenAlex W4225759400; match | yes (e89b8a4f..., both cache copies) | Sec 5 metrics + listening setup pp. 9-10; Table 3 p. 12; Table 4 p. 13 | direct | supports (FR-013: Grooviness rating with the given guitar and bass; groove consistency includes conditioning tracks) | merged (revision 3, scout-music), pending re-review | No with/without-conditioning comparison; GC mixes within- and cross-track similarity, reported as distance to reference; round-2 screening row had excluded it as single-part only (contradicted by the paper's metric definition); new include row appended, old row kept |

## Proposed rewording for the lead (filled in Phase B if applicable)

Not applied: `revised_text` and the claim's clause stay unchanged until re-review (FR-011). Apply only if the re-review
counts Makris et al. 2022 as a supporting symbolic link.

- C16-R2 `revised_text`, proposed: "Because, in learned generators, conditioning one part on other parts or on shared
  context yields measurable cross-part relations (chord agreement with a shared progression and rated rhythmic fit of
  drums to bass and guitar in symbolic systems; beat alignment with the accompaniment in an audio system); no symbolic
  study isolating rhythmic alignment between parts against an unconditioned baseline was found."
- Claim clause, proposed: replace "no symbolic evidence was found for rhythmic alignment between parts" with "symbolic
  evidence for rhythmic fit between parts is limited to one conditioned drum generator without an unconditioned
  baseline".
- If the re-review rejects the link: keep both texts, and the C16-R2 closure search reopens (at least 6 queries across
  2 or more sources, tag RP-099, one-line `no_direct_search`).

## Round-3 review (review-round3-C16.json) applied

- The proposed rewording above is **superseded**. Lead decision 3 adopted the review's texts, both logged in
  `wording_log`: C16-R2 `revised_text` ("…listener-rated rhythmic fit in a symbolic system); no symbolic
  onset-alignment measure between parts was found.") and the review's `revised_claim`.
- Makris et al. 2022 corrected: only the Grooviness rating is cross-part. Groove consistency is defined in one
  sentence (formula not specified) and reported as distance to the reference value, so it measures fidelity, not
  alignment. No unconditioned control. Same group as Makris et al. 2019. `lead_fix` set.
- PopMAG and JukeDrummer relabelled direct (`lead_fix` "directness per C16 rule (round-3 review)"; lead decision 1).
- The round-2 Makris exclude row in screening-C16.csv is prefixed "superseded by RP-099 include row per
  review-round3-C16:"; it is kept, not deleted.
- Round-3 counts for C16-R2: 3 counted (PopMAG, JukeDrummer, Makris 2022), all 3 direct. Not counted: SyncTrack
  (indirect, model comparison only) and Lattner and Grachten (partial). Contrary: MuseGAN, Makris 2019, JukeDrummer
  (one reference drum part).

## Red team RP-153 (redteam-C16.json) answered

- Verdict concede accepted: C16-R2 `revised_text` conceded (weak discrimination of some symbolic cross-part metrics,
  overshoot, no study of onset alignment between generated symbolic parts or of rule-based role rhythms); logged.
- Verified merges (contrary, `merged_from` "redteam-RP-153", revision 3, awaiting re-review):
  - MuseGAN shuffled-pairing check: Crossref match; docs/pdf/ax-1709.06298.pdf sha256 78d6c79b...; train vs train
    (shuffled) rows read (1.57/1.59, 1.58/1.59, 1.51/1.56, 1.10/1.14, 1.02/1.12, 1.04/1.13).
  - Multitrack Music Transformer: OpenAlex W4372259826; docs/pdf/2207.06983.pdf sha256 fb163d62...; Table 3 (raw text
    order ground truth 93.05, MMM 91.90, REMI+ 92.90, MMT 92.09) and Sec 4.3 read.
- doi:10.2307/843786: paywalled, not read; screening row records it as not merged.
- must_answer: TD conceded; the counted links rest on large conditioning effects (PopMAG 0.647 vs 0.181; JukeDrummer
  0.34 vs 0.11) and one listener rating; per-metric shuffled or unconditioned baselines are required.
- Counts unchanged: C16-R2 3 counted, 3 direct; contrary 3 + 2 merged pending re-review.

## Review round 4 (review-round4-C16.json, 2026-12-03)

- Status 'replaced': the original reason ('Because role rhythms coordinate tracks.') is abandoned (red team RP-153
  concede); note records it. The replacement is a distinct because: cross-part relations have metrics that separate
  systems by more than their noise, checked against shuffled or unconditioned baselines; it no longer repeats the
  claim's effect sentence. 'no study found measures' replaces 'no study measures'.
- argument_note: PopMAG 0.647 vs 0.181 is a representation contrast under identical chord conditioning, not a
  conditioning effect (Table 5 rows share chords); JukeDrummer is the only with/without-conditioning contrast. MMT:
  groove closeness order (REMI+ > MMT > MMM) matches listeners; only pitch metrics disagree.
- Directness: JukeDrummer indirect (audio; every review round; lead decision 2026-12-03); PopMAG direct. Counts: R2 3
  counted, 2 direct.
- MMT published DOI verified on Crossref (10.1109/icassp49357.2023.10094628, ICASSP 2023 pp. 1-5); MuseGAN
  system-vs-data gap (scratch composer 1.37 vs train 1.57, Table 2 read); source_url added to both merges and to the
  PopMAG and JukeDrummer links (counting fields kept).
- redteam_responses: must_answer, directness_disputes, verdict and MMT corrected; answer_type codes on every item.

## Review round 5 (review-round5-C16.json, 2026-12-03)

- revised_text replaced by the reviewer's wording_proposals.r2_revised_text ('metrics that move with how the parts are
  generated'; 'by more than their noise' dropped because JukeDrummer reports no spread).
- argument_note: the reviewer's sentence (PopMAG about 20 times its spread; JukeDrummer no spread; Makris 2022 by a
  small margin; MuseGAN TD moved 1-10%; a gap on one metric says nothing about another); MMT MMM vs MMT within
  overlapping intervals; the red-team item doi:10.2307/843786 point stated (alignment is not a universal target), its
  answer_type recoded c.
- MuseGAN bearing: composer and hybrid models differ from data; jamming sits at the training value; authors read smaller
  TD as better.
- PopMAG entailment 'representation, under identical chord conditioning'; PopMAG and JukeDrummer directness notes cite
  the umbrella definition (specs/rp-001-evidence-round2/spec.md).
- JukeDrummer Sec 7 contrary entry: source_url, cache_sha256 and access added from the parent link.
- BandCondiNet (arXiv 2407.10462v2; OpenAlex W4415445931; ESWA 2025, doi 10.1016/j.eswa.2025.130059): full text read
  and cached (docs/pdf/arxiv-2407.10462.pdf, sha256 383528ab...). Table 6: w/o CTT lowers CA 0.4946 -> 0.4844 (32-bar)
  and 0.4024 -> 0.3855 (64-bar); authors call the drop significant (one-tailed t-test). Table 4: CA below FIGARO on
  32-bar. Added as a C16-R2 link (verdict_proposed supports, direct, revision 3, awaiting re-review); not counted until
  a review records it. It is a harmonic, reference-relative metric, so the onset-alignment gap stays open.
- Three round-4 search-log lines rewritten to the schema fields; two new lines and one screening row added.

## Review round 6 and supplementary red team redteam-RP-153-R2 (2026-12-03)

- **Review round 6** counts BandCondiNet as direct support, so R2 is now 4 counted, 3 direct. Changes applied (T048):
  - locator corrected to Sec 5.1 (CA definition), plus Sec 3.1.1/Eq. 1 for the chord condition and Sec 4.1 for the four-track limit;
  - finding, entailment and limitations taken from the reviewer's wording, which identifies CA as condition adherence and records no SD/CI and no correction across 8 metrics x 3 ablations;
  - `source_url` pinned to https://arxiv.org/pdf/2407.10462v2; venue ESWA 299:130059;
  - review_status set to reviewed; screening row updated.
- **Red team** (verdict narrow; T045-T047, T049-T050): R2 `revised_text` was rewritten from the red team's proposed wording, with three changes:
  - BandCondiNet added (counted);
  - the Makris 2022 above-real ratings added;
  - the SyncTrack sentence moved to the argument_note, since SyncTrack is a partial link and not counted.
- The reason now claims computability and responsiveness, not validity. Counted measures are part-to-condition (PopMAG, BandCondiNet), part-to-reference (JukeDrummer) or ratings (Makris 2022), none part-to-part. Each cross-part metric is to be reported with a shuffled-pairing and a real-music reference. Deterministic role-rhythm alignment holds by construction (rule conformance).
- Five works were merged as contrary entries (`merged_from` redteam-RP-153-R2, revision 3, awaiting re-review). Each was verified independently: OpenAlex id, download hash-identical to the cache, passages read.
  - **Salem et al. 2025** (W4416235016): Unique PC Ratio was not separated from ground truth without chords. Their PCS did move with chord conditioning (0.248 -> 0.261-0.360; ground truth 0.402), so the response is narrowed (b), not a blanket concession.
  - **COCOLA** (W4408345573): FAD (CLAP) was best for Random on both test sets. GMSDI scored below Random only on MoisesDB.
  - **Jacoby, Polak and London 2021** (W3192385750): asynchrony 15.6-35.2 ms across traditions and 30-50 ms for European chamber music; role explains about 56-57% of variance. This also gives a verified source for the doi:10.2307/843786 point.
  - **APA** (W6947885727): real and random anchors; 875 ratings of 100 segments.
  - **Kader and Karmaker 2025** (W4416681998): survey; its misalignment claim is second-hand.
- **Makris 2022** Table 4 verified: generated drums rated above real drums on Naturalness 3.34 vs 3.13, Grooviness 3.31 vs 3.17 and Coherence 3.39 vs 3.32 (intervals overlap).
- The PopMAG entailment is now labelled part-to-condition and the JukeDrummer entailment part-to-reference.
- 25 red-team items were answered with round tag redteam-RP-153-R2 (answer_type: 23 c, 2 b). The four claim-level items are answered in RP-133.

## Review round 7 (review-round7-C16.json, 2026-12-03)

- **T053 (Salem et al. 2025).** I re-checked Table 1 bold cells by reading the font switches in the decompressed page stream; pdftohtml is not installed here.
  - In the Unique PC Ratio row, the second (bold) font covers only No Chord 0.853, Chord Ind. 0.836 and Mel-1st 0.839. Bass-1st 0.840, Co-Gen 0.864 and ground truth 0.820 are regular.
  - For PCS only Chord Ind. 0.360 is bold.
  - The finding (reviewer's wording), bearing, red-team item and argument_note are corrected. PCS is marked as means, with no test between models.
- **T054 (base_rate response).** Recoded c -> a: MuseGAN (real and shuffled TD) and Salem et al. (held-out ground truth) are symbolic works with anchors, so the red team's 'only audio' count is wrong.
- **T055 (R2 revised_text).** The head is now the reviewer's r2_revised_text_head; 'with overlapping intervals' added to the Makris rating; wording_log entry.
- **T056 (COCOLA).** Published DOI 10.1109/ICASSP49660.2025.10888146 recorded; arXiv DOI kept as doi_arxiv. The argument_note says 'FAD (CLAP)'.
- **T057 (Makris 2022).** Limitations now note the two Correctness ratings where generated drums were slightly below real: 3.56 vs 3.59 and 3.39 vs 3.42.
- **T058 (review_status).** Five merged entries set to reviewed (review-round7-C16); the MuseGAN shuffle and MMT merges set to reviewed (review rounds 4-5).
- Counts unchanged: R2 4/3.
