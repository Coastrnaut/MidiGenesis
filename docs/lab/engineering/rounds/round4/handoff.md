# Round 4 handoff and next steps (MG-610)

Written 2026-12-02 and updated 2026-12-03 at the end of the Round 4 campaign (AI-first studio, MG-582..MG-610 plus the owner amendment
MG-611). The Round 3 handoff stays the record of Round 3: [docs/lab/engineering/rounds/round3/handoff.md](../round3/handoff.md). The open-work
and owner-action lists below are checked against the live ledger by `mg_repo_check handoff` (CTest
`governance.handoff`, rules H10..H12): a Round 4 record that is not passed but missing here fails the check, and items
that pass after this was written are reported as information. Current numbers always come from the ledger and the
generated reports ([final reconciliation](../../release/final-reconciliation.md),
[release readiness](../../../../../tests/resources/generated/engineering/release/release-readiness.md)), not from this page.

## Status

- **MidiGenesis is a research preview.** Version 0.1.0, native Windows x64. Written on source revision `1026d9ed` (main after the MG-607 and MG-609
  records, the stale dock tab strip fix, the CI fixes, the build speedups and the test consolidation, 2026-12-03).
- **Release: HOLD.** Owner decision OD-4 (2026-11-30, reaffirmed 2026-12-01): no tag, no release, no publication.
- Ledger: 611 records. Every Round 4 record passes once MG-610 is recorded from the gate run on this revision; MG-607
  (real connect and AI song runs) and MG-609 (native screenshot re-capture) pass. 2 blocked owner holds (MG-010
  withdrawn, MG-135 release candidate). Real-validation sub-gates that need the owner stay pending (see Owner actions).
- Final reconciliation (MG-580, Round 4 summary added by MG-610) and release readiness (MG-571, Round 4 area added by
  MG-610) are regenerated after the MG-610 record; read them for the current verdicts. The engineering release verdict
  stays no-go (Round 3 performance misses and the hosted CI verdict).
- **Round 5 is on hold** until the owner says to begin (owner, 2026-12-02). The research and build proposals below are
  backlog only.

## What changed in Round 4

- AI-first start (MG-585, MG-586): the studio opens on a start screen that offers AI composition first, with a visible
  offline path; nothing connects before the person accepts; the offline fallback is always announced (MG-590).
- One-step Claude connect (MG-587, MG-588, MG-591): pasting an API key connects; the newest available Opus model and the
  provider parameters are derived automatically; keys stay in Windows credential storage and can be replaced or removed.
- Local model detection (MG-589): a running LM Studio model on loopback is detected and offered; no remote fallback.
- AI song flow (MG-592..MG-595): an AI song creation flow from the start screen, LLM planning in song sessions,
  contextual AI actions and an AI activity view.
- Workspace (MG-596..MG-602): Studio pages plus a Panels tab anchoring every panel (one-step switching), a command
  palette over every inventory command, panel help and empty states, the Review hub, one Settings window, and simple
  and professional levels.
- Learning (MG-603..MG-605): a first-run guided tour, the AI-first user guide and a generated panel reference
  ([panel reference](../../../../../tests/resources/generated/engineering/rounds/round4/panel-reference.md)).
- Validation (MG-606, MG-608): scripted Round 4 journeys ([scripted journeys](../../../../../tests/resources/generated/engineering/rounds/round4/scripted-journeys.md)) and the Round 4
  accessibility gate ([accessibility gate](accessibility-gate.md)); owner Narrator, high-contrast and Axe.Windows checks
  stay pending.
- Defect fixes found by the end-of-round checks (2026-12-03): the AI song flow shares its provider calls fairly between
  roles with a 32-call budget (the first roles no longer spend it all); retired main-window dock tab strips no longer
  float over the Studio pages (seen in the first native capture, gone in the second); the Hyper-V clean-VM dry run no
  longer needs a PowerShell module that cannot load on the CI runner; a tempo or metre written only in the brief's prose ("at 84 BPM in 6/8") now reaches the plan and the offline composer instead of the 120 BPM 4/4 default (EP-25, found by the research pilot).
- Build and test speed (owner, 2026-12-03): 732 test programs consolidated into three runners (`mg_core_tests`,
  `mg_qt_tests`, `mg_studio_tests`; run one program as `<runner> <program> [args]`), CMake regeneration suppressed in
  the presets (re-run `cmake --preset` after changing CMake files), warm agent build slots (`scripts/agent_slot.ps1`),
  parallel governance unittest workers and a lean Debug link for test programs.
- Role tool sets (MG-611, owner amendment 2026-12-02): the 20 role profiles are grouped by kind and each provider role
  gets an admissible set of at most 20 strict tools (generation roles propose-form generation tools, analysis roles
  evaluation tools, every role a draft check); tool-capable providers run role tasks through the durable tool loop with
  tools on by default and a switch in the Roles panel ([role tool sets](../../../../../tests/resources/generated/engineering/rounds/round4/role-toolsets.md)).

## Resume

From the repository root in PowerShell (no personal paths needed):

```powershell
git switch main
git pull --ff-only origin main
python scripts/ledger.py validate
python scripts/ledger.py summary
mg_repo_check release-readiness verify
mg_repo_check handoff
gh run list --branch main --limit 5
```

Then start Claude Code in the repository and paste the one-shot prompt below. The newest checkpoint is
[2026-12-03-01](../../../../../.autonomy/checkpoints/2026-12-03-01.md).

## One-shot prompt for the next session

```text
You are the lead agent for MidiGenesis (native Windows x64, C++20, MSVC, CMake presets, Qt 6 Widgets). Read CLAUDE.md,
.specify/memory/constitution.md, .autonomy/ledger.json (current, next_action, every feature not in state pass), the
newest checkpoint under .autonomy/checkpoints/, docs/lab/engineering/rounds/round4/handoff.md, docs/lab/engineering/rounds/round4/round4-plan.md,
tests/resources/generated/engineering/release/release-readiness.md and docs/lab/engineering/release/final-reconciliation.md. Round 4 (MG-582..MG-610 plus MG-611) is the
active scope. Do not re-append ledger entries or rewrite historical records.

1. Round 4 is complete apart from owner-only checks. Run the resume commands; if any Round 4 record is not pass,
   fix it, run ONE gate on clean main with scripts/run-gates.ps1 -Steps
   "configure,build-debug,build-release,test-release,core-configure,core-build,core-test", and record from that
   manifest.
2. Do not start Round 5 until the owner says to begin. Then plan it from the "Future backlog" below
   (docs/lab/engineering-plan.md EP-1..EP-26 and the build proposals).
3. Keep CI green: inspect gh run list --branch main; fix hosted failures in scoped commits.
4. Then work the "Future backlog" in priority order.

Rules that stay in force: offline by default, no provider call without the owner's approval and within the approved
cap, no tag, release or publication (owner decision OD-4: hold), owner-only real validation stays owner-pending until
the owner records evidence, no fabricated listening, device, VM or human results, commit per feature, push after every
merge and record commit, never force-push.
```

## Open work

Every Round 4 ledger record that is not pass at writing time.

| ID | Name | State | Next step |
|---|---|---|---|
| MG-610 | Round 4 integration and reconciliation | pass (2026-12-03) | recorded from gate 20261203T033829Z; final reconciliation complete; kept here as the last Round 4 record closed |

The owner holds MG-010 (withdrawn) and MG-135 (release candidate, OD-4) stay blocked; see the Round 3 handoff.
Two hosted-CI-only test failures are open: `test_local_detect` and `test_real_validation_connect` pass locally and
fail on the hosted runner (Qt 6.8.3); the CI workflow now prints their QTest log on failure so the failing check can be
named and fixed.

## Owner actions

Real-validation sub-gates of the Round 4 records and the owner hands-on checks listed by the final reconciliation's
Round 4 summary (`ROUND4_OWNER_CHECKS` in `scripts/final_reconcile.py`). Nothing here has been performed by automation.
The earlier owner sub-gates (MG-092 .. MG-579) remain listed in the Round 3 handoff.

| ID or check | Sub-gate or check | Owner action |
|---|---|---|
| MG-608 | owner Narrator checks | NR-R4, HC-R4 and AX-R4 below |
| MG-609 | owner visual review of native screenshots | look at `.autonomy/evidence/MG-609/native-20261203T030258Z` (after the dock tab strip fix; the first capture `native-20261203T012311Z` shows the defect) and record the review |
| NR-R4 | Narrator over the Round 4 surfaces (MG-608) | protocol in `docs/lab/engineering/rounds/round4/accessibility-gate.md` |
| HC-R4 | High-contrast walk-through (MG-608) | studio High contrast theme and a Windows contrast theme |
| AX-R4 | Axe.Windows or FastPass scan (MG-608) | the owner installs the tool; nothing downloads automatically |
| SCREENSHOT-REVIEW | Visual review of the native screenshots (MG-609) | same as MG-609 |
| LISTENING | Listening with approved instruments and speakers (MG-092, MG-127, MG-294) | owner listening session |
| MIDI-DEVICE | Actual MIDI input and output device (MG-521, MG-523) | install loopMIDI, run `cmake -P cmake/owner/midi_device_check.cmake` |
| GPU-CONSOLE | GPU at the physical console (MG-429) | run `cmake -P cmake/owner/gpu_console_check.cmake` on a quiet host |
| CLEAN-VM | Clean Windows VM (MG-123, MG-299, MG-579) | run `docs/lab/engineering/owner-tools/hyperv-clean-vm.ps1` as administrator (try `-DryRun` first) |
| POWER-CUT | Power-cut recovery (MG-351) | power-cycle step of `docs/lab/engineering/owner-tools/hyperv-clean-vm.ps1` |
| ABLETON-IMPORT | Ableton Live manual import (no ledger sub-gate; MG-295 note) | import the production exports per `docs/production/daw-import-checklist.md` and record what was observed |
| OD-4 | publication hold | lift only by explicit authorization; nothing is tagged or published until then |

## Real-run results

Real provider runs approved by the owner (chat, 2026-12-01 to 2026-12-03) and recorded as real evidence; measured only,
no musical-quality claim. The spend ledger `.autonomy/evidence/real-runs-20261201/spend.md` (source data
`.autonomy/evidence/real-runs-20261201/spend.jsonl`) is authoritative; the numbers below are a snapshot taken
2026-12-03 after the MG-607 runs.

- MG-375 full 140-window plan-only vs tool-use comparison (`.autonomy/evidence/MG-375/README.md`): Claude Opus 5.5 at
  effort low made 0 tool calls (14.768592 USD); at effort medium with 10 curated read/analyze tools and the draft-check
  instruction it made 520 tool calls with all 140 windows merged in both variants (32.479964 USD); local Qwen
  (qwen/qwen3.8-27b in LM Studio, 66048-token context) made 391 tool calls, plus an 8192-token-context plan-only record.
- MG-286 real-model arms: Claude direct, tools and A4 over a 30-prompt matched subset (334 requests, 13.016352 USD) and
  Qwen local-llm and local-llm-tools (398 requests); exploratory subset, no quality claim.
- MG-607 (2026-12-02/03, `.autonomy/evidence/MG-607/real-claude-aisong/README.md` and its sibling folders): LM Studio detection found Qwen3.8 27B and excluded the
  embedding model; the Claude paste-key connect selected `claude-opus-5-5` of 14 models (1 models request, no charge).
  The AI song run with local Qwen planned, ran 9 role calls, applied 2 proposals and committed 30 bars, with no tool
  calls (no charge; a first attempt hit a harness output limit and is kept as evidence). The AI song run with Claude
  planned, ran 22 role calls with 35 tool calls, applied 1 proposal and committed 20 bars (0.529952 USD).
- Cumulative Claude spend: about 62.24 USD against the 71.711733 USD hard cap set for MG-607. Every send reserved its
  worst case before dispatch. Further Claude spend (for example research pilots) needs its own owner approval.

## Known limitations

| Topic | Limitation | Evidence |
|---|---|---|
| Real-provider runs | The per-role tool sets (MG-611) are exercised by one real Claude run (35 tool calls) and one Qwen run (no tool calls); no quality benefit is claimed. The AI song flow runs only the coordinator's six roles. | `.autonomy/evidence/MG-607/real-claude-aisong/README.md` `docs/lab/engineering-plan.md` |
| Tool loop resume | An interrupted tool loop is resumable by the person (Resume interrupted run); single requests outside a tool loop are sent again on resume. | `docs/lab/engineering/rounds/round2/owner-review.md` |
| Accessibility | Narrator, high-contrast and Axe.Windows checks of the Round 4 surfaces are owner-pending; contrast on the custom-drawn Edit and Arrange pages and stylesheet-only colours is not measured. | `docs/lab/engineering/rounds/round4/accessibility-gate.md` |
| Screenshots | Native screenshots were re-captured (MG-609); their visual review is owner-only. | `.autonomy/evidence/MG-609/native-20261203T030258Z/README.md` |
| Hosted CI | `test_local_detect` and `test_real_validation_connect` fail only on the hosted runner (Qt 6.8.3); cause not yet named. | `.github/workflows/windows-ci.yml` |
| Performance and CI | Round 3 performance misses and the hosted CI verdict keep the engineering verdict no-go. | `tests/resources/generated/engineering/release/release-readiness.md` |
| Owner validation | Clean VM, devices, GPU console, speakers, Narrator and listening are owner-only and not performed; automation is not user research. | `docs/lab/owner/owner-validation.md` |

## Future backlog

In priority order; each item names its source. Nothing here starts before the owner begins Round 5.

1. Fix the two hosted-CI-only test failures (`test_local_detect`, `test_real_validation_connect`) once the new CI step names the failing check (`.github/workflows/windows-ci.yml`).
2. Owner checks in "Owner actions" (MG-609 review, NR-R4, HC-R4, AX-R4, MG-521, MG-523, MG-429, MG-123, MG-351), then the release decision (MG-135, OD-4).
3. Research engineering plan `docs/lab/engineering-plan.md` (proposals EP-1..EP-26, no MG IDs yet). P0 items: EP-1 run the melody, bass, rhythm, orchestrator and form roles in the AI song flow; EP-2 harmony-aware themes; EP-3 the theme-recurrence metric reads 0 for MGL songs; EP-5 anti-gaming guards for search and ranking; EP-6 degenerate corpus leads; EP-7 MCP compile, refine and export gaps. Also EP-20 melody metrics over every lead, EP-21 gate ranges from REGISTER/PROGRAM, EP-22 chord-aware lead engines, EP-23 product prompts vs the prompt kit, EP-24 plan lint, EP-26 keep refused plan text (EP-25, the brief tempo and metre from the prose, was fixed in Round 4 on 2026-12-03 at the owner's request).
4. Song and album production strategy `docs/lab/production-strategy.md` (Claude for the high-leverage stages, Qwen for volume, the owner listens blind); needs its own owner spend cap.
5. Build proposals not yet taken: a compiler cache (sccache) and further project-count reduction (each test program is still its own OBJECT library); compare the Release ctest time of the consolidated runners with the earlier 500 s baseline (`tests/CMakeLists.txt`).
6. Carry over the Round 3 backlog items still open in `docs/lab/engineering/rounds/round3/handoff.md` (performance, packaging, CI Qt version).
