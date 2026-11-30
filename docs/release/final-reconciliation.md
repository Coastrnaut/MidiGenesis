# Final reconciliation (MG-301)

Generated from the repository state by `python -I scripts/final_reconcile.py write`; verify with `check`.
Do not edit by hand.

**Result: incomplete** at revision `6f2097fe66`.

## Release hold

Release hold: no tag, no release and no publication without the owner's separate authorization. MG-135 (release candidate) stays blocked until the owner authorizes a release; this tool never creates tags, releases or uploads.

## Quality statement

This is a technical reconciliation of identifiers, evidence and history. It makes no claim about musical quality; a complete result is not a listening verdict.

## Inventory

- Plan feature definitions: 301 (MG-001..MG-301)
- Ledger entries: 301
- Spec directories: 136 round 1, 159 round 2
- States: blocked 2, pass 291, pending 8

## Features not passed

| Feature | Name | State |
|---|---|---|
| MG-010 | Withdrawn feature | blocked |
| MG-135 | Release candidate | blocked |
| MG-292 | Provider studio UX | pending |
| MG-293 | Composer workbench | pending |
| MG-295 | MIDI production enhancements | pending |
| MG-297 | Offline release regression | pending |
| MG-298 | Cloud integration regression | pending |
| MG-299 | Packaging and licensing | pending |
| MG-300 | Documentation and sample compositions | pending |
| MG-301 | Final reconciliation | pending |

## Evidence

Passed features verified: 291; checks verified: 2101; distinct logs hashed: 227; real-validation passes with real evidence: 7.

Round-1 passes whose recorded source revision predates the current history root: 131 (15 distinct revisions). These frozen records are protected by the round-1 baseline digest (`python -I scripts/baseline_check.py check`); their logs and digests above were verified.

## Real-validation sub-gates

| Feature | Scope | State | Evidence kinds | Note |
|---|---|---|---|---|
| MG-063 | real local Qwen run | pass | real-model | Real local Qwen planning run recorded under MG-128 (qwen/qwen3.8-27b via LM Studio, 2026-11-30). |
| MG-070 | real Text2midi inference | not_applicable | - | Neural model inference is out of scope since round 2 (MG-138); owner retired this sub-gate on 2026-11-30. |
| MG-071 | real MIDI-LLM inference | not_applicable | - | Neural model inference is out of scope since round 2 (MG-138); owner retired this sub-gate on 2026-11-30. |
| MG-072 | real MIDI-GPT inference | not_applicable | - | Neural model inference is out of scope since round 2 (MG-138); owner retired this sub-gate on 2026-11-30. |
| MG-073 | real anticipatory model inference | not_applicable | - | Neural model inference is out of scope since round 2 (MG-138); owner retired this sub-gate on 2026-11-30. |
| MG-074 | real Magenta audio preview | not_applicable | - | Neural model inference is out of scope since round 2 (MG-138); owner retired this sub-gate on 2026-11-30. |
| MG-075 | installed native backend benchmark | not_applicable | - | Neural inference backends are out of scope since round 2 (MG-138); owner retired this sub-gate on 2026-11-30. |
| MG-092 | real rendered audio comparison | pending | - | Synth renders and descriptors are real computation; cross-engine listening comparison with approved instruments not yet performed |
| MG-093 | human blind listening | not_applicable | - | Owner decision 2026-11-30: no study with human participants will be run; not required. |
| MG-098 | approved SoundFont + FluidSynth | pass | real-integration | Owner-approved FluidSynth + free GM SoundFont (FluidR3_GM), user-installed, not bundled: real renders of 3 pieces, non-silent, hashes recorded (via MG-294). Listening quality and speaker check remain human-only. |
| MG-099 | real audio device smoke | pending | real-audio-device | Real default output smoke: device 'Remote Audio' (remote-session redirection) started and consumed 142404 bytes; audibility not confirmed by a human; local speaker test pending |
| MG-104 | observed DAW imports | blocked | - | No DAW installed on the reference host (only Ableton USB audio driver); manual imports per docs/guides/daw-compatibility.md pending |
| MG-119 | manual accessibility review | not_applicable | - | Owner decision 2026-11-30: the manual accessibility walkthrough is not required; automated accessibility checks remain. |
| MG-123 | clean Windows VM launch | pending | - | Clean-PATH launch of the installed package and extracted ZIP passed on the dev host; a run on a clean Windows VM without Qt/VS installed has not been performed (owner action). |
| MG-127 | human listening review | pending | - | Human listening review not performed. |
| MG-128 | real model hybrid run | pass | real-model | Owner-approved local run; loopback only; no reasoning text stored. |
| MG-129 | real overnight campaign | pending | - | Real 8-job campaign (~48 s) interrupted and resumed with measured CPU/GPU (.autonomy/evidence/MG-129/real-campaign/); no overnight run performed. |
| MG-130 | real VisualCore/projectM integration | pass | real-integration | Observed real projectM 4.1.8 integration on the development host (1758/1758 frames, real_projectm CTest 2/2, via MG-296). VisualCore not available on this host: that part not performed. No visual-quality claim. |
| MG-135 | clean machine install | pending | - | - |
| MG-142 | real CI and MusicXML validation | blocked | ci+xsd | Hosted CI PASS: windows-ci run 46370442125 on 69a7a84 (windows-2022, Qt 6.8.3, Debug+Release ctest) after fixing the Qt 6.8 unnamed table-corner-button accessibility failure. MusicXML XSD validation BLOCKED: owner action - approve obtaining musicxml.xsd 4.0 + xlink.xsd + xml.xsd under the W3C Community Final Specification Agreement; no schema-validity claim is made. |
| MG-181 | real Claude and local Qwen run | pass | real-model | One owner-approved run: Claude Opus 5.5 (3 calls: model listing, plan, one repair; accepted after repair) and local Qwen qwen/qwen3.8-27b (accepted first try); no key material in evidence. |
| MG-201 | real Claude MCP client session | pass | real-model | Real Claude Code 2.1.312 client (owner's signed-in account) drove midigenesis_mcp over stdio on 2026-11-30: open session, list 9 projects, open, score summary, metrics catalog, close; read-only. |
| MG-285 | human blind listening | not_applicable | - | Owner decision 2026-11-30: no study with human participants will be run; the study package and analysis remain available. |
| MG-286 | real model and human comparison | pending | - | Human comparison not required (owner decision 2026-11-30, no participant study); the real-model arms remain pending under MG-181. |
| MG-287 | human metric validation | not_applicable | - | Owner decision 2026-11-30: no human ratings will be collected; human-metric correlation is not required. No-human validity evidence remains. |
| MG-294 | real speaker and approved instrument validation | pending | - | Real FluidSynth renders done (see MG-098 evidence); the local speaker check and listening are human-only and pending (owner listening session). |
| MG-295 | actual DAW import | pending | - | - |
| MG-296 | real VisualCore/projectM integration | pass | real-integration | Same observed projectM run as MG-130; VisualCore not performed; no visual-quality claim. |
| MG-298 | real authorized Claude smoke | pending | - | - |
| MG-299 | clean Windows VM | pending | - | - |

## Blocked

| Feature | Name | Blocker |
|---|---|---|
| MG-010 | Withdrawn feature | Withdrawn by owner decision. |
| MG-135 | Release candidate | Release candidate ZIP (MidiGenesis-0.1.0-win64.zip) builds and passes install/launch checks on the dev host with Qt and toolchain removed from PATH, but acceptance requires an install on a clean native Windows machine, and tagging/publishing needs owner authorization. Distribution is also on license hold (LGPL source-offer mechanism, VC++ redistribution confirmation). |

Tags present: none.

## Commit history

Revision `6f2097fe66`; commits: 155; attribution findings: 0; forbidden-wording findings: 0.

## Integrity errors

None.

## Next actions

1. Lead: land, gate and record MG-292 (Provider studio UX); ledger state is pending.
2. Lead: land, gate and record MG-293 (Composer workbench); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
3. Lead: land, gate and record MG-295 (MIDI production enhancements); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
4. Lead: land, gate and record MG-297 (Offline release regression); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
5. Lead: land, gate and record MG-298 (Cloud integration regression); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
6. Lead: land, gate and record MG-299 (Packaging and licensing); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
7. Lead: land, gate and record MG-300 (Documentation and sample compositions); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
8. Lead: land, gate and record MG-301 (Final reconciliation); ledger state is pending.
9. Lead: after the last feature is recorded on clean main, run `python -I scripts/final_reconcile.py verify --require-complete`, then `write`, commit the report and run `check`.
10. Owner: MG-092 real-validation sub-gate 'real rendered audio comparison' is pending: Synth renders and descriptors are real computation; cross-engine listening comparison with approved instruments not yet performed
11. Owner: MG-099 real-validation sub-gate 'real audio device smoke' is pending: Real default output smoke: device 'Remote Audio' (remote-session redirection) started and consumed 142404 bytes; audibility not confirmed by a human; local speaker test pending
12. Owner: MG-104 real-validation sub-gate 'observed DAW imports' is blocked: No DAW installed on the reference host (only Ableton USB audio driver); manual imports per docs/guides/daw-compatibility.md pending
13. Owner: MG-123 real-validation sub-gate 'clean Windows VM launch' is pending: Clean-PATH launch of the installed package and extracted ZIP passed on the dev host; a run on a clean Windows VM without Qt/VS installed has not been performed (owner action).
14. Owner: MG-127 real-validation sub-gate 'human listening review' is pending: Human listening review not performed.
15. Owner: MG-129 real-validation sub-gate 'real overnight campaign' is pending: Real 8-job campaign (~48 s) interrupted and resumed with measured CPU/GPU (.autonomy/evidence/MG-129/real-campaign/); no overnight run performed.
16. Owner: MG-135 real-validation sub-gate 'clean machine install' is pending: provide real evidence or record not_applicable with a reason
17. Owner: MG-142 real-validation sub-gate 'real CI and MusicXML validation' is blocked: Hosted CI PASS: windows-ci run 46370442125 on 69a7a84 (windows-2022, Qt 6.8.3, Debug+Release ctest) after fixing the Qt 6.8 unnamed table-corner-button accessibility failure. MusicXML XSD validation BLOCKED: owner action - approve obtaining musicxml.xsd 4.0 + xlink.xsd + xml.xsd under the W3C Community Final Specification Agreement; no schema-validity claim is made.
18. Owner: MG-286 real-validation sub-gate 'real model and human comparison' is pending: Human comparison not required (owner decision 2026-11-30, no participant study); the real-model arms remain pending under MG-181.
19. Owner: MG-294 real-validation sub-gate 'real speaker and approved instrument validation' is pending: Real FluidSynth renders done (see MG-098 evidence); the local speaker check and listening are human-only and pending (owner listening session).
20. Owner: MG-295 real-validation sub-gate 'actual DAW import' is pending: provide real evidence or record not_applicable with a reason
21. Owner: MG-298 real-validation sub-gate 'real authorized Claude smoke' is pending: provide real evidence or record not_applicable with a reason
22. Owner: MG-299 real-validation sub-gate 'clean Windows VM' is pending: provide real evidence or record not_applicable with a reason
23. Owner: none for MG-010 (Withdrawn by owner decision. It stays blocked.)
24. Owner: MG-135 release candidate stays blocked (Release candidate ZIP (MidiGenesis-0.1.0-win64.zip) builds and passes install/launch checks on the dev host with Qt and toolchain removed from PATH, but acceptance requires an install on a clean native Windows machine, and tagging/publishing needs owner authorization. Distribution is also on license hold (LGPL source-offer mechanism, VC++ redistribution confirmation)). Decide whether and when to authorize a release; until then nothing is tagged or published.
25. Owner: no tag, release or publication will be made by automation; authorize any release separately and explicitly.
