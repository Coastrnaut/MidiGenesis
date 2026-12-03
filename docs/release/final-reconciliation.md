# Final reconciliation (MG-580, MG-001..MG-643)

Generated from the repository state by `python -I scripts/final_reconcile.py write`; verify with `check`.
Do not edit by hand.

**Result: incomplete** at revision `e2c9f37b0b`.

## Release hold

Release hold: no tag, no release and no publication without the owner's separate authorization. Owner decision OD-4 (2026-11-30): hold. MG-135 (release candidate) stays blocked until the owner authorizes a release; this tool never creates tags, releases or uploads.

## Quality statement

This is a technical reconciliation of identifiers, evidence and history. It makes no claim about musical quality; a complete result is not a listening verdict.

## Inventory

- Plan feature definitions: 643 (MG-001..MG-643)
- Ledger entries: 643
- Spec directories: 136 round 1, 165 round 2, 280 round 3, 30 round 4, 28 round 5
- States: blocked 2, pass 613, pending 28
- Scope: MG-001..MG-643 (ledger round5: 611 + 32)

## Rounds

| Round | IDs | Plan | Passed | States | Distinct source revisions |
|---|---|---|---:|---|---:|
| 1 | MG-001..MG-136 | `docs/archive/autocreator-round1.md` | 134 | blocked 2, pass 134 | 19 |
| 2 | MG-137..MG-301 | `docs/archive/autocreator-round2.md` | 165 | pass 165 | 17 |
| 3 | MG-302..MG-581 | `docs/archive/autocreator-round3.md` | 280 | pass 280 | 16 |
| 4 | MG-582..MG-611 | `docs/archive/autocreator-round4.md` | 30 | pass 30 | 6 |
| 5 | MG-612..MG-643 | `autocreator.md` | 4 | pass 4, pending 28 | 1 |

## Evidence index and owner review

- Evidence index `docs/guides/feature-evidence.md`: 643 of 643 IDs listed; missing: none; current.
- Owner review `docs/round2-owner-review.md`: current.

## Release readiness (MG-571)

Engineering verdict: no-go; release: HOLD; owner-pending sub-gates in the areas: 14; readiness integrity errors: 0.

| Area | Status |
|---|---|
| workspace | go |
| provider | go |
| performance | no-go |
| accessibility | go |
| faults | go |
| journeys | go |
| docs | go |
| ci | no-go |
| licensing | hold |
| round4 | go |
| round5 | pending |

## Round 4 summary (MG-582..MG-611)

**Round 4 result: complete.** Passed 30 of 30; states: pass 30. Owner-pending real-validation sub-gates: 2; owner checks pending: 10 of 10. Owner-pending items are never counted as passed.

### Open Round 4 records

| Feature | Name | State |
|---|---|---|
| none | | |

### Round 4 real-validation sub-gates

| Feature | Scope | State | Note |
|---|---|---|---|
| MG-607 | approved real Claude and local Qwen connect run within the owner spend cap | pass | MG-607 real connect and AI song runs 2026-12-02/03: LM Studio Qwen3.8 27B detect and AI song (no charge); Claude claude-opus-5-5 paste-key connect (1 models request) and AI song (0.53 USD, 35 tool calls); cumulative Claude spend about 62.24 of the 71.71 USD cap |
| MG-608 | owner Narrator checks | pending | - |
| MG-609 | owner visual review of native screenshots | pending | - |

### Owner hands-on checks

| Check | Title | Ledger sub-gates | State | Procedure |
|---|---|---|---|---|
| NR-R4 | Narrator over the Round 4 surfaces | MG-608 | owner-pending | `docs/round4/accessibility-gate.md` |
| HC-R4 | High-contrast walk-through of the Round 4 surfaces | MG-608 | owner-pending | `docs/round4/accessibility-gate.md` |
| AX-R4 | Axe.Windows or FastPass scan of the Round 4 dialogs (owner-installed tool) | MG-608 | owner-pending | `docs/round4/accessibility-gate.md` |
| SCREENSHOT-REVIEW | Owner visual review of the native screenshots | MG-609 | owner-pending | `docs/round4/handoff.md` |
| LISTENING | Owner listening with approved instruments and speakers | MG-092, MG-127, MG-294 | owner-pending | `docs/guides/owner-validation.md` |
| MIDI-DEVICE | Actual MIDI input and output device (loopMIDI, then a physical device) | MG-521, MG-523 | owner-pending | `scripts/owner/midi-device-check.ps1` |
| GPU-CONSOLE | GPU check at the physical console on a quiet host | MG-429 | owner-pending | `scripts/owner/gpu-console-check.ps1` |
| CLEAN-VM | Clean Windows VM install and launch | MG-123, MG-299, MG-579 | owner-pending | `scripts/owner/hyperv-clean-vm.ps1` |
| POWER-CUT | Power-cut recovery (virtual power cut; physical optional) | MG-351 | owner-pending | `scripts/owner/hyperv-clean-vm.ps1` |
| ABLETON-IMPORT | Ableton Live manual import of the production exports (no ledger sub-gate; MG-295 note) | none | owner-pending | `docs/production/daw-import-checklist.md` |

Release hold: no tag, no release and no publication without the owner's separate authorization. Owner decision OD-4 (2026-11-30): hold. MG-135 (release candidate) stays blocked until the owner authorizes a release; this tool never creates tags, releases or uploads.

## Round 5 summary (MG-612..MG-643)

**Round 5 result: incomplete.** Passed 4 of 32; states: pass 4, pending 28. Owner-pending real-validation sub-gates: 1; owner checks pending: 3 of 3. Owner-pending items are never counted as passed.

### Open Round 5 records

| Feature | Name | State |
|---|---|---|
| MG-613 | Song craft research register | pending |
| MG-614 | Specialist roles in the AI song flow | pending |
| MG-615 | Theme recurrence for MGL songs | pending |
| MG-616 | Example corpus repair | pending |
| MG-617 | Whole-melody metrics | pending |
| MG-619 | MGL plan lint | pending |
| MG-620 | Harmony-aware themes | pending |
| MG-621 | Chord-aware melody engines | pending |
| MG-622 | Anti-gaming guards | pending |
| MG-624 | Refused plan retention | pending |
| MG-625 | Prompt kit in the product | pending |
| MG-626 | MCP authoring and keeping work | pending |
| MG-627 | MCP usability | pending |
| MG-628 | Songwriter guide in role prompts | pending |
| MG-629 | Album layer | pending |
| MG-630 | Cross-track album metrics | pending |
| MG-631 | Two-order LLM judge | pending |
| MG-632 | Owner preference loop | pending |
| MG-633 | Provider batch campaigns | pending |
| MG-634 | Prompt aliases and analysis profiles | pending |
| MG-635 | Genre presets | pending |
| MG-636 | Engine robustness per section | pending |
| MG-637 | Plan directive realization | pending |
| MG-638 | Whole-mix register planner | pending |
| MG-639 | Build cache and project count | pending |
| MG-640 | Song and album guide | pending |
| MG-642 | Real song production check | pending |
| MG-643 | Round 5 integration and reconciliation | pending |

### Round 5 real-validation sub-gates

| Feature | Scope | State | Note |
|---|---|---|---|
| MG-642 | approved real Claude and local Qwen song and album production run within a new owner spend cap | pending | - |

### Owner hands-on checks

| Check | Title | Ledger sub-gates | State | Procedure |
|---|---|---|---|---|
| REAL-SONG-R5 | Real Claude and local Qwen song and album production run within the owner spend cap | MG-642 | owner-pending | `docs/round5/round5-plan.md` |
| BLIND-LISTENING-R5 | Owner blind A/B listening of the Round 5 songs with the preference loop | none | owner-pending | `docs/guides/listening-loop.md` |
| PROMPT-AB-R5 | Real prompt A/Bs of the prompt kit and the songwriter guide under an owner cap (no benefit claimed before the result) | none | owner-pending | `specs/625-mg-625-prompt-kit-in-the-product/contracts/ab-protocol.md` |

Release hold: no tag, no release and no publication without the owner's separate authorization. Owner decision OD-4 (2026-11-30): hold. MG-135 (release candidate) stays blocked until the owner authorizes a release; this tool never creates tags, releases or uploads.

## Features not passed

| Feature | Name | State |
|---|---|---|
| MG-010 | Withdrawn feature | blocked |
| MG-135 | Release candidate | blocked |
| MG-613 | Song craft research register | pending |
| MG-614 | Specialist roles in the AI song flow | pending |
| MG-615 | Theme recurrence for MGL songs | pending |
| MG-616 | Example corpus repair | pending |
| MG-617 | Whole-melody metrics | pending |
| MG-619 | MGL plan lint | pending |
| MG-620 | Harmony-aware themes | pending |
| MG-621 | Chord-aware melody engines | pending |
| MG-622 | Anti-gaming guards | pending |
| MG-624 | Refused plan retention | pending |
| MG-625 | Prompt kit in the product | pending |
| MG-626 | MCP authoring and keeping work | pending |
| MG-627 | MCP usability | pending |
| MG-628 | Songwriter guide in role prompts | pending |
| MG-629 | Album layer | pending |
| MG-630 | Cross-track album metrics | pending |
| MG-631 | Two-order LLM judge | pending |
| MG-632 | Owner preference loop | pending |
| MG-633 | Provider batch campaigns | pending |
| MG-634 | Prompt aliases and analysis profiles | pending |
| MG-635 | Genre presets | pending |
| MG-636 | Engine robustness per section | pending |
| MG-637 | Plan directive realization | pending |
| MG-638 | Whole-mix register planner | pending |
| MG-639 | Build cache and project count | pending |
| MG-640 | Song and album guide | pending |
| MG-642 | Real song production check | pending |
| MG-643 | Round 5 integration and reconciliation | pending |

## Evidence

Passed features verified: 613; checks verified: 4354; distinct logs hashed: 416; real-validation passes with real evidence: 15.

Round-1 passes whose recorded source revision predates the current history root: 130 (15 distinct revisions). These frozen records are protected by the round-1 baseline digest (`python -I scripts/baseline_check.py check`); their logs and digests above were verified.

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
| MG-104 | observed DAW imports | pass | daw | Owner approved installing REAPER and a baseline re-freeze for this record (2026-12-01). REAPER 7.86 import observed 2026-12-01: 41 files compared with the independent SMF reader (tracks, notes, tempo/meter, markers, programs, controllers agree); findings being fixed in a versioned export follow-up; FL Studio, Ableton Live, Logic Pro, Cubase pending. |
| MG-119 | manual accessibility review | not_applicable | - | Owner decision 2026-11-30: the manual accessibility walkthrough is not required; automated accessibility checks remain. |
| MG-123 | clean Windows VM launch | pending | - | Clean-PATH launch of the installed package and extracted ZIP passed on the dev host; a run on a clean Windows VM without Qt/VS installed has not been performed (owner action). |
| MG-127 | human listening review | pending | - | Human listening review not performed. |
| MG-128 | real model hybrid run | pass | real-model | Owner-approved local run; loopback only; no reasoning text stored. |
| MG-129 | real overnight campaign | pending | - | Real 8-job campaign (~48 s) interrupted and resumed with measured CPU/GPU (.autonomy/evidence/MG-129/real-campaign/); no overnight run performed. |
| MG-130 | real VisualCore/projectM integration | pass | real-integration | Observed real projectM 4.1.8 integration on the development host (1758/1758 frames, real_projectm CTest 2/2, via MG-296). VisualCore not available on this host: that part not performed. No visual-quality claim. |
| MG-135 | clean machine install | pending | - | - |
| MG-142 | real CI and MusicXML validation | pass | real-integration | Owner approved the MusicXML 4.0 XSDs (2026-12-01); 10/10 exports valid under MSXML 6 and .NET System.Xml.Schema against the official W3C v4.0 schemas (hashes equal the vendored copy); negative control rejected; hosted CI pass on run 46370442125 kept |
| MG-181 | real Claude and local Qwen run | pass | real-model | One owner-approved run: Claude Opus 5.5 (3 calls: model listing, plan, one repair; accepted after repair) and local Qwen qwen/qwen3.8-27b (accepted first try); no key material in evidence. |
| MG-201 | real Claude MCP client session | pass | real-model | Real Claude Code 2.1.312 client (owner's signed-in account) drove midigenesis_mcp over stdio on 2026-11-30: open session, list 9 projects, open, score summary, metrics catalog, close; read-only. |
| MG-285 | human blind listening | not_applicable | - | Owner decision 2026-11-30: no study with human participants will be run; the study package and analysis remain available. |
| MG-286 | real model and human comparison | pass | real-model | Real-model arms implemented (matched system prompt, user text, max_tokens 8192, 2 repairs); Claude-matched subset 30 prompts x seed 2026 + seed 7 P001-P025: Claude direct/tools/A4 (334 requests, 13.016352 USD), Qwen local-llm/local-llm-tools at a 66048-token context (398 requests); exploratory subset, no quality claim |
| MG-287 | human metric validation | not_applicable | - | Owner decision 2026-11-30: no human ratings will be collected; human-metric correlation is not required. No-human validity evidence remains. |
| MG-294 | real speaker and approved instrument validation | pending | - | Real FluidSynth renders done (see MG-098 evidence); the local speaker check and listening are human-only and pending (owner listening session). |
| MG-295 | actual DAW import | pass | daw | Observed REAPER 7.86 import 2026-12-01 of production exports and stems (keyswitches, CC/bend/pressure lanes, programs, tempo/meter, markers agree with the independent reader); findings (stem track names, same-key overlaps) being fixed in a versioned follow-up; Ableton Live 12 owner check separate. |
| MG-296 | real VisualCore/projectM integration | pass | real-integration | Same observed projectM run as MG-130; VisualCore not performed; no visual-quality claim. |
| MG-298 | real authorized Claude smoke | pass | real-model | Actual authorized smoke = MG-181 owner-approved run (Claude Opus 5.5 remote, accepted after one repair; local Qwen accepted first); classified real by the MG-298 classifier; mocks classified separately. |
| MG-299 | clean Windows VM | pending | owner-step | owner action: run scripts/owner/hyperv-clean-vm.ps1 as admin (dry run verified) |
| MG-302 | native actual GUI screenshot inventory | pending | - | - |
| MG-314 | native measured task baseline | pending | - | - |
| MG-351 | optional actual hardware power-cut validation; simulated tests separate | pending | owner-step | owner action: Stop-VM -TurnOff power-cut test automated in scripts/owner/hyperv-clean-vm.ps1 (guest caches lost; host and drive caches not cut); not run |
| MG-375 | approved real Claude/Qwen full-song run | pass | real-model | Full 140-window plan-only vs tool-use: Claude Opus 5.5 effort low (0 tool calls; 14.768592 USD), Claude effort medium with 10 curated read/analyze tools and the draft-check instruction (520 tool calls, all 140 windows merged in both variants; 32.479964 USD), Qwen qwen3.8-27b at a 66048-token context (391 tool calls) plus an 8192-token-context plan_only record; measured only, no quality claim; cumulative Claude 61.711733 of 79.231769 USD |
| MG-429 | native GPU and remote desktop evidence | pending | remote-desktop | RDP timing interrupted by concurrent benchmarks (numbers discarded); NVIDIA OpenGL 4.6 available in RDP, Auto still chooses software; rerun pending a quiet host; owner action: scripts/owner/gpu-console-check.ps1 at the console |
| MG-431 | native visual/interaction smoke | pending | - | Automated integration gate passed with a native screenshot; the interactive visual check by a person is owner-pending. |
| MG-496 | approved real Claude/Qwen smoke if needed | pass | real-model | Owner 2026-12-01 'Qwen + capped Claude': provider_smoke on qwen/qwen3.8-27b (accepted first request) and claude-opus-5-5 (accepted after one repair, req_011ChbHX8fm59whX5jmudNH1 / req_011ChbHXZ7RnYktCTreyUCW1), both validated and replayed; 0.040988 USD |
| MG-521 | actual MIDI input device | pending | owner-step | owner action: install loopMIDI (needs admin for its driver) and run scripts/owner/midi-device-check.ps1 (virtual round trip, then a physical device); probe and script ready |
| MG-523 | actual MIDI output device | pending | owner-step | owner action: install loopMIDI (needs admin for its driver) and run scripts/owner/midi-device-check.ps1 (virtual round trip, then a physical device); probe and script ready |
| MG-526 | actual speaker/DAW validation as available | pending | daw | Actual offline renderer evidence recorded; REAPER 7.86 DAW import observed 2026-12-01 (see MG-104 reaper-20261201T2020Z); speaker listening and hardware device loss remain owner-pending. |
| MG-540 | owner Narrator walkthrough | pending | automated-scan | automated Axe.Windows scan recorded; Narrator NR1-NR5 and high contrast HC1-HC3 owner-pending (nothing listened to) |
| MG-541 | owner accessibility walkthrough | pending | automated-scan | Axe.Windows CLI 2.4.2 automated scan: default shell 5, classic 35 rule errors, all from Qt's UIA bridge (TabItem exposes Invoke; hidden-header table corner cell has an empty rectangle); keyboard-only pass, Narrator and FastPass tab stops stay owner-pending |
| MG-567 | clean machine transfer if available | pending | - | - |
| MG-569 | owner feedback/listening, optional | pending | - | - |
| MG-571 | owner release approvals and real validation | pending | - | - |
| MG-579 | clean Windows VM and distribution rights | pending | - | - |
| MG-607 | approved real Claude and local Qwen connect run within the owner spend cap | pass | real-model | MG-607 real connect and AI song runs 2026-12-02/03: LM Studio Qwen3.8 27B detect and AI song (no charge); Claude claude-opus-5-5 paste-key connect (1 models request) and AI song (0.53 USD, 35 tool calls); cumulative Claude spend about 62.24 of the 71.71 USD cap |
| MG-608 | owner Narrator checks | pending | - | - |
| MG-609 | owner visual review of native screenshots | pending | - | - |
| MG-642 | approved real Claude and local Qwen song and album production run within a new owner spend cap | pending | - | - |

## Blocked

| Feature | Name | Blocker |
|---|---|---|
| MG-010 | Withdrawn feature | Withdrawn by owner decision. |
| MG-135 | Release candidate | Release candidate ZIP (MidiGenesis-0.1.0-win64.zip) builds and passes install/launch checks on the dev host with Qt and toolchain removed from PATH, but acceptance requires an install on a clean native Windows machine, and tagging/publishing needs owner authorization. Distribution is also on license hold (LGPL source-offer mechanism, VC++ redistribution confirmation). |

Tags present: none.

## Commit history

Revision `e2c9f37b0b`; commits: 1476; attribution findings: 0; forbidden-wording findings: 0.

## Integrity errors

None.

## Next actions

1. Lead: release readiness verdict is no-go (areas: workspace go, provider go, performance no-go, accessibility go, faults go, journeys go, docs go, ci no-go, licensing hold, round4 go, round5 pending); see docs/release/release-readiness.md. Release stays on HOLD.
2. Lead: land, gate and record MG-613 (Song craft research register); ledger state is pending.
3. Lead: land, gate and record MG-614 (Specialist roles in the AI song flow); ledger state is pending.
4. Lead: land, gate and record MG-615 (Theme recurrence for MGL songs); ledger state is pending.
5. Lead: land, gate and record MG-616 (Example corpus repair); ledger state is pending.
6. Lead: land, gate and record MG-617 (Whole-melody metrics); ledger state is pending.
7. Lead: land, gate and record MG-619 (MGL plan lint); ledger state is pending.
8. Lead: land, gate and record MG-620 (Harmony-aware themes); ledger state is pending.
9. Lead: land, gate and record MG-621 (Chord-aware melody engines); ledger state is pending.
10. Lead: land, gate and record MG-622 (Anti-gaming guards); ledger state is pending.
11. Lead: land, gate and record MG-624 (Refused plan retention); ledger state is pending.
12. Lead: land, gate and record MG-625 (Prompt kit in the product); ledger state is pending.
13. Lead: land, gate and record MG-626 (MCP authoring and keeping work); ledger state is pending.
14. Lead: land, gate and record MG-627 (MCP usability); ledger state is pending.
15. Lead: land, gate and record MG-628 (Songwriter guide in role prompts); ledger state is pending.
16. Lead: land, gate and record MG-629 (Album layer); ledger state is pending.
17. Lead: land, gate and record MG-630 (Cross-track album metrics); ledger state is pending.
18. Lead: land, gate and record MG-631 (Two-order LLM judge); ledger state is pending.
19. Lead: land, gate and record MG-632 (Owner preference loop); ledger state is pending.
20. Lead: land, gate and record MG-633 (Provider batch campaigns); ledger state is pending.
21. Lead: land, gate and record MG-634 (Prompt aliases and analysis profiles); ledger state is pending.
22. Lead: land, gate and record MG-635 (Genre presets); ledger state is pending.
23. Lead: land, gate and record MG-636 (Engine robustness per section); ledger state is pending.
24. Lead: land, gate and record MG-637 (Plan directive realization); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
25. Lead: land, gate and record MG-638 (Whole-mix register planner); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
26. Lead: land, gate and record MG-639 (Build cache and project count); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
27. Lead: land, gate and record MG-640 (Song and album guide); ledger state is pending.
28. Lead: land, gate and record MG-642 (Real song production check); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
29. Lead: land, gate and record MG-643 (Round 5 integration and reconciliation); ledger state is pending.
30. Lead: after the last feature is recorded on clean main, run `python -I scripts/final_reconcile.py verify --require-complete`, then `write`, commit the report and run `check`.
31. Owner: MG-092 real-validation sub-gate 'real rendered audio comparison' is pending: Synth renders and descriptors are real computation; cross-engine listening comparison with approved instruments not yet performed
32. Owner: MG-099 real-validation sub-gate 'real audio device smoke' is pending: Real default output smoke: device 'Remote Audio' (remote-session redirection) started and consumed 142404 bytes; audibility not confirmed by a human; local speaker test pending
33. Owner: MG-123 real-validation sub-gate 'clean Windows VM launch' is pending: Clean-PATH launch of the installed package and extracted ZIP passed on the dev host; a run on a clean Windows VM without Qt/VS installed has not been performed (owner action).
34. Owner: MG-127 real-validation sub-gate 'human listening review' is pending: Human listening review not performed.
35. Owner: MG-129 real-validation sub-gate 'real overnight campaign' is pending: Real 8-job campaign (~48 s) interrupted and resumed with measured CPU/GPU (.autonomy/evidence/MG-129/real-campaign/); no overnight run performed.
36. Owner: MG-135 real-validation sub-gate 'clean machine install' is pending: provide real evidence or record not_applicable with a reason
37. Owner: MG-294 real-validation sub-gate 'real speaker and approved instrument validation' is pending: Real FluidSynth renders done (see MG-098 evidence); the local speaker check and listening are human-only and pending (owner listening session).
38. Owner: MG-299 real-validation sub-gate 'clean Windows VM' is pending: owner action: run scripts/owner/hyperv-clean-vm.ps1 as admin (dry run verified)
39. Owner: MG-302 real-validation sub-gate 'native actual GUI screenshot inventory' is pending: provide real evidence or record not_applicable with a reason
40. Owner: MG-314 real-validation sub-gate 'native measured task baseline' is pending: provide real evidence or record not_applicable with a reason
41. Owner: MG-351 real-validation sub-gate 'optional actual hardware power-cut validation; simulated tests separate' is pending: owner action: Stop-VM -TurnOff power-cut test automated in scripts/owner/hyperv-clean-vm.ps1 (guest caches lost; host and drive caches not cut); not run
42. Owner: MG-429 real-validation sub-gate 'native GPU and remote desktop evidence' is pending: RDP timing interrupted by concurrent benchmarks (numbers discarded); NVIDIA OpenGL 4.6 available in RDP, Auto still chooses software; rerun pending a quiet host; owner action: scripts/owner/gpu-console-check.ps1 at the console
43. Owner: MG-431 real-validation sub-gate 'native visual/interaction smoke' is pending: Automated integration gate passed with a native screenshot; the interactive visual check by a person is owner-pending.
44. Owner: MG-521 real-validation sub-gate 'actual MIDI input device' is pending: owner action: install loopMIDI (needs admin for its driver) and run scripts/owner/midi-device-check.ps1 (virtual round trip, then a physical device); probe and script ready
45. Owner: MG-523 real-validation sub-gate 'actual MIDI output device' is pending: owner action: install loopMIDI (needs admin for its driver) and run scripts/owner/midi-device-check.ps1 (virtual round trip, then a physical device); probe and script ready
46. Owner: MG-526 real-validation sub-gate 'actual speaker/DAW validation as available' is pending: Actual offline renderer evidence recorded; REAPER 7.86 DAW import observed 2026-12-01 (see MG-104 reaper-20261201T2020Z); speaker listening and hardware device loss remain owner-pending.
47. Owner: MG-540 real-validation sub-gate 'owner Narrator walkthrough' is pending: automated Axe.Windows scan recorded; Narrator NR1-NR5 and high contrast HC1-HC3 owner-pending (nothing listened to)
48. Owner: MG-541 real-validation sub-gate 'owner accessibility walkthrough' is pending: Axe.Windows CLI 2.4.2 automated scan: default shell 5, classic 35 rule errors, all from Qt's UIA bridge (TabItem exposes Invoke; hidden-header table corner cell has an empty rectangle); keyboard-only pass, Narrator and FastPass tab stops stay owner-pending
49. Owner: MG-567 real-validation sub-gate 'clean machine transfer if available' is pending: provide real evidence or record not_applicable with a reason
50. Owner: MG-569 real-validation sub-gate 'owner feedback/listening, optional' is pending: provide real evidence or record not_applicable with a reason
51. Owner: MG-571 real-validation sub-gate 'owner release approvals and real validation' is pending: provide real evidence or record not_applicable with a reason
52. Owner: MG-579 real-validation sub-gate 'clean Windows VM and distribution rights' is pending: provide real evidence or record not_applicable with a reason
53. Owner: MG-608 real-validation sub-gate 'owner Narrator checks' is pending: provide real evidence or record not_applicable with a reason
54. Owner: MG-609 real-validation sub-gate 'owner visual review of native screenshots' is pending: provide real evidence or record not_applicable with a reason
55. Owner: MG-642 real-validation sub-gate 'approved real Claude and local Qwen song and album production run within a new owner spend cap' is pending: provide real evidence or record not_applicable with a reason
56. Owner: Round 4 owner check NR-R4 (Narrator over the Round 4 surfaces) is owner-pending; procedure: docs/round4/accessibility-gate.md; tracked by MG-608 real-validation sub-gate(s).
57. Owner: Round 4 owner check HC-R4 (High-contrast walk-through of the Round 4 surfaces) is owner-pending; procedure: docs/round4/accessibility-gate.md; tracked by MG-608 real-validation sub-gate(s).
58. Owner: Round 4 owner check AX-R4 (Axe.Windows or FastPass scan of the Round 4 dialogs (owner-installed tool)) is owner-pending; procedure: docs/round4/accessibility-gate.md; tracked by MG-608 real-validation sub-gate(s).
59. Owner: Round 4 owner check SCREENSHOT-REVIEW (Owner visual review of the native screenshots) is owner-pending; procedure: docs/round4/handoff.md; tracked by MG-609 real-validation sub-gate(s).
60. Owner: Round 4 owner check LISTENING (Owner listening with approved instruments and speakers) is owner-pending; procedure: docs/guides/owner-validation.md; tracked by MG-092, MG-127, MG-294 real-validation sub-gate(s).
61. Owner: Round 4 owner check MIDI-DEVICE (Actual MIDI input and output device (loopMIDI, then a physical device)) is owner-pending; procedure: scripts/owner/midi-device-check.ps1; tracked by MG-521, MG-523 real-validation sub-gate(s).
62. Owner: Round 4 owner check GPU-CONSOLE (GPU check at the physical console on a quiet host) is owner-pending; procedure: scripts/owner/gpu-console-check.ps1; tracked by MG-429 real-validation sub-gate(s).
63. Owner: Round 4 owner check CLEAN-VM (Clean Windows VM install and launch) is owner-pending; procedure: scripts/owner/hyperv-clean-vm.ps1; tracked by MG-123, MG-299, MG-579 real-validation sub-gate(s).
64. Owner: Round 4 owner check POWER-CUT (Power-cut recovery (virtual power cut; physical optional)) is owner-pending; procedure: scripts/owner/hyperv-clean-vm.ps1; tracked by MG-351 real-validation sub-gate(s).
65. Owner: Round 4 owner check ABLETON-IMPORT (Ableton Live manual import of the production exports (no ledger sub-gate; MG-295 note)) is owner-pending; procedure: docs/production/daw-import-checklist.md; tracked by no ledger sub-gate (record evidence before it can count).
66. Owner: Round 5 owner check REAL-SONG-R5 (Real Claude and local Qwen song and album production run within the owner spend cap) is owner-pending; procedure: docs/round5/round5-plan.md; tracked by MG-642 real-validation sub-gate(s).
67. Owner: Round 5 owner check BLIND-LISTENING-R5 (Owner blind A/B listening of the Round 5 songs with the preference loop) is owner-pending; procedure: docs/guides/listening-loop.md; tracked by no ledger sub-gate (record evidence before it can count).
68. Owner: Round 5 owner check PROMPT-AB-R5 (Real prompt A/Bs of the prompt kit and the songwriter guide under an owner cap (no benefit claimed before the result)) is owner-pending; procedure: specs/625-mg-625-prompt-kit-in-the-product/contracts/ab-protocol.md; tracked by no ledger sub-gate (record evidence before it can count).
69. Owner: none for MG-010 (Withdrawn by owner decision. It stays blocked.)
70. Owner: MG-135 release candidate stays blocked (Release candidate ZIP (MidiGenesis-0.1.0-win64.zip) builds and passes install/launch checks on the dev host with Qt and toolchain removed from PATH, but acceptance requires an install on a clean native Windows machine, and tagging/publishing needs owner authorization. Distribution is also on license hold (LGPL source-offer mechanism, VC++ redistribution confirmation)). Decide whether and when to authorize a release; until then nothing is tagged or published.
71. Owner: no tag, release or publication will be made by automation; authorize any release separately and explicitly.
