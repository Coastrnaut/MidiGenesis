# RP-180 referee report: daw (DAW and music-production practice)

## Reviewer and venue lens

A referee for NIME, AES or ISMIR-LBD who works with producer workflows in DAWs, MIDI 1.0/2.0 and MusicXML interchange
and their losses, expressive performance parameters (velocity, timing, articulation, humanisation), session versioning
and undo, and studies of producers using generative tools. The question for each claim: would it hold, as worded, for
a working producer? Claims are judged as narrowed after RP-179. The system is treated as a research instrument, not a
product.

## Claims covered

C04, C07, C09, C12, C15, C16, C17, C19 (task T017).

## Summary

As narrowed after RP-179, the claims mostly hold as statements about an internal symbolic score. The paper is also
unusually candid about export losses and about the human-facing properties it did not test. Read by a producer, three
constructs are still the wrong ones, or are stated more widely than the evidence allows:

1. **C07, edit contracts.** The contracts are safe under turn-taking. When the person commits anything on the same
   branch, though, every pending agent proposal is refused. That is the normal situation in production.
2. **C16, expressive control.** The claim leaves out articulation, continuous control and per-note expression, yet
   the review it counts lists articulation as a standard parameter. Settability is shown on the internal score, not
   on the exported MIDI.
3. **C17, full-song targets.** The claim leaves out arrangement layering and the section energy carried by automation,
   which mark section function in popular production. MGL's arrangement constructs go unclaimed, and its energy
   constructs change no notes.

Minor points cover interchange (C09-R4), per-note provenance (C19), latency cost (C12), spectral masking (C15),
score onsets as a timing proxy (C16-R1), an undefined coordination construct (C04) and missing production-practice
literature.

## Strengths

- Status labels and a claims-versus-code audit separate what is implemented from what is tested.
- Export losses are listed concretely: MusicXML drops percussion, keeps only the first tempo and one key, and gives
  every chord note the same duration; MIDI export rewrites overlapping notes. The paper says no export was opened in a
  DAW.
- X5 found and counted the same-pitch overlap defect, a real interchange problem that many generation papers never
  check.
- The paper concedes plainly that locks bind roles, not authenticated callers, and that the command-line path acts as
  the person.
- Velocity is already conceded as a renderer-dependent proxy, and timing and velocity targets are reported as
  fidelity, not quality.

## Major objections

### daw-01 (C07-R1; construct validity; answer_insufficient, prior systems-10)

For a working producer, the protected state is under constant edit. In MidiGenesis, manual edits are commits to the
same workspace, and the shipped stale check compares the whole branch head. So when the person and an in-app agent
work on the same branch, any proposal still pending when the person commits anything (a velocity nudge, a mute) is
refused.

The false-refusal rate is therefore not just "unmeasured". With interleaved human editing it is set by the
interleaving and approaches every pending proposal, and the paper describes no rebase or re-apply path. Nothing in the
evidence covers this co-editing case:

- The comparators (IteraSong, SeraEdit, DAWZY) are turn-based.
- X4 ran sequential edits from one command-line principal.

Production practice points the same way. Stickland et al. (2022) interviewed nine professionals:

- Collaboration was asynchronous file and bounce sharing.
- Practitioners feared that a collaborator would make unwanted, permanent changes to the project file.
- Pro Tools Cloud Collaboration offers track ownership (a lock-like mechanism) and automatic version saving, yet four
  of its five Pro Tools users had not used it and one had tried it once.

This also qualifies C07-R3's statement that user-set locks have not been evaluated in music software. Lock-like track
ownership ships in a commercial DAW. It is unevaluated, but it is not new.

The RP-179 answer (systems-10: "refuses valid disjoint proposals (rate unmeasured)", plus the CoAgent context on
discarded inference) treats this as a cost question. For this field it is a question about the scope of the
guarantee.

**Proposed answer: narrow.** Add to C07-R1:

> Because manual edits commit to the same branch, an agent proposal pending during any human commit on that branch is
> refused (whole-head check). The guarantee is therefore designed for turn-taking, and a refused proposal is [kept as a
> staged proposal / discarded] and is not rebased.

Optionally, run a scripted interleaving of human commits and agent proposals to measure the refusal rate. In C07-R3,
note that a commercial DAW ships per-track ownership that one interview study found almost unused.

### daw-02 (C16-R3 and claim; construct validity; new)

C16 and R3 treat onset timing and MIDI 1.0 (7-bit) velocity as "the standard measurable parameters for performance
variation". The counted review for this very reason disagrees on its p. 3: Cancino-Chacón et al. (2018) list
loudness, tempo and timing, and articulation as the most common expressive descriptors. The counted link cites only
the velocity and timing part.

Several expressive controls are missing from the claim:

- articulation: note length, legato overlap, staccato;
- continuous controllers: expression, modulation, pitch bend, sustain pedal;
- per-note expression: MPE, and MIDI 2.0 per-note controllers and 16-bit velocity.

These are where producers set expression in a DAW. MIDI-like representations also drop dynamics and articulation
markings (MusPyExpress, preprint).

Second, "settable and measurable" is shown only on the internal score:

- MIDI export silently rewrites same-pitch overlapping notes: 2,505 of 57,529 events in 22 of 24 projects (X5). This
  changes the durations of the exported notes.
- MIDI export and re-import was not run (limitation 6).

What reaches a DAW was therefore not measured.

**Proposed answer: narrow.** C16 claim:

> Explicit timing, density and velocity parameters make note onsets, note density and MIDI 1.0 note velocity settable
> and measurable in the internal score. Articulation (note length), continuous controllers, pedal and per-note
> expression are not covered, and the exported MIDI differs from the internal score where engines emit same-pitch
> overlaps (X5).

C16-R3: "velocity and onset timing are two of the standard parameters (with articulation) ...".

### daw-03 (C17 claim; framing; new)

In popular and electronic production, section function and energy are carried largely by arrangement:

- layer entries and exits, notably withholding the kick;
- density and the diminution of drum fills (for example the snare roll in a buildup);
- continuous processes written as automation: filter sweeps, risers, crescendos.

The sources: Smith (2021), citing Butler (2006) and Snoman (2009). Nobile, already a C17 context entry, notes that
after 1991 texture increasingly carries the goal-directed motion that harmony used to carry.

C17's list of checkable full-song targets leaves all of this out. That list is recurrence bounds, tonal boundary
conventions, section length and tonal tension.

MGL already has arrangement constructs that models used heavily (Table G8c): per-section MUTE in 22-51 plans per arm,
DENSITY in 22-54, and per-section IN overrides. These are not on the paper's validated-only or recorded-only lists, so
they presumably change notes (question 3). Yet the claim neither states nor checks them. Meanwhile, the constructs
that name section energy change no notes:

- ENERGY ramps, written in 3-20 plans per arm, are recorded only.
- Section TENSION is read by no engine.

For a producer, the claim thus presents the least production-relevant targets as the full-song plan. It leaves the
realised arrangement targets unclaimed, and the energy targets are silently dropped.

Deruty et al. (2022) add a framing point. In studio practice, AI outputs are small parts placed in a structure that
the person builds, and fully autonomous full-song systems are poorly suited to that use.

**Proposed answer: narrow.** Add to C17:

> Section plans can also state arrangement targets (which tracks play per section, per-section density), which the
> pinned compiler realises (if confirmed) and which can be checked against track activity per section. Energy ramps
> and section tension are recorded but change no notes at the pin, so energy targets are stated, not realised.

Alternatively, narrow "full-song targets" to "melodic and harmonic recurrence, tonal boundary, length and
tonal-tension targets".

## Minor objections

- **daw-04 (C09-R4; construct validity; answer_insufficient, prior hci-03 and systems-09, answered for C08 only).**
  "Transfer of data-only snapshots in open formats" means transfer between MidiGenesis readers. A producer transfers
  to a DAW, through MIDI or MusicXML exports with the losses the paper lists. None of the revisions, branches, locks or
  provenance survives that boundary, and no re-import path from a DAW is described. Practitioners exchange bounces and
  sessions asynchronously (Stickland et al. 2022).
  *Narrow:* "transfer here means between MidiGenesis installations; history, branches, locks and provenance do not
  survive export to a DAW, and DAW-side edits cannot be brought back into the history".
- **daw-05 (C19-R1; construct validity; new, prior ethics-09 covered export marking only).** Provenance is per
  revision and edits replace the whole score. So the record cannot say which notes or tracks came from the model and
  which from the person without an after-the-fact score diff. AI-involvement disclosure in production is requested per
  part. A text-domain preprint (Xiao 2026) argues that revision histories and diffs do not establish request-to-span
  lineage when changes are drastic. The export omission is a design choice, not a format limit: SMF text and copyright
  meta-events and the MusicXML encoding and miscellaneous elements can carry such a mark.
  *Concede* both.
- **daw-06 (C12-R3 and claim; missing comparison; new).** The claim costs its safety mechanisms in completion and
  throughput but not in latency. Latency is the cost producers weigh first: all five professionals in McClellan and
  Morreale (AES 2025) prioritised speed, and they accepted automation that saved time even at some loss of control.
  Section 3.4 says the product audit recorded no latency.
  *Concede:* "... at a cost in completion, throughput and interactive latency, the last unmeasured".
- **daw-07 (C15-R4; construct validity; already_answered in part).** In production, collisions between parts are
  mainly spectral masking after rendering, especially in the low end, where a pitched 808 kick on a drum track must be
  coordinated with the bass (Deruty et al. 2022). Per-part pitch ranges cannot see this. R4 already concedes timbre
  and single-timbre playback.
  *Wording:* "collisions" becomes "pitch-range overlaps and part crossings in the score"; add that spectral masking,
  including pitched drum sounds, is outside these measures.
- **daw-08 (C16-R1; construct validity; new; reasoning).** In grid-based styles, perceived timing depends also on
  sound features such as attack, envelope and sample start, which producers shape deliberately. Score onsets are
  therefore a proxy, like velocity, which the paper already concedes. The supporting study (Brøvig-Hanssen et al.
  2021) was available to me only as an abstract.
- **daw-09 (C04; framing; new).** "Multitrack coordination" is never defined in production terms, for example the
  rhythmic lock of kick and bass, register and frequency slotting, or call and response. The only music comparisons
  (ComposerX, CoComposer) measure preference and an aesthetics predictor, not coordination between parts.
  *Narrow:* name the measures a budget-matched test would use, for example the onset alignment between parts against a
  shuffled-pairing reference proposed in C16-R2, and the pitch-range overlap of C15-R4.
- **daw-10 (Section 2 and Future work; framing; new, prior hci-01 added co-creation HCI, not production practice).**
  Add production-practice literature: producers work inside a DAW and resist standalone tools, use AI for parts, and
  value speed (Deruty et al. 2022; McClellan and Morreale 2025). Also state as a scope limit that MidiGenesis runs
  outside any DAW, with no plug-in or project-format bridge.

## Questions to the authors

1. When an agent proposal is refused as stale because the person committed on the same branch, is it kept as a
   staged proposal that can be re-applied or rebased, or is it discarded?
2. Does each manual GUI edit create a revision on the branch head, or are edits batched (for example per checkpoint)?
3. Do MUTE, DENSITY and per-section IN overrides change the compiled notes at the pin? Has track activity per section
   been compared with a human reference?
4. Can MGL or the engines emit note duration or articulation targets, control-change curves, pitch bend or sustain
   pedal, and is any of this written to the exported MIDI?
5. What do common DAWs make of the exported MIDI where same-pitch overlaps were rewritten? Does any test re-import the
   exported file?
6. Can the provenance record attribute an individual note or track to the person or to a model, or only a revision?

## Grade proposals

Rubric in `peer-review/claim-strength.md`.

| Claim | Proposed grade | Reason |
|---|---|---|
| C04 | B | Unchanged; the coordination construct is undefined (daw-09, minor). |
| C07 | C | Design property, unchanged if daw-01 is answered by narrowing to turn-taking; D while daw-01 is open. |
| C09 | C | Design rationale; daw-04 is a wording narrowing. |
| C12 | B | Unchanged; add latency as an unmeasured cost (daw-06). |
| C15 | A | Holds by the mechanical rule; daw-07 is wording only. |
| C16 | B (proposed) | R3 overstates the parameter set against its own counted review, and settability is shown only internally; D while daw-02 is open. |
| C17 | B | Unchanged if daw-03 is answered by narrowing; D while daw-03 is open. |
| C19 | B | Unchanged; per-note attribution conceded (daw-05). |

## Recommendation

**Major revision.** All three major objections can be answered by narrowing the wording, plus one optional scripted
measurement for daw-01. None needs new experiments with people.

## Candidates

Eleven candidates: nine read in full text, two abstract-only.

| Work | Type | Access | Side, target | Use |
|---|---|---|---|---|
| Deruty et al. 2022, TISMIR (doi:10.5334/tismir.100) | journal | full text | contrary, C17-R1 | daw-03, daw-07, daw-09, daw-10 |
| Smith 2021, MTO (doi:10.30535/mto.27.2.7) | journal (analytical) | full text | support, C17-R4 | daw-03 |
| Cancino-Chacón et al. 2018 (doi:10.3389/fdigh.2018.00025), already counted | journal (review) | full text | contrary, C16-R3 | daw-02 |
| Long et al. 2026, MusPyExpress (arxiv:2608.21678) | preprint | full text | contrary, C16-R3 | daw-02 |
| Stickland, Athauda and Scott 2022, Chroma (doi:10.5281/zenodo.6854135) | journal | full text | contrary, C07-R3 | daw-01, daw-04 |
| McClellan and Morreale 2025, AES conference (arxiv:2605.29931) | conference | full text | contrary, C12-R3 | daw-06, daw-10 |
| Dadman et al. 2025 (arxiv:2507.01022) | preprint | full text | support, C17-R1 | context for daw-03 |
| Xiao 2026, Reactant (arxiv:2609.40126) | preprint | full text | contrary, C19-R1 | daw-05 |
| Zhang et al. 2025, First Monday (doi:10.5210/fm.v30i6.14213) | journal | full text | support, C09-R2 | context |
| Brøvig-Hanssen et al. 2021, Music Theory Spectrum (doi:10.1093/mts/mtab013) | journal | abstract only | contrary, C16-R1 | daw-08 (no finding) |
| Davies et al. 2013, Music Perception (doi:10.1525/mp.2013.30.5.497) | journal | abstract only | support, C16-R3 | none (no finding) |

## Search record

**Calls.** 26 OpenAlex calls logged for `daw` in `review2/oa-calls.jsonl`: 13 keyword searches (0.001 USD each,
within the 20-search limit), 11 single-work lookups and 2 citing-work pages. Cost from
`oa.py --pass review2 budget`: daw 0.0132 USD, against a 0.10 USD cap. No refusals.

**Chase seeds** (from `review2/citation-health.json`, free):

- C04: AI Song Contest, Whole-Song.
- C07, C15: DeepBach.
- C09: MOODS, which led to Zhang et al. 2025, and IteraSong.
- C15: Jazz Transformer, which led to MusPyExpress.
- C16: Groove, FIGARO, BandCondiNet.
- C17: inpainting works, Dai et al., tension VAE.
- C19: documentation debt, plagiarism detection.

**Citing-work chases:**

- Cancino-Chacón 2018 (W2899124505): piano-performance modelling only; nothing on articulation in generation.
- Sterman et al. 2022, Creative Version Control (W4308764899): Reactant; the other citing works are versioning
  studies outside music.

**Searches.** Production practice (2), producer interviews, MIDI 2.0 / per-note expression, MPE, EDM arrangement and
build-ups, DAW versioning and collaboration, MusicXML interoperability, expressive rendering, co-creative latency,
project versions, AI-music disclosure metadata, quantisation and groove.

**Not read in full:**

- Davies et al. 2013: the publisher PDF is behind a bot check, which was not bypassed.
- Brøvig-Hanssen et al. 2021: the repository serves a script-rendered page; no PDF was retrieved.

**Not found:** no open-access academic source on MIDI 2.0 or MPE expression was found. That point in daw-02 rests on
the specifications and on reasoning, not on a candidate.

Downloads are in `out/rp180/daw/`.
