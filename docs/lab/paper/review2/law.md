# RP-180 referee report: law (music copyright and licensing)

## Reviewer and venue lens

A copyright and licensing scholar reviewing for an interdisciplinary venue, such as a TISMIR special issue or a
law-and-technology journal. The lens covers music similarity in infringement cases, memorisation and regurgitation
studies of generative models, output licensing and provenance/disclosure regimes (content credentials, EU AI Act
transparency duties), and the gap between computational similarity and legal substantial similarity. This report
gives no legal advice. Where it names a legal question, it asks the authors to state that question, not to answer it.

## Claims covered

C03, C06, C08, C10, C13, C18, C19, C20 (as revised after RP-179, at pin f30c9b8d). Each objection's prior status is
checked against `peer-review/objections.md`. The RP-179 ethics report (ethics-01, ethics-09) is the one closest to
this lens.

## Summary

After RP-179, the claims in this scope are carefully hedged. The paper disclaims originality, non-infringement and
tamper-evidence. It names the THEME/MOTIF channel through which the model writes melodies (137 of 183 plans) and
admits that exported files carry no AI mark. A copyright reader still misses three things:

1. The reference screen's statistic is not aligned with the legal construct. It is an unweighted share of a
   reference's 6-grams, with no commonness weighting, and RQ19 plans to evaluate it on synthetic controls only.
2. The conceded memorisation channel is not measured, although the 137 model-written motifs are recorded and could be
   screened offline.
3. AI-involvement marking is presented as the user's ethical choice. In fact the formats support it, so leaving it out
   is a design choice, and since August 2026 it is a regulatory question in the EU.

The smaller points:
- Provenance's legal use (who wrote which notes) is not addressed.
- Consent to send is not a licence check.
- "Originality" collides with the legal term.
- A similarity screen must never be a revision target.
- The artifact's licence is not stated per class of material.

## Strengths

- Sec 9 and C19 disclaim originality and legal non-infringement outright and cite counter-evidence (Yuan et al. 30/40
  at an in-sample cutoff; Velardo et al., no shared ground truth).
- The memorisation channel through model-written THEME/MOTIF sequences is named with counts, not hidden behind the
  "training-free" label.
- Provenance is scoped to an inspectable, user-writable record, not tamper-evident evidence. That matches what an
  independent analysis says even of a signed provenance standard (law-05).
- Licence and reference labels are described honestly as form-checked user declarations, with code locations. The
  dataset-licensing audits (Longpre et al., Agnew et al.) are used correctly.
- The screen's code carries its own disclaimer that it is not a legal determination.

## Major objections

### law-01 (major; construct validity; target C19-R2, C19 claim, Appendix RQ19 row; prior: new)

The screen's statistic is not aligned with any legal construct of copying, and the planned RQ19 evaluation would not
show that.

**What the screen computes.** At the pin, `screenOriginality` (src/analysis/analysis.cpp:539-583) fingerprints the
top line of each pitched track as the set of distinct 6-grams of (interval clamped to plus or minus 12, duration-ratio
class). It scores |shared grams| / |reference grams| (line 576), with no weighting for how common a gram is and no
position or order.

**Two consequences:**
- Commonplace material raises the score. Doctrine treats scales, stock rhythms and arpeggiated triads as
  unprotectable (Yuan et al. 2023, sec 1, citing Fishman 2018). False flags therefore concentrate where there is no
  legal concern.
- A short, distinctive hook copied from a long reference scores low, because the score is a share of the reference's
  grams. Courts weigh qualitative importance, not share.

**What the evidence shows.**
- The one melodic algorithm reported to match court outcomes well (18/20) weighted interval profiles for commonness
  against 14,063 pop songs (Muellensiefen and Pendzich 2009, as reported by Yuan et al. 2023, sec 2).
- Unweighted PMI matched 30/40 at an in-sample cutoff. Lay listeners hearing full audio did better (83%) than
  melody-only listeners and algorithms (Yuan et al. 2023).
- RQ19 plans "synthetic positive and negative controls" only. MelodySim shows the risk: song-level F1 0.98 on its own
  synthetic split fell to 0.73 on real plagiarism cases (MCIC), with 61 false positives among 116 negatives (Lu et
  al. 2025, preprint, Tables 3-4).

**Proposed answer: narrow.**
- Add to C19-R2: "The screen scores the share of a reference's distinct interval-and-duration 6-grams found in a
  track's top line, unweighted for how common a pattern is; commonplace figures can raise it and a short distinctive
  phrase from a long reference can leave it low, so a flag or a pass says nothing about legally relevant similarity."
- Extend RQ19 with a commonness-weighted baseline and an adjudicated-case set (for example the 40 cases of Yuan et
  al.), and report a precision-weighted operating point (F0.5, as Koutsikos et al. 2026 do).

### law-02 (major; method; target C03 claim, C19 claim, sec 9; prior: answer_insufficient, ethics-01)

The memorisation route is conceded but not measured, although the material is recorded. 137 of the 183 X8 plans
carry model-written THEME/MOTIF sequences, hashed in exp/x8-results.json. For a copyright readership, conceding that a
channel exists without estimating its rate is a weak answer when an offline check spends no provider budget.

**Established protocols exist:**
- MusicLM: exact matches below 0.2% and approximate matches for about 1% of training-prompted examples (Agostinelli et
  al. 2023, Memorization analysis, Fig. 3).
- ChatMusician (an LLM writing ABC notation): 0.02% exact and 0.24% partial (80% or more shared tokens) on 500
  training prompts. Its authors name regurgitation as a copyright concern (sec 5.4 and Ethics statement).
- A 2026 IRI paper reports detectable memorisation in LLM-generated music (Galajda and Hua). Only the abstract was
  available, so no finding is drawn from it.

**Why the check falls on the system.** Cooper and Grimmelmann argue that memorisation is latent in the model, and
that whether it is regurgitated depends on generation-time guardrails chosen by the system designer. Claude's and
Qwen's training data are unknown, so no screen can be complete. A screen of the 137 sequences against openly available
melody collections (public-domain folk and hymn-tune corpora) would still give a lower bound.

**Proposed answer: concede, and propose the experiment.** Add to sec 9 and C03: "We did not screen the 137
model-written THEME/MOTIF sequences against any melody collection; doing so offline against public-domain tune corpora
would give only a lower bound, since the models' training data are unknown." List it in future work with the
collections and cutoff fixed in advance.

### law-03 (major; framing; target C19-R3, C08 claim, Ethical considerations, sec 3.8; prior: answer_insufficient, ethics-09)

The paper says exported files carry no AI-involvement mark and that labelling is "left to the person". Two gaps
remain.

**(a) The absence is a design choice, not a format limit.**
- The Standard MIDI File defines a Copyright Notice meta-event (FF 02) and text events (FF 01). MusicXML has
  identification fields for rights, creator and miscellaneous data.
- At the pin, smf.cpp writes only track names, time signature, tempo, key signature, markers and end-of-track
  (smf.cpp:264-298).
- The bundle MusicXML writes only `<encoding><software>` (package.cpp:191).

**(b) Marking is now a regulatory question in the EU.**
- Art. 50(2) of the EU AI Act applies from 2 August 2026. It requires providers of systems generating synthetic
  audio, image, video or text to mark outputs in a machine-readable, detectable form. Exemptions cover assistive
  standard editing and systems that do not substantially alter the input (Schmitt et al. 2026).
- Rijsbosch et al. (Policy & Internet 2026) argue that systems built on model APIs are likely both provider and
  deployer, and may have to add marks after generation.
- Whether symbolic MIDI counts as audio or text, and whether an exemption applies, is open. This referee takes no
  view. A paper submitted after that date should state the question rather than frame labelling as a user's ethical
  choice.

**Survival of a mark is also untested.** Schmitt et al. find no cross-platform marking format for interleaved
human-AI outputs, which is MidiGenesis's case. C08 already concedes that readers differ in what they keep, so a written
mark's survival through DAW import is untested.

**Proposed answer: narrow.** "Both formats have standard places for such marks (the MIDI copyright-notice and text
meta-events; MusicXML identification fields); the pinned build writes none. Machine-readable marking of AI-generated
content is now a regulatory question in the EU (AI Act Art. 50(2)); whether and how it applies to symbolic output of a
research system that calls a provider's model is not settled here, and whether marks survive import into other tools
was not tested."

## Minor objections

### law-04 (minor; framing; target C19-R1; prior: new)

Provenance's most legally salient use is documenting who wrote which material, for human authorship and disclosure of
AI-generated material. The workspace records an actor kind (user/agent/system) and a change kind
(include/midigenesis/workspace/service.h:33-45 at the pin). But a model label is accepted only on agent_patch and
approval revisions (service.h:84). A song realised from a model-written MGL plan is therefore committed as
mgl_compile, with no model label at revision level.

**Proposed answer: narrow.** "A model label is stored only for agent patches and approvals; a compiled model-written
plan is not marked as model-written at revision level; the record was not designed or tested as evidence of who
authored which notes." (Basis: reasoning and code.)

### law-05 (minor; framing; target C19-R1 and sec 9; prior: already_answered, sec 9 "Not tamper-evident provenance")

The concession is correct and has stronger support than the paper uses. An independent analysis finds the C2PA
specifications fail their own security goals and advises against relying on them yet for legal evidence (Golaszewski
et al. 2026, preprint). Signing alone would not make the record evidence.

**Proposed answer: defend.** An optional footnote is enough.

### law-06 (minor; framing; target C10 claim and C10-R2; prior: new)

Consent records the agreement to send. It does not record that the person may send the material. song.notes returns
the notes of any track, including imported material under dataset terms that may bar redistribution: Agnew et al.,
already counted, trace Lakh MIDI's inherited non-commercial licence.

**Proposed answer: narrow.** "Consent records the person's agreement to send, not that they hold the rights to send
the material."

### law-07 (minor; construct validity; target C13, C18-R4, C19 terminology, Appendix RQ19; prior: new)

The paper and code use "originality" (RQ19 "originality screening", the originality.* diagnostics, a listening
dimension) for novelty relative to a corpus. In copyright, originality is the threshold for protection, and
infringement turns on copying protected expression.

**Proposed answer: narrow.**
- Rename the screen to "reference-overlap screening".
- Add to C13 that similarity and diversity measures are corpus-relative diagnostics, not tests of legal originality
  or similarity. Computed melodic similarity matched court outcomes at 70-75% only at in-sample cutoffs (Yuan et al.
  2023).

### law-08 (minor; framing; target C20 and the Reproducibility statement; prior: new)

The MIT licence covers the code. X8's model-written plans and realised MIDI, and any approved SoundFonts, are governed
by other terms. The X8 outputs are also unscreened for memorised melodies (law-02).

**Proposed answer: narrow.** State the licence per artifact class.

### law-09 (minor; method; target C06 claim; prior: new)

A similarity screen must never become a revision-loop target. Optimising until a weak detector passes selects edits
that evade it:
- Liu et al. (counted on C19-R2) found heavily altered copies at 0.04-0.14.
- Koutsikos et al. 2026 (preprint, Table 2): thresholded distances recalled 10.3-30.6% of plagiarised pairs under AI
  re-synthesis.

At the pin no loop uses the screen.

**Proposed answer: narrow.** Add one sentence to C06 or sec 8.

## Questions to the authors

1. Does any record link an mgl_compile revision to the model request that wrote the plan, so that model-written notes
   can be told apart from the person's?
2. Will RQ19 include adjudicated cases and a commonness-weighted baseline, and which operating point will it report?
3. Can the 137 recorded THEME/MOTIF sequences be screened offline against public-domain tune collections before
   submission, with the collection and cutoff fixed in advance?
4. Have the authors considered whether MidiGenesis, as a system calling a provider's model, falls under the marking
   duty of AI Act Art. 50(2), and whether symbolic output counts as audio or text? (Stating the question is enough.)
5. Under which terms will the X8 plans and realised MIDI be released?

## Grade proposals

Rubric: `peer-review/claim-strength.md`. Grades assume each objection is answered as proposed.

| Claim | Grade | Reason |
|---|---|---|
| C03 | B | Unchanged if law-02 is answered by the proposed concession; a measured lower bound would strengthen it. |
| C06 | A | law-09 is a one-sentence scope addition. |
| C08 | B | Format-level claim stands; law-03 adds that the formats have rights and text fields the export leaves empty. |
| C10 | C | Design rationale as declared; law-06 only asks that consent not be read as a licence check. |
| C13 | B | Terminology addition only (law-07). |
| C18 | C | Design proposal; law-07 terminology. |
| C19 | B | Holds only with law-01 and law-03 answered by narrowing; with either unanswered it is D under the rubric. |
| C20 | B | law-08 is a minor licensing statement. |

## Recommendation

Major revision for a copyright or law-and-technology venue. The three major objections are cheap to answer:
- law-01 and law-03 need wording, plus an RQ19 design change.
- law-02 needs a sentence now, and ideally an offline screen of 137 recorded sequences.

None needs a new paid model run.

## Search record

- **OpenAlex calls:** 22 through `tools/oa.py --pass review2 --who law` (8 lookups, 2 citing-works pages, 12 keyword
  searches). Spend 0.0122 USD against the 0.10 USD cap. No refusals. Pass total at the end was 0.2792 USD.
- **Chase seeds** (from `review2/citation-health.json`, no cost):
  - Citing works of Yin et al. 2022 (W4283077020), Malandrino et al. 2022 (W4280630572), Batlle-Roca et al. 2024
    (W4402856492), Liu et al. 2023 (W4387968647), SSIMuse, the Lakh MIDI de-duplication paper, Longpre et al. 2024
    and Agnew et al. 2025.
  - These led to Koutsikos et al. 2026, Galajda and Hua 2026, Go and Kim 2026 and the AI-tribution paper (AIES 2026;
    bot-check, not read).
- **Further chases:** `cites` on Yuan et al. 2023 (W4387375972) and Stober and Dornis 2026 (W4414836178).
- **Keyword searches (12):**
  - memorisation in LLM-generated music (3)
  - symbolic memorisation and copying (2)
  - EU AI Act Art. 50 marking
  - C2PA content credentials
  - substantial similarity in music
  - AI music authorship and registration
  - Sturm et al. 2019
  - Fishman 2018 (not found)
  - lay-listener test
- **Read in full** (downloads in out/rp180/law/): Yuan et al. 2023; Stober and Dornis 2026; MusicLM; ChatMusician;
  Cooper and Grimmelmann; MelodySim; Koutsikos et al.; Go and Kim; Schmitt et al.; Rijsbosch et al. (arXiv v3);
  Golaszewski et al.
- **Not read in full:**
  - Sturm et al. 2019: publisher access denied.
  - Asay 2022: repository bot-check.
  - Galajda and Hua 2026: no open-access copy.
  - AI-tribution: bot-check.
  - The first three are listed as abstract_only and support no finding.
- **Code checked at pin f30c9b8d:** analysis.cpp:539-583, smf.cpp:264-298, package.cpp:191, service.h:33-45 and 84.
