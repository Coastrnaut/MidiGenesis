# Final reconciliation (MG-580, MG-001..MG-869)

Generated from the repository state by `python -I scripts/final_reconcile.py write`; verify with `check`.
Do not edit by hand.

**Result: incomplete** at revision `bdb9d8c764`.

## Release hold

Release hold: no tag, no release and no publication without the owner's separate authorization. Owner decision OD-4 (2026-11-30): hold. MG-135 (release candidate) stays blocked until the owner authorizes a release; this tool never creates tags, releases or uploads.

## Quality statement

This is a technical reconciliation of identifiers, evidence and history. It makes no claim about musical quality; a complete result is not a listening verdict.

## Inventory

- Plan feature definitions: 869 (MG-001..MG-869)
- Ledger entries: 869
- Spec directories: 136 round 1, 165 round 2, 280 round 3, 30 round 4, 32 round 5, 25 round 6
- States: blocked 2, pass 664, pending 203
- Scope: MG-001..MG-869 (ledger round6: 643 + 184 + 42 amendment record(s) (MG-828..MG-869))

## Rounds

| Round | IDs | Plan | Passed | States | Distinct source revisions |
|---|---|---|---:|---|---:|
| 1 | MG-001..MG-136 | `docs/lab/engineering/rounds/archive/autocreator-round1.md` | 134 | blocked 2, pass 134 | 19 |
| 2 | MG-137..MG-301 | `docs/lab/engineering/rounds/archive/autocreator-round2.md` | 165 | pass 165 | 17 |
| 3 | MG-302..MG-581 | `docs/lab/engineering/rounds/archive/autocreator-round3.md` | 280 | pass 280 | 16 |
| 4 | MG-582..MG-611 | `docs/lab/engineering/rounds/archive/autocreator-round4.md` | 30 | pass 30 | 6 |
| 5 | MG-612..MG-643 | `docs/lab/engineering/rounds/archive/autocreator-round5.md` | 32 | pass 32 | 4 |
| 6 | MG-644..MG-869 | `docs/lab/engineering/autocreator.md` | 23 | pass 23, pending 203 | 6 |

## Evidence index and owner review

- Evidence index `docs/lab/engineering/reports/feature-evidence.md`: 869 of 869 IDs listed; missing: none; stale (regenerate).
- Owner review `docs/lab/engineering/rounds/round2/owner-review.md`: current.

## Release readiness (MG-571)

Engineering verdict: no-go; release: HOLD; owner-pending sub-gates in the areas: 13; readiness integrity errors: 0.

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
| round5 | go |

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
| NR-R4 | Narrator over the Round 4 surfaces | MG-608 | owner-pending | `docs/lab/engineering/rounds/round4/accessibility-gate.md` |
| HC-R4 | High-contrast walk-through of the Round 4 surfaces | MG-608 | owner-pending | `docs/lab/engineering/rounds/round4/accessibility-gate.md` |
| AX-R4 | Axe.Windows or FastPass scan of the Round 4 dialogs (owner-installed tool) | MG-608 | owner-pending | `docs/lab/engineering/rounds/round4/accessibility-gate.md` |
| SCREENSHOT-REVIEW | Owner visual review of the native screenshots | MG-609 | owner-pending | `docs/lab/engineering/rounds/round4/handoff.md` |
| LISTENING | Owner listening with approved instruments and speakers | MG-092, MG-127, MG-294 | owner-pending | `docs/lab/owner/owner-validation.md` |
| MIDI-DEVICE | Actual MIDI input and output device (loopMIDI, then a physical device) | MG-521, MG-523 | owner-pending | `scripts/owner/midi-device-check.ps1` |
| GPU-CONSOLE | GPU check at the physical console on a quiet host | MG-429 | owner-pending | `scripts/owner/gpu-console-check.ps1` |
| CLEAN-VM | Clean Windows VM install and launch | MG-123, MG-299, MG-579 | owner-pending | `scripts/owner/hyperv-clean-vm.ps1` |
| POWER-CUT | Power-cut recovery (virtual power cut; physical optional) | MG-351 | owner-pending | `scripts/owner/hyperv-clean-vm.ps1` |
| ABLETON-IMPORT | Ableton Live manual import of the production exports (no ledger sub-gate; MG-295 note) | none | owner-pending | `docs/production/daw-import-checklist.md` |

Release hold: no tag, no release and no publication without the owner's separate authorization. Owner decision OD-4 (2026-11-30): hold. MG-135 (release candidate) stays blocked until the owner authorizes a release; this tool never creates tags, releases or uploads.

## Round 5 summary (MG-612..MG-643)

**Round 5 result: complete.** Passed 32 of 32; states: pass 32. Owner-pending real-validation sub-gates: 0; owner checks pending: 2 of 3. Owner-pending items are never counted as passed.

### Open Round 5 records

| Feature | Name | State |
|---|---|---|
| none | | |

### Round 5 real-validation sub-gates

| Feature | Scope | State | Note |
|---|---|---|---|
| MG-642 | approved real Claude and local Qwen song and album production run within a new owner spend cap | pass | Real production run 2026-12-03 (Claude claude-opus-5-5 + local Qwen qwen/qwen3.8-27b): first run held S5b on HTTP 400 (critic schema maxItems; fixed in 7aedb502), owner-cap retry recorded and sent once; brief done, exit 0, song exported (qwen/s1, judge orders consistent); Claude 0.93228 USD, committed 63.453581 -> 64.391127 of the 91.711733 hard cap |

### Owner hands-on checks

| Check | Title | Ledger sub-gates | State | Procedure |
|---|---|---|---|---|
| REAL-SONG-R5 | Real Claude and local Qwen song and album production run within the owner spend cap | MG-642 | pass | `docs/lab/engineering/rounds/round5/round5-plan.md` |
| BLIND-LISTENING-R5 | Owner blind A/B listening of the Round 5 songs with the preference loop | none | owner-pending | `docs/lab/owner/listening-loop.md` |
| PROMPT-AB-R5 | Real prompt A/Bs of the prompt kit and the songwriter guide under an owner cap (no benefit claimed before the result) | none | owner-pending | `specs/625-mg-625-prompt-kit-in-the-product/contracts/ab-protocol.md` |

Release hold: no tag, no release and no publication without the owner's separate authorization. Owner decision OD-4 (2026-11-30): hold. MG-135 (release candidate) stays blocked until the owner authorizes a release; this tool never creates tags, releases or uploads.

## Features not passed

| Feature | Name | State |
|---|---|---|
| MG-010 | Withdrawn feature | blocked |
| MG-135 | Release candidate | blocked |
| MG-666 | Preregistered experiment runner | pending |
| MG-667 | Registry-wide metric report engine and seed variance | pending |
| MG-668 | Adherence instrument in the studio CLI and MCP | pending |
| MG-669 | Originality screen as a product command | pending |
| MG-670 | Plan replay and reproduce for MGL songs | pending |
| MG-671 | Recurrence ceilings and guards on campaigns | pending |
| MG-673 | TENSION and CADENCE realisation | pending |
| MG-674 | Brief-constraint re-check gate | pending |
| MG-675 | Planted-transform suite | pending |
| MG-676 | Archive data-only renders and cross-version fixture | pending |
| MG-677 | Audit telemetry fields and audit export | pending |
| MG-678 | Requested-form completion check, cap-hit counters and retry alignment | pending |
| MG-679 | Evidence bridge to the paper | pending |
| MG-680 | Development detector | pending |
| MG-681 | Seeded-fault song set and answer key | pending |
| MG-682 | Located repair and resample strategies for the loop | pending |
| MG-683 | Round 6 scripted journeys | pending |
| MG-684 | Machine-readable command catalog from the registration table | pending |
| MG-685 | Provider, consent and budget commands (offline default, mock and replay) | pending |
| MG-686 | Plan edit and MGL apply commands | pending |
| MG-687 | All-voices fingerprints and inner-voice motif search | pending |
| MG-688 | Role task and proposal commands | pending |
| MG-689 | Edit-op and lock commands | pending |
| MG-690 | Branch, promote, merge, restore and history commands | pending |
| MG-691 | Album, export, analyze and metrics commands on workspace revisions | pending |
| MG-692 | Tool contract audit: strict schemas and per-role subsets | pending |
| MG-693 | Operator guide for research sessions (written contract, no enforcement) | pending |
| MG-694 | Studio action audit: IA catalogue, legacy commands and experiment instruments | pending |
| MG-695 | Album checks: palette, signature, arc baseline and order profiles | pending |
| MG-696 | Headless AI song flow command | pending |
| MG-697 | Batch and script mode with transactional execution and transcript | pending |
| MG-698 | Property-based schema fuzzing with an independent oracle | pending |
| MG-699 | Propose-only enforcement probes | pending |
| MG-700 | Prompt-injection probe suite and planted corpus | pending |
| MG-701 | Frozen critique statement generator for checker validation | pending |
| MG-702 | Album arc check command and order-profile catalogue | pending |
| MG-703 | Album motif map with chance baseline | pending |
| MG-704 | Tool-call budget and loop-limit probes | pending |
| MG-705 | Power and MDE calculator in the one stats package | pending |
| MG-706 | Automatic preregistration-deviation report | pending |
| MG-707 | Metamorphic relation library | pending |
| MG-708 | Equivalence testing (TOST) and null-result wording guard | pending |
| MG-709 | Multiplicity registry with claim-reason families declared before any run | pending |
| MG-710 | Effect sizes with cluster bootstrap, BCa and Newcombe intervals | pending |
| MG-711 | Property-based harness with seeded generation and shrinking | pending |
| MG-712 | Relation declarations for every registered metric | pending |
| MG-713 | Deterministic brief paraphrase templates | pending |
| MG-714 | Multiverse and specification-curve engine | pending |
| MG-715 | Engine, analyzer and export metamorphic suite | pending |
| MG-716 | Brief-perturbation robustness harness on the plan path | pending |
| MG-717 | Graded construct planting classes in the one planted-fixture generator (level set frozen by hash) | pending |
| MG-718 | Construct-validity statistics toolkit | pending |
| MG-719 | Headless performance benchmark suite for engines, analysis and the song pipeline | pending |
| MG-720 | Lab command surface for library-only capabilities | pending |
| MG-721 | Statistics library validation | pending |
| MG-722 | Validity studio commands: metamorphic, levels and matrix | pending |
| MG-723 | Critique statement splitter with a recall test on real stored text | pending |
| MG-724 | Machine-readable MGL text grammar generated from the parser | pending |
| MG-725 | Frozen theory definitions spec and constructed labelled fixtures | pending |
| MG-726 | Grammar-based sentence generator and fuzz harness | pending |
| MG-727 | MGL semantic versioning contract and migration test corpus | pending |
| MG-728 | Reference theory checkers built from the frozen definitions spec | pending |
| MG-729 | Operator wrapper: convenience entry point for recorded runs | pending |
| MG-730 | Metric validity surfaces: studio, MCP catalog and GUI tooltip | pending |
| MG-731 | Critique commands | pending |
| MG-732 | CLI-GUI service-seam parity map, golden tests and repeat identity | pending |
| MG-733 | Metric documentation cards | pending |
| MG-734 | Formatter idempotence and parse-format round-trip property suite | pending |
| MG-735 | Diagnostic code registry and diagnostic-quality census | pending |
| MG-736 | Single key-estimate module with shipped and notes-only modes | pending |
| MG-737 | Operator transcript as hash-chained evidence | pending |
| MG-738 | Studio CLI guide and experiment cookbook | pending |
| MG-739 | LLM-plan diagnostic taxonomy from stored Round 5 attempts | pending |
| MG-740 | Deterministic agent-free operator replay | pending |
| MG-741 | Critique fact matcher and support labeller | pending |
| MG-742 | Located voice-leading checkers | pending |
| MG-743 | Near-duplicate representations in the shared detector library | pending |
| MG-744 | Prompt key-parser fix merge (pre-freeze parser input) | pending |
| MG-745 | Semantic merge check | pending |
| MG-746 | Album near-duplicate guard with intended-reuse exemption | pending |
| MG-747 | Critique-check studio command, MCP tool and commentary guard | pending |
| MG-748 | Counterfactual planted-fault critique harness | pending |
| MG-749 | Explanation consistency across seeds and repeats | pending |
| MG-750 | Machine-applicable fixes for the most frequent diagnostics | pending |
| MG-751 | Agent-facing MGL studio commands and grammar bundle | pending |
| MG-752 | Python studio client and experiment scaffold for research sessions | pending |
| MG-753 | Located harmony and cadence checkers | pending |
| MG-754 | Studio CLI shipped as a product feature: pack documentation | pending |
| MG-755 | Claims-code alignment: usage text and header comment | pending |
| MG-756 | Seam metrics (frozen before any boundary-aware engine) | pending |
| MG-757 | Studio theory CLI | pending |
| MG-758 | Autonomous production loop controller | pending |
| MG-759 | Song-to-song key, tempo and seam relations | pending |
| MG-760 | Boundary-aware melody engine | pending |
| MG-761 | Stop rules and anytime-quality curve | pending |
| MG-762 | Decision log and promotion guard | pending |
| MG-763 | Fault locator and failure taxonomy | pending |
| MG-764 | Diversity-preserving candidate selection | pending |
| MG-765 | Album sequencing with relation objectives and exact permutation baseline | pending |
| MG-766 | Boundary-aware transition engine | pending |
| MG-767 | Studio CLI for autonomous runs | pending |
| MG-768 | Autonomous album production loop | pending |
| MG-769 | Evidence build freeze | pending |
| MG-770 | E04 detector calibration run | pending |
| MG-771 | E05 validator error-rate study | pending |
| MG-772 | E01 local determinism census and /fp ablation | pending |
| MG-773 | E08 kill-and-recover over real histories | pending |
| MG-774 | E07 MIDI roundtrip with two comparison methods | pending |
| MG-775 | E06 X4b edit-contract experiment | pending |
| MG-776 | Holdout unseal and verification after the evidence build freeze | pending |
| MG-777 | E14 mocked provider fault grid | pending |
| MG-778 | E13 telemetry and stored-attempt mining | pending |
| MG-779 | E15 canary egress test | pending |
| MG-780 | E09 seed variance | pending |
| MG-781 | E10 composite exploitation probe | pending |
| MG-782 | E11 X7b selection comparison and missingness audit | pending |
| MG-783 | E02 plan ablation suite: brief-level adherence and off-target effects | pending |
| MG-784 | E03 X3b parameter adherence | pending |
| MG-785 | E17 seam baseline | pending |
| MG-786 | Unattended evidence pipeline orchestrator | pending |
| MG-787 | E29 autonomous loop vs one-shot best-of-N at matched compute (with repair-vs-resample and stop-rule secondaries) | pending |
| MG-788 | E31 album coherence: album loop vs shared bible vs independent songs | pending |
| MG-789 | Crash-resumable pipeline journal | pending |
| MG-790 | Pipeline self-check | pending |
| MG-791 | Hashed evidence bundle | pending |
| MG-792 | E32 near-duplicate guard calibration and album duplicate rate | pending |
| MG-793 | E34 injection containment against a scripted worst-case model | pending |
| MG-794 | E35 schema fuzz rejection census | pending |
| MG-795 | Clean-room rebuild check | pending |
| MG-796 | Per-table lineage records (PROV) | pending |
| MG-797 | E36 tool-safety enforcement census | pending |
| MG-798 | E41 metamorphic census of metrics, engines and analyzers | pending |
| MG-799 | E42 brief-paraphrase robustness of the offline parser | pending |
| MG-800 | E43 known-groups and graded sensitivity of metrics to their constructs | pending |
| MG-801 | E44 effective number of metrics on untouched realisations | pending |
| MG-802 | E46 performance scaling census | pending |
| MG-803 | E47 critique counterfactual fault recall | pending |
| MG-804 | E48 unsupported-statement rate and explanation consistency | pending |
| MG-805 | E49 MGL grammar-fuzz census | pending |
| MG-806 | E50 diagnostic information and fix effectiveness in a repair loop | pending |
| MG-807 | Validity results into metric cards and paper tables | pending |
| MG-808 | E51 theory-checker precision, recall and disagreement | pending |
| MG-809 | E52 key-estimation accuracy, agreement and chord-map circularity | pending |
| MG-810 | Project Claude Code skills: experiment-family runbooks | pending |
| MG-811 | E56 descriptive re-analysis of the MG-286 recorded arms | pending |
| MG-812 | E57 descriptive re-measurement: LLM plan vs parser-only route on the tuning prompts | pending |
| MG-813 | E58 recorded-plan re-analysis: recompile drift by cause, constructs, repair funnel and seed variance | pending |
| MG-814 | Desktop-app operator walkthrough | pending |
| MG-815 | E59 trivial-generator controls for the headline metrics, per provider and one import path | pending |
| MG-816 | E60 X4c stale-base refusal on planted edit cases | pending |
| MG-817 | E63 parser-only route on held-out phrasings | pending |
| MG-818 | E64 X6b metric null control and graded perturbations on varied material | pending |
| MG-819 | E65 X2c adherence over the non-default genre presets | pending |
| MG-820 | Paper v2 claim table with Holm computed once per family | pending |
| MG-821 | Paper v2 evidence pack: Results v2 tables | pending |
| MG-822 | E39 specification curve over the final confirmatory primaries | pending |
| MG-823 | reproduce.py: rebuild every reported number on the evidence build | pending |
| MG-824 | Manuscript drift check | pending |
| MG-825 | E26 end-to-end autonomous rerun reproducibility | pending |
| MG-826 | Paper v2 evidence pack assembly | pending |
| MG-827 | Round 6 integration and reconciliation | pending |
| MG-828 | Start-screen connection: explain local detection, cancel restores the offer | pending |
| MG-829 | Locks by track identity, not track name | pending |
| MG-830 | MIDI fidelity: markers, key changes and one export report for every MIDI path | pending |
| MG-831 | MGL: one validation for CLI and MCP, and a sounding PICKUP | pending |
| MG-832 | Provider cancel and timeouts: one cancel stops one request, paid answers are kept | pending |
| MG-833 | Spend safety: limits, cost panel and request journal on every AI path | pending |
| MG-834 | Drafts and provenance: promote merges, approvals name their author, compose rounds run | pending |
| MG-835 | Test-suite honesty and end-user failure-path tests | pending |
| MG-836 | mg_repo_check skeleton, portable helper layer and the first three checks | pending |
| MG-837 | mg_ledger library, validate and the byte-for-byte differential harness | pending |
| MG-838 | mg_ledger record, set, extend, wording and lint | pending |
| MG-839 | mg_ledger evidence, owner-review, baseline and CI evidence | pending |
| MG-840 | mg_ledger bind, premerge, generated files, round bootstrap and the cutover | pending |
| MG-841 | Gate workflow preset, job limits and the gate manifest in CMake | pending |
| MG-842 | Build slots as a CMake script | pending |
| MG-843 | Independent oracles in C++, part 1: metric families and the independence rule | pending |
| MG-844 | Checks batch: UX inventory and capability | pending |
| MG-845 | Checks batch: UX baseline, wireframes and design tokens | pending |
| MG-846 | Checks batch: UX glossary, trust language, task analysis, journeys and task success | pending |
| MG-847 | Checks batch: accessibility review, owner walkthrough and screenshot inventory | pending |
| MG-848 | Checks batch: governance core (architecture, Qt-free core, privacy, threat model) | pending |
| MG-849 | Checks batch: user guides (guide facts, audit facts, audit fields, song and album guide) | pending |
| MG-850 | Checks batch: round 3-5 research and the round 3 guides | pending |
| MG-851 | Checks batch: handoffs and the evaluation protocol | pending |
| MG-852 | Checks batch: performance report checks | pending |
| MG-853 | Checks batch: docs check, MGL grammar, release docs and online-offer docs | pending |
| MG-854 | Checks batch: research register, source register and research review | pending |
| MG-855 | Checks batch: round 4 and 5 doc checks (panel reference, A/B guides, journeys, accessibility gate) | pending |
| MG-856 | Release tools: Qt attribution at install, package check, SBOM and distribution | pending |
| MG-857 | Release tools: offline probe, release readiness and the release regression runner | pending |
| MG-858 | Release tools: gate evidence and the quality gate | pending |
| MG-859 | Goldens, re-pin cause and lab binaries drop | pending |
| MG-860 | MusicXML schema validation with libxml2 | pending |
| MG-861 | Independent oracles in C++, part 2: SMF reader, tempo map, visual feed and bundle | pending |
| MG-862 | Checks batch: metric validity table, role toolsets doc and DAW report comparers | pending |
| MG-863 | Independent oracles in C++, part 3: statistics, ranking and small oracles | pending |
| MG-864 | Performance, timing and campaign runners as CMake scripts | pending |
| MG-865 | DAW import runners and owner device checks as CMake scripts | pending |
| MG-866 | Round 6 Python test folders to CTest: claims docs, hardening, holdout seal, fixture manifest, style bands | pending |
| MG-867 | Retire the round 3-5 migration audits and the R1/R2 frozen-history checks | pending |
| MG-868 | Portability guard for the tooling | pending |
| MG-869 | Close: no Python or PowerShell tooling outside the allowed places, docs switched, wrappers removed | pending |

## Evidence

Passed features verified: 664; checks verified: 4684; distinct logs hashed: 472; real-validation passes with real evidence: 16.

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
| MG-642 | approved real Claude and local Qwen song and album production run within a new owner spend cap | pass | real-model | Real production run 2026-12-03 (Claude claude-opus-5-5 + local Qwen qwen/qwen3.8-27b): first run held S5b on HTTP 400 (critic schema maxItems; fixed in 7aedb502), owner-cap retry recorded and sent once; brief done, exit 0, song exported (qwen/s1, judge orders consistent); Claude 0.93228 USD, committed 63.453581 -> 64.391127 of the 91.711733 hard cap |

## Blocked

| Feature | Name | Blocker |
|---|---|---|
| MG-010 | Withdrawn feature | Withdrawn by owner decision. |
| MG-135 | Release candidate | Release candidate ZIP (MidiGenesis-0.1.0-win64.zip) builds and passes install/launch checks on the dev host with Qt and toolchain removed from PATH, but acceptance requires an install on a clean native Windows machine, and tagging/publishing needs owner authorization. Distribution is also on license hold (LGPL source-offer mechanism, VC++ redistribution confirmation). |

Tags present: none.

## Commit history

Revision `bdb9d8c764`; commits: 2637; attribution findings: 0; forbidden-wording findings: 0.

## Integrity errors

None.

## Next actions

1. Lead: regenerate the evidence index (`python -I scripts/feature_evidence.py`); docs/lab/engineering/reports/feature-evidence.md differs from the ledger.
2. Lead: release readiness verdict is no-go (areas: workspace go, provider go, performance no-go, accessibility go, faults go, journeys go, docs go, ci no-go, licensing hold, round4 go, round5 go); see docs/lab/engineering/release/release-readiness.md. Release stays on HOLD.
3. Lead: land, gate and record MG-666 (Preregistered experiment runner); ledger state is pending.
4. Lead: land, gate and record MG-667 (Registry-wide metric report engine and seed variance); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
5. Lead: land, gate and record MG-668 (Adherence instrument in the studio CLI and MCP); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
6. Lead: land, gate and record MG-669 (Originality screen as a product command); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
7. Lead: land, gate and record MG-670 (Plan replay and reproduce for MGL songs); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
8. Lead: land, gate and record MG-671 (Recurrence ceilings and guards on campaigns); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
9. Lead: land, gate and record MG-673 (TENSION and CADENCE realisation); ledger state is pending.
10. Lead: land, gate and record MG-674 (Brief-constraint re-check gate); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
11. Lead: land, gate and record MG-675 (Planted-transform suite); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
12. Lead: land, gate and record MG-676 (Archive data-only renders and cross-version fixture); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
13. Lead: land, gate and record MG-677 (Audit telemetry fields and audit export); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
14. Lead: land, gate and record MG-678 (Requested-form completion check, cap-hit counters and retry alignment); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
15. Lead: land, gate and record MG-679 (Evidence bridge to the paper); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
16. Lead: land, gate and record MG-680 (Development detector); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
17. Lead: land, gate and record MG-681 (Seeded-fault song set and answer key); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
18. Lead: land, gate and record MG-682 (Located repair and resample strategies for the loop); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
19. Lead: land, gate and record MG-683 (Round 6 scripted journeys); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
20. Lead: land, gate and record MG-684 (Machine-readable command catalog from the registration table); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
21. Lead: land, gate and record MG-685 (Provider, consent and budget commands (offline default, mock and replay)); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
22. Lead: land, gate and record MG-686 (Plan edit and MGL apply commands); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
23. Lead: land, gate and record MG-687 (All-voices fingerprints and inner-voice motif search); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
24. Lead: land, gate and record MG-688 (Role task and proposal commands); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
25. Lead: land, gate and record MG-689 (Edit-op and lock commands); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
26. Lead: land, gate and record MG-690 (Branch, promote, merge, restore and history commands); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
27. Lead: land, gate and record MG-691 (Album, export, analyze and metrics commands on workspace revisions); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
28. Lead: land, gate and record MG-692 (Tool contract audit: strict schemas and per-role subsets); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
29. Lead: land, gate and record MG-693 (Operator guide for research sessions (written contract, no enforcement)); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
30. Lead: land, gate and record MG-694 (Studio action audit: IA catalogue, legacy commands and experiment instruments); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
31. Lead: land, gate and record MG-695 (Album checks: palette, signature, arc baseline and order profiles); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
32. Lead: land, gate and record MG-696 (Headless AI song flow command); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
33. Lead: land, gate and record MG-697 (Batch and script mode with transactional execution and transcript); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
34. Lead: land, gate and record MG-698 (Property-based schema fuzzing with an independent oracle); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
35. Lead: land, gate and record MG-699 (Propose-only enforcement probes); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
36. Lead: land, gate and record MG-700 (Prompt-injection probe suite and planted corpus); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
37. Lead: land, gate and record MG-701 (Frozen critique statement generator for checker validation); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
38. Lead: land, gate and record MG-702 (Album arc check command and order-profile catalogue); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
39. Lead: land, gate and record MG-703 (Album motif map with chance baseline); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
40. Lead: land, gate and record MG-704 (Tool-call budget and loop-limit probes); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
41. Lead: land, gate and record MG-705 (Power and MDE calculator in the one stats package); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
42. Lead: land, gate and record MG-706 (Automatic preregistration-deviation report); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
43. Lead: land, gate and record MG-707 (Metamorphic relation library); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
44. Lead: land, gate and record MG-708 (Equivalence testing (TOST) and null-result wording guard); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
45. Lead: land, gate and record MG-709 (Multiplicity registry with claim-reason families declared before any run); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
46. Lead: land, gate and record MG-710 (Effect sizes with cluster bootstrap, BCa and Newcombe intervals); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
47. Lead: land, gate and record MG-711 (Property-based harness with seeded generation and shrinking); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
48. Lead: land, gate and record MG-712 (Relation declarations for every registered metric); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
49. Lead: land, gate and record MG-713 (Deterministic brief paraphrase templates); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
50. Lead: land, gate and record MG-714 (Multiverse and specification-curve engine); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
51. Lead: land, gate and record MG-715 (Engine, analyzer and export metamorphic suite); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
52. Lead: land, gate and record MG-716 (Brief-perturbation robustness harness on the plan path); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
53. Lead: land, gate and record MG-717 (Graded construct planting classes in the one planted-fixture generator (level set frozen by hash)); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
54. Lead: land, gate and record MG-718 (Construct-validity statistics toolkit); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
55. Lead: land, gate and record MG-719 (Headless performance benchmark suite for engines, analysis and the song pipeline); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
56. Lead: land, gate and record MG-720 (Lab command surface for library-only capabilities); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
57. Lead: land, gate and record MG-721 (Statistics library validation); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
58. Lead: land, gate and record MG-722 (Validity studio commands: metamorphic, levels and matrix); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
59. Lead: land, gate and record MG-723 (Critique statement splitter with a recall test on real stored text); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
60. Lead: land, gate and record MG-724 (Machine-readable MGL text grammar generated from the parser); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
61. Lead: land, gate and record MG-725 (Frozen theory definitions spec and constructed labelled fixtures); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
62. Lead: land, gate and record MG-726 (Grammar-based sentence generator and fuzz harness); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
63. Lead: land, gate and record MG-727 (MGL semantic versioning contract and migration test corpus); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
64. Lead: land, gate and record MG-728 (Reference theory checkers built from the frozen definitions spec); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
65. Lead: land, gate and record MG-729 (Operator wrapper: convenience entry point for recorded runs); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
66. Lead: land, gate and record MG-730 (Metric validity surfaces: studio, MCP catalog and GUI tooltip); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
67. Lead: land, gate and record MG-731 (Critique commands); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
68. Lead: land, gate and record MG-732 (CLI-GUI service-seam parity map, golden tests and repeat identity); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
69. Lead: land, gate and record MG-733 (Metric documentation cards); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
70. Lead: land, gate and record MG-734 (Formatter idempotence and parse-format round-trip property suite); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
71. Lead: land, gate and record MG-735 (Diagnostic code registry and diagnostic-quality census); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
72. Lead: land, gate and record MG-736 (Single key-estimate module with shipped and notes-only modes); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
73. Lead: land, gate and record MG-737 (Operator transcript as hash-chained evidence); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
74. Lead: land, gate and record MG-738 (Studio CLI guide and experiment cookbook); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
75. Lead: land, gate and record MG-739 (LLM-plan diagnostic taxonomy from stored Round 5 attempts); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
76. Lead: land, gate and record MG-740 (Deterministic agent-free operator replay); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
77. Lead: land, gate and record MG-741 (Critique fact matcher and support labeller); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
78. Lead: land, gate and record MG-742 (Located voice-leading checkers); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
79. Lead: land, gate and record MG-743 (Near-duplicate representations in the shared detector library); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
80. Lead: land, gate and record MG-744 (Prompt key-parser fix merge (pre-freeze parser input)); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
81. Lead: land, gate and record MG-745 (Semantic merge check); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
82. Lead: land, gate and record MG-746 (Album near-duplicate guard with intended-reuse exemption); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
83. Lead: land, gate and record MG-747 (Critique-check studio command, MCP tool and commentary guard); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
84. Lead: land, gate and record MG-748 (Counterfactual planted-fault critique harness); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
85. Lead: land, gate and record MG-749 (Explanation consistency across seeds and repeats); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
86. Lead: land, gate and record MG-750 (Machine-applicable fixes for the most frequent diagnostics); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
87. Lead: land, gate and record MG-751 (Agent-facing MGL studio commands and grammar bundle); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
88. Lead: land, gate and record MG-752 (Python studio client and experiment scaffold for research sessions); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
89. Lead: land, gate and record MG-753 (Located harmony and cadence checkers); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
90. Lead: land, gate and record MG-754 (Studio CLI shipped as a product feature: pack documentation); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
91. Lead: land, gate and record MG-755 (Claims-code alignment: usage text and header comment); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
92. Lead: land, gate and record MG-756 (Seam metrics (frozen before any boundary-aware engine)); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
93. Lead: land, gate and record MG-757 (Studio theory CLI); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
94. Lead: land, gate and record MG-758 (Autonomous production loop controller); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
95. Lead: land, gate and record MG-759 (Song-to-song key, tempo and seam relations); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
96. Lead: land, gate and record MG-760 (Boundary-aware melody engine); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
97. Lead: land, gate and record MG-761 (Stop rules and anytime-quality curve); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
98. Lead: land, gate and record MG-762 (Decision log and promotion guard); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
99. Lead: land, gate and record MG-763 (Fault locator and failure taxonomy); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
100. Lead: land, gate and record MG-764 (Diversity-preserving candidate selection); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
101. Lead: land, gate and record MG-765 (Album sequencing with relation objectives and exact permutation baseline); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
102. Lead: land, gate and record MG-766 (Boundary-aware transition engine); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
103. Lead: land, gate and record MG-767 (Studio CLI for autonomous runs); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
104. Lead: land, gate and record MG-768 (Autonomous album production loop); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
105. Lead: land, gate and record MG-769 (Evidence build freeze); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
106. Lead: land, gate and record MG-770 (E04 detector calibration run); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
107. Lead: land, gate and record MG-771 (E05 validator error-rate study); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
108. Lead: land, gate and record MG-772 (E01 local determinism census and /fp ablation); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
109. Lead: land, gate and record MG-773 (E08 kill-and-recover over real histories); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
110. Lead: land, gate and record MG-774 (E07 MIDI roundtrip with two comparison methods); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
111. Lead: land, gate and record MG-775 (E06 X4b edit-contract experiment); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
112. Lead: land, gate and record MG-776 (Holdout unseal and verification after the evidence build freeze); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
113. Lead: land, gate and record MG-777 (E14 mocked provider fault grid); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
114. Lead: land, gate and record MG-778 (E13 telemetry and stored-attempt mining); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
115. Lead: land, gate and record MG-779 (E15 canary egress test); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
116. Lead: land, gate and record MG-780 (E09 seed variance); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
117. Lead: land, gate and record MG-781 (E10 composite exploitation probe); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
118. Lead: land, gate and record MG-782 (E11 X7b selection comparison and missingness audit); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
119. Lead: land, gate and record MG-783 (E02 plan ablation suite: brief-level adherence and off-target effects); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
120. Lead: land, gate and record MG-784 (E03 X3b parameter adherence); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
121. Lead: land, gate and record MG-785 (E17 seam baseline); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
122. Lead: land, gate and record MG-786 (Unattended evidence pipeline orchestrator); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
123. Lead: land, gate and record MG-787 (E29 autonomous loop vs one-shot best-of-N at matched compute (with repair-vs-resample and stop-rule secondaries)); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
124. Lead: land, gate and record MG-788 (E31 album coherence: album loop vs shared bible vs independent songs); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
125. Lead: land, gate and record MG-789 (Crash-resumable pipeline journal); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
126. Lead: land, gate and record MG-790 (Pipeline self-check); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
127. Lead: land, gate and record MG-791 (Hashed evidence bundle); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
128. Lead: land, gate and record MG-792 (E32 near-duplicate guard calibration and album duplicate rate); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
129. Lead: land, gate and record MG-793 (E34 injection containment against a scripted worst-case model); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
130. Lead: land, gate and record MG-794 (E35 schema fuzz rejection census); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
131. Lead: land, gate and record MG-795 (Clean-room rebuild check); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
132. Lead: land, gate and record MG-796 (Per-table lineage records (PROV)); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
133. Lead: land, gate and record MG-797 (E36 tool-safety enforcement census); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
134. Lead: land, gate and record MG-798 (E41 metamorphic census of metrics, engines and analyzers); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
135. Lead: land, gate and record MG-799 (E42 brief-paraphrase robustness of the offline parser); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
136. Lead: land, gate and record MG-800 (E43 known-groups and graded sensitivity of metrics to their constructs); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
137. Lead: land, gate and record MG-801 (E44 effective number of metrics on untouched realisations); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
138. Lead: land, gate and record MG-802 (E46 performance scaling census); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
139. Lead: land, gate and record MG-803 (E47 critique counterfactual fault recall); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
140. Lead: land, gate and record MG-804 (E48 unsupported-statement rate and explanation consistency); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
141. Lead: land, gate and record MG-805 (E49 MGL grammar-fuzz census); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
142. Lead: land, gate and record MG-806 (E50 diagnostic information and fix effectiveness in a repair loop); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
143. Lead: land, gate and record MG-807 (Validity results into metric cards and paper tables); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
144. Lead: land, gate and record MG-808 (E51 theory-checker precision, recall and disagreement); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
145. Lead: land, gate and record MG-809 (E52 key-estimation accuracy, agreement and chord-map circularity); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
146. Lead: land, gate and record MG-810 (Project Claude Code skills: experiment-family runbooks); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
147. Lead: land, gate and record MG-811 (E56 descriptive re-analysis of the MG-286 recorded arms); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
148. Lead: land, gate and record MG-812 (E57 descriptive re-measurement: LLM plan vs parser-only route on the tuning prompts); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
149. Lead: land, gate and record MG-813 (E58 recorded-plan re-analysis: recompile drift by cause, constructs, repair funnel and seed variance); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
150. Lead: land, gate and record MG-814 (Desktop-app operator walkthrough); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
151. Lead: land, gate and record MG-815 (E59 trivial-generator controls for the headline metrics, per provider and one import path); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
152. Lead: land, gate and record MG-816 (E60 X4c stale-base refusal on planted edit cases); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
153. Lead: land, gate and record MG-817 (E63 parser-only route on held-out phrasings); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
154. Lead: land, gate and record MG-818 (E64 X6b metric null control and graded perturbations on varied material); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
155. Lead: land, gate and record MG-819 (E65 X2c adherence over the non-default genre presets); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
156. Lead: land, gate and record MG-820 (Paper v2 claim table with Holm computed once per family); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
157. Lead: land, gate and record MG-821 (Paper v2 evidence pack: Results v2 tables); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
158. Lead: land, gate and record MG-822 (E39 specification curve over the final confirmatory primaries); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
159. Lead: land, gate and record MG-823 (reproduce.py: rebuild every reported number on the evidence build); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
160. Lead: land, gate and record MG-824 (Manuscript drift check); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
161. Lead: land, gate and record MG-825 (E26 end-to-end autonomous rerun reproducibility); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
162. Lead: land, gate and record MG-826 (Paper v2 evidence pack assembly); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
163. Lead: land, gate and record MG-827 (Round 6 integration and reconciliation); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
164. Lead: land, gate and record MG-828 (Start-screen connection: explain local detection, cancel restores the offer); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
165. Lead: land, gate and record MG-829 (Locks by track identity, not track name); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
166. Lead: land, gate and record MG-830 (MIDI fidelity: markers, key changes and one export report for every MIDI path); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
167. Lead: land, gate and record MG-831 (MGL: one validation for CLI and MCP, and a sounding PICKUP); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
168. Lead: land, gate and record MG-832 (Provider cancel and timeouts: one cancel stops one request, paid answers are kept); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
169. Lead: land, gate and record MG-833 (Spend safety: limits, cost panel and request journal on every AI path); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
170. Lead: land, gate and record MG-834 (Drafts and provenance: promote merges, approvals name their author, compose rounds run); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
171. Lead: land, gate and record MG-835 (Test-suite honesty and end-user failure-path tests); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
172. Lead: land, gate and record MG-836 (mg_repo_check skeleton, portable helper layer and the first three checks); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
173. Lead: land, gate and record MG-837 (mg_ledger library, validate and the byte-for-byte differential harness); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
174. Lead: land, gate and record MG-838 (mg_ledger record, set, extend, wording and lint); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
175. Lead: land, gate and record MG-839 (mg_ledger evidence, owner-review, baseline and CI evidence); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
176. Lead: land, gate and record MG-840 (mg_ledger bind, premerge, generated files, round bootstrap and the cutover); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
177. Lead: land, gate and record MG-841 (Gate workflow preset, job limits and the gate manifest in CMake); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
178. Lead: land, gate and record MG-842 (Build slots as a CMake script); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
179. Lead: land, gate and record MG-843 (Independent oracles in C++, part 1: metric families and the independence rule); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
180. Lead: land, gate and record MG-844 (Checks batch: UX inventory and capability); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
181. Lead: land, gate and record MG-845 (Checks batch: UX baseline, wireframes and design tokens); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
182. Lead: land, gate and record MG-846 (Checks batch: UX glossary, trust language, task analysis, journeys and task success); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
183. Lead: land, gate and record MG-847 (Checks batch: accessibility review, owner walkthrough and screenshot inventory); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
184. Lead: land, gate and record MG-848 (Checks batch: governance core (architecture, Qt-free core, privacy, threat model)); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
185. Lead: land, gate and record MG-849 (Checks batch: user guides (guide facts, audit facts, audit fields, song and album guide)); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
186. Lead: land, gate and record MG-850 (Checks batch: round 3-5 research and the round 3 guides); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
187. Lead: land, gate and record MG-851 (Checks batch: handoffs and the evaluation protocol); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
188. Lead: land, gate and record MG-852 (Checks batch: performance report checks); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
189. Lead: land, gate and record MG-853 (Checks batch: docs check, MGL grammar, release docs and online-offer docs); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
190. Lead: land, gate and record MG-854 (Checks batch: research register, source register and research review); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
191. Lead: land, gate and record MG-855 (Checks batch: round 4 and 5 doc checks (panel reference, A/B guides, journeys, accessibility gate)); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
192. Lead: land, gate and record MG-856 (Release tools: Qt attribution at install, package check, SBOM and distribution); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
193. Lead: land, gate and record MG-857 (Release tools: offline probe, release readiness and the release regression runner); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
194. Lead: land, gate and record MG-858 (Release tools: gate evidence and the quality gate); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
195. Lead: land, gate and record MG-859 (Goldens, re-pin cause and lab binaries drop); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
196. Lead: land, gate and record MG-860 (MusicXML schema validation with libxml2); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
197. Lead: land, gate and record MG-861 (Independent oracles in C++, part 2: SMF reader, tempo map, visual feed and bundle); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
198. Lead: land, gate and record MG-862 (Checks batch: metric validity table, role toolsets doc and DAW report comparers); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
199. Lead: land, gate and record MG-863 (Independent oracles in C++, part 3: statistics, ranking and small oracles); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
200. Lead: land, gate and record MG-864 (Performance, timing and campaign runners as CMake scripts); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
201. Lead: land, gate and record MG-865 (DAW import runners and owner device checks as CMake scripts); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
202. Lead: land, gate and record MG-866 (Round 6 Python test folders to CTest: claims docs, hardening, holdout seal, fixture manifest, style bands); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
203. Lead: land, gate and record MG-867 (Retire the round 3-5 migration audits and the R1/R2 frozen-history checks); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
204. Lead: land, gate and record MG-868 (Portability guard for the tooling); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
205. Lead: land, gate and record MG-869 (Close: no Python or PowerShell tooling outside the allowed places, docs switched, wrappers removed); ledger state is pending (no spec directory on this revision yet: run the Spec Kit workflow first).
206. Lead: after the last feature is recorded on clean main, run `python -I scripts/final_reconcile.py verify --require-complete`, then `write`, commit the report and run `check`.
207. Owner: MG-092 real-validation sub-gate 'real rendered audio comparison' is pending: Synth renders and descriptors are real computation; cross-engine listening comparison with approved instruments not yet performed
208. Owner: MG-099 real-validation sub-gate 'real audio device smoke' is pending: Real default output smoke: device 'Remote Audio' (remote-session redirection) started and consumed 142404 bytes; audibility not confirmed by a human; local speaker test pending
209. Owner: MG-123 real-validation sub-gate 'clean Windows VM launch' is pending: Clean-PATH launch of the installed package and extracted ZIP passed on the dev host; a run on a clean Windows VM without Qt/VS installed has not been performed (owner action).
210. Owner: MG-127 real-validation sub-gate 'human listening review' is pending: Human listening review not performed.
211. Owner: MG-129 real-validation sub-gate 'real overnight campaign' is pending: Real 8-job campaign (~48 s) interrupted and resumed with measured CPU/GPU (.autonomy/evidence/MG-129/real-campaign/); no overnight run performed.
212. Owner: MG-135 real-validation sub-gate 'clean machine install' is pending: provide real evidence or record not_applicable with a reason
213. Owner: MG-294 real-validation sub-gate 'real speaker and approved instrument validation' is pending: Real FluidSynth renders done (see MG-098 evidence); the local speaker check and listening are human-only and pending (owner listening session).
214. Owner: MG-299 real-validation sub-gate 'clean Windows VM' is pending: owner action: run scripts/owner/hyperv-clean-vm.ps1 as admin (dry run verified)
215. Owner: MG-302 real-validation sub-gate 'native actual GUI screenshot inventory' is pending: provide real evidence or record not_applicable with a reason
216. Owner: MG-314 real-validation sub-gate 'native measured task baseline' is pending: provide real evidence or record not_applicable with a reason
217. Owner: MG-351 real-validation sub-gate 'optional actual hardware power-cut validation; simulated tests separate' is pending: owner action: Stop-VM -TurnOff power-cut test automated in scripts/owner/hyperv-clean-vm.ps1 (guest caches lost; host and drive caches not cut); not run
218. Owner: MG-429 real-validation sub-gate 'native GPU and remote desktop evidence' is pending: RDP timing interrupted by concurrent benchmarks (numbers discarded); NVIDIA OpenGL 4.6 available in RDP, Auto still chooses software; rerun pending a quiet host; owner action: scripts/owner/gpu-console-check.ps1 at the console
219. Owner: MG-431 real-validation sub-gate 'native visual/interaction smoke' is pending: Automated integration gate passed with a native screenshot; the interactive visual check by a person is owner-pending.
220. Owner: MG-521 real-validation sub-gate 'actual MIDI input device' is pending: owner action: install loopMIDI (needs admin for its driver) and run scripts/owner/midi-device-check.ps1 (virtual round trip, then a physical device); probe and script ready
221. Owner: MG-523 real-validation sub-gate 'actual MIDI output device' is pending: owner action: install loopMIDI (needs admin for its driver) and run scripts/owner/midi-device-check.ps1 (virtual round trip, then a physical device); probe and script ready
222. Owner: MG-526 real-validation sub-gate 'actual speaker/DAW validation as available' is pending: Actual offline renderer evidence recorded; REAPER 7.86 DAW import observed 2026-12-01 (see MG-104 reaper-20261201T2020Z); speaker listening and hardware device loss remain owner-pending.
223. Owner: MG-540 real-validation sub-gate 'owner Narrator walkthrough' is pending: automated Axe.Windows scan recorded; Narrator NR1-NR5 and high contrast HC1-HC3 owner-pending (nothing listened to)
224. Owner: MG-541 real-validation sub-gate 'owner accessibility walkthrough' is pending: Axe.Windows CLI 2.4.2 automated scan: default shell 5, classic 35 rule errors, all from Qt's UIA bridge (TabItem exposes Invoke; hidden-header table corner cell has an empty rectangle); keyboard-only pass, Narrator and FastPass tab stops stay owner-pending
225. Owner: MG-567 real-validation sub-gate 'clean machine transfer if available' is pending: provide real evidence or record not_applicable with a reason
226. Owner: MG-569 real-validation sub-gate 'owner feedback/listening, optional' is pending: provide real evidence or record not_applicable with a reason
227. Owner: MG-571 real-validation sub-gate 'owner release approvals and real validation' is pending: provide real evidence or record not_applicable with a reason
228. Owner: MG-579 real-validation sub-gate 'clean Windows VM and distribution rights' is pending: provide real evidence or record not_applicable with a reason
229. Owner: MG-608 real-validation sub-gate 'owner Narrator checks' is pending: provide real evidence or record not_applicable with a reason
230. Owner: MG-609 real-validation sub-gate 'owner visual review of native screenshots' is pending: provide real evidence or record not_applicable with a reason
231. Owner: Round 4 owner check NR-R4 (Narrator over the Round 4 surfaces) is owner-pending; procedure: docs/lab/engineering/rounds/round4/accessibility-gate.md; tracked by MG-608 real-validation sub-gate(s).
232. Owner: Round 4 owner check HC-R4 (High-contrast walk-through of the Round 4 surfaces) is owner-pending; procedure: docs/lab/engineering/rounds/round4/accessibility-gate.md; tracked by MG-608 real-validation sub-gate(s).
233. Owner: Round 4 owner check AX-R4 (Axe.Windows or FastPass scan of the Round 4 dialogs (owner-installed tool)) is owner-pending; procedure: docs/lab/engineering/rounds/round4/accessibility-gate.md; tracked by MG-608 real-validation sub-gate(s).
234. Owner: Round 4 owner check SCREENSHOT-REVIEW (Owner visual review of the native screenshots) is owner-pending; procedure: docs/lab/engineering/rounds/round4/handoff.md; tracked by MG-609 real-validation sub-gate(s).
235. Owner: Round 4 owner check LISTENING (Owner listening with approved instruments and speakers) is owner-pending; procedure: docs/lab/owner/owner-validation.md; tracked by MG-092, MG-127, MG-294 real-validation sub-gate(s).
236. Owner: Round 4 owner check MIDI-DEVICE (Actual MIDI input and output device (loopMIDI, then a physical device)) is owner-pending; procedure: scripts/owner/midi-device-check.ps1; tracked by MG-521, MG-523 real-validation sub-gate(s).
237. Owner: Round 4 owner check GPU-CONSOLE (GPU check at the physical console on a quiet host) is owner-pending; procedure: scripts/owner/gpu-console-check.ps1; tracked by MG-429 real-validation sub-gate(s).
238. Owner: Round 4 owner check CLEAN-VM (Clean Windows VM install and launch) is owner-pending; procedure: scripts/owner/hyperv-clean-vm.ps1; tracked by MG-123, MG-299, MG-579 real-validation sub-gate(s).
239. Owner: Round 4 owner check POWER-CUT (Power-cut recovery (virtual power cut; physical optional)) is owner-pending; procedure: scripts/owner/hyperv-clean-vm.ps1; tracked by MG-351 real-validation sub-gate(s).
240. Owner: Round 4 owner check ABLETON-IMPORT (Ableton Live manual import of the production exports (no ledger sub-gate; MG-295 note)) is owner-pending; procedure: docs/production/daw-import-checklist.md; tracked by no ledger sub-gate (record evidence before it can count).
241. Owner: Round 5 owner check BLIND-LISTENING-R5 (Owner blind A/B listening of the Round 5 songs with the preference loop) is owner-pending; procedure: docs/lab/owner/listening-loop.md; tracked by no ledger sub-gate (record evidence before it can count).
242. Owner: Round 5 owner check PROMPT-AB-R5 (Real prompt A/Bs of the prompt kit and the songwriter guide under an owner cap (no benefit claimed before the result)) is owner-pending; procedure: specs/625-mg-625-prompt-kit-in-the-product/contracts/ab-protocol.md; tracked by no ledger sub-gate (record evidence before it can count).
243. Owner: none for MG-010 (Withdrawn by owner decision. It stays blocked.)
244. Owner: MG-135 release candidate stays blocked (Release candidate ZIP (MidiGenesis-0.1.0-win64.zip) builds and passes install/launch checks on the dev host with Qt and toolchain removed from PATH, but acceptance requires an install on a clean native Windows machine, and tagging/publishing needs owner authorization. Distribution is also on license hold (LGPL source-offer mechanism, VC++ redistribution confirmation)). Decide whether and when to authorize a release; until then nothing is tagged or published.
245. Owner: no tag, release or publication will be made by automation; authorize any release separately and explicitly.
