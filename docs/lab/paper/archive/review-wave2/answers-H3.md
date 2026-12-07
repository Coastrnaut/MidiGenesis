# RP-180 answers, H3 (C14 C16 C17 C18)

Applied 2026-12-05 from the lead decisions in `review2/objections.md` (group H3) against the round-16 verifier files
`lit/review-round16-{cc,pl,rse,law,daw}.json`. Every changed text field has a `wording_log` entry; every objection has a
`redteam_response` item. No counted links were added: no round-16 candidate for these claims has verdict "supports".

| Objection | Claim/reason | Answer | Fields changed | New links (work_key, reason) | Contrary entries | Note |
|---|---|---|---|---|---|---|
| cc-03 | C17 (claim) | b | C17.revised_claim; C17-R2.contrary | none | doi:10.5334/tismir.104 (Rohrmeier 2022) in C17-R2, partial | Schematic targets (section sequence, recurrence within bounds, boundary conventions, per-section length); section TENSION stored and measured, read by no generator; only DEVELOPMENT/VARIATION intents recorded only, TRANSFORM, THEME B FROM A and phrase transforms compile on engine-less theme tracks (verifier code check "partly"); formal functions and dramaturgy outside. |
| cc-04 | C17-R1 | b | C17-R1.revised_text | none | none | Reasoning only: "one compositional strategy, not a model of how composers work". Schiavio et al. 2020 rejected (irrelevant, no full text). |
| cc-05 | C17-R2 | b | C17-R2.revised_text; C17-R2.contrary | none | doi:10.30535/mto.11.4.2 (Garcia 2005) in C17-R2, partial | Upper bound set per style from a human corpus; extended repetition idiomatic in dance styles. Locator corrected to [3.3]-[3.6] per verifier. |
| cc-07 | C14-R3 | b (already answered in part) | C14-R3.revised_text | none | none | Added: retained alternatives differ in the measured descriptors (typicality measures), not necessarily in musical character. "No music study" kept (see below). |
| cc-08 | C18-R2 (applied in C18 claim) | c | C18.revised_claim; C18-R2.contrary | none | doi:10.5429/2079-3871(2016)v6i2.6en (Burns 2016) in C18-R2, partial | Concession: album coherence also rests on thematic and lyrical threads, which a MIDI album plan does not represent. classic-v1 already called a convention. |
| pl-03 | C16 (claim) | c | C16.revised_claim | none | none | Settable = deterministic mapping of each accepted value; distinct levels not stated to the plan author; 6 of 21 PARAM energy and 468 of 899 section ENERGY start values at 0.5 or lower (verifier recount; 114 of 183 plans use a drum engine). Music Atelier (pl link) is C01-R1, not this group. |
| rse-10 | C14 (claim, X7 evidence) | b (already answered) | none (record only) | none | none | Disclosed in sec 7 and deviation 9; artifact-appendix listing goes to the lead. |
| daw-02 | C16 (claim), C16-R3 | b | C16.revised_claim; C16-R3.revised_text, argument_note, contrary | none | doi:10.3389/fdigh.2018.00025 (Cancino-Chacón et al. 2018, p. 3) in C16-R3, contradicts, direct; arxiv:2608.21678 (MusPyExpress, Long et al. 2026) in C16-R3, partial | R3 now "with articulation, among the most common descriptors ... and the two that MidiGenesis sets". Claim names onsets, density, 7-bit velocity; articulation, CC/bend, pressure, MPE/MIDI 2.0 outside and unmeasured; export/re-import unmeasured; X5 overlaps are engine output resolved at SMF v2 export. Modified wording, see below. |
| daw-03 | C17 (claim) | b | C17.revised_claim; C17-R1.contrary; C17-R4.contrary | none | doi:10.30535/mto.27.2.7 (Smith 2021) in C17-R4, partial; doi:10.5334/tismir.100 (Deruty et al. 2022) in C17-R1, partial | Realised arrangement targets named (MUTE, per-section IN, per-section DENSITY, static section ENERGY passed to engines); only ENERGY ramp ends recorded; automation (risers, filter sweeps) outside. Referee's "constructs that name section energy change no notes" is false per verifier and not used. |
| daw-08 | C16-R1 | b | C16-R1.revised_text | none | none | Reasoning only: score onsets are a proxy whose perceived timing depends on the rendering sound. Brøvig-Hanssen et al. 2021 rejected (irrelevant, no full text). |

Additional context entry without an objection: arxiv:2507.01022 (Dadman et al. 2025, workflow-based evaluation) added
to C17-R1.contrary (verifier: partial, indirect; redteam_note "RP-180 daw referee candidate (no objection)").

Rejected candidates (verifier "irrelevant", no full text; not added): Ponce de Leon et al. 2016
(doi:10.1080/17459737.2016.1188171, C14-R2), Barbaresi and Roli 2022 (doi:10.1007/978-3-031-23929-8_17, C14-R3),
Schiavio et al. 2020 (doi:10.1177/1029864920943931, C17-R1), Davies et al. 2013 (doi:10.1525/mp.2013.30.5.497,
C16-R3), Brøvig-Hanssen et al. 2021 (doi:10.1093/mts/mtab013, C16-R1).

## Not applied as decided (with reason)

- daw-02: the decision says articulation is "outside" and controller, pitch-bend and pressure events are "exported but
  not planned". At the pin, MGL patch operations compile ARTICULATION labels, CC and BEND events
  (`src/mgl/coverage.cpp:115-119,164-172@f30c9b8d`, `src/mgl/patch.cpp:184`); only pressure is not expressible in MGL
  (`src/mgl/decompiler.cpp:42`). The claim therefore says articulation labels and controller and pitch-bend events
  are writable as MGL patches (the events are exported; articulation export was not checked) but outside the claim
  and unmeasured, and pressure events are "exported, not
  expressible in MGL". The overlap resolution is stated for SMF v2 export only (verifier: v1 writes overlaps
  unchanged).
- daw-02: Cancino-Chacón et al. 2018 is already a counted C16-R3 link (Sec 3.1.2.1) and two earlier contrary entries;
  the new contrary entry is a third, for the p. 3 descriptor list, as the daw-02 decision directs.
- cc-07: the narrowing from "no music study" to "no music selection test" is not applied: the verifier rated both
  cited works irrelevant (no full text), so it has no verified basis.
- cc-03 and daw-03: section TENSION is described as read by no generator at the pin; post-pin commits 5189a7a7 and
  c9b11ec8 realise it (manuscript Table A1, line 1059). The claim keeps the pinned fact.

## Manuscript items for the lead (claim text the manuscript repeats, if any; line and fix)

- Lines 229-230 (sec 3.2) and 1382-1383 (App. E.2): "Energy ramps, variation, development and voicing are kept in the
  plan but change no notes" -> "Energy ramp ends, the DEVELOPMENT and VARIATION intents and voicing are kept in the
  plan but change no notes; explicit theme transforms (TRANSFORM, THEME B FROM A, phrase transforms) do, on
  engine-less theme tracks" (cc-03, verifier code check).
- Line 1110 (App. C.1): "Section plans therefore state targets that can be checked outside the generator" -> "Section
  plans therefore state schematic targets (section sequence, recurrence, boundaries, length) and arrangement targets
  (tracks, density, static energy per section) that can be checked outside the generator; formal functions,
  dramaturgy and arrangement automation lie outside them" (cc-03, daw-03).
- Lines 1740-1744 (App. G.3): "Velocity and timing carry performance variation (Gillick et al. 2019; Cancino-Chacón et
  al. 2018; ...)" -> add "with articulation, which MidiGenesis does not measure"; and after "settable and measurable
  by construction" add "in the sense that each accepted value maps deterministically; the distinct levels are not
  stated to the plan author, and the X8 plans wrote 6 of 21 PARAM energy and 468 of 899 section ENERGY values at 0.5
  or lower, where drum output is identical" (pl-03, daw-02). Sec 5.8 measure 6 is the other place pl-03 names.
- Artifact appendix: list the 360 unlogged analyze runs behind X6 and X7 as a reproduction step (rse-10).
- If sec 9 or the conclusion restates C18, add that album coherence also rests on thematic and lyrical threads a MIDI
  plan does not represent (cc-08; Burns 2016 as context).

## Grade proposal after answers (A-D rubric in peer-review/claim-strength.md)

| Claim | Before | Proposal | Reason |
|---|---|---|---|
| C14 | B | B | cc-07 narrowing and rse-10 record change no link counts; R4 still has no direct link. |
| C16 | A | B | pl-03 concession in the claim (plan author cannot see the distinct levels; recorded plans wrote erased values); daw-02 narrows R3 against a direct contradicting review. |
| C17 | B | B | Narrowed to schematic and arrangement targets; R2 still conceded; no long-range measure on MidiGenesis output. |
| C18 | C | C | Design proposal; cc-08 adds a scope concession; RQ18 not run. |
