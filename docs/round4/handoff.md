# Round 4 handoff and next steps (MG-610)

Written 2026-12-02 near the end of the Round 4 campaign (AI-first studio, MG-582..MG-610 plus the owner amendment
MG-611). The Round 3 handoff stays the record of Round 3: [docs/round3/handoff.md](../round3/handoff.md). The open-work
and owner-action lists below are checked against the live ledger by `python -I scripts/handoff_check.py` (CTest
`governance.handoff`, rules H10..H12): a Round 4 record that is not passed but missing here fails the check, and items
that pass after this was written are reported as information. Current numbers always come from the ledger and the
generated reports ([final reconciliation](../release/final-reconciliation.md),
[release readiness](../release/release-readiness.md)), not from this page.

## Status

- **MidiGenesis is a research preview.** Version 0.1.0, native Windows x64. Written on source revision `0afab423`
  (main after the MG-606/MG-608/MG-611 record and the compare_dock CI fix).
- **Release: HOLD.** Owner decision OD-4 (2026-11-30, reaffirmed 2026-12-01): no tag, no release, no publication.
- Ledger at writing time: 611 records; 606 pass, 3 pending (MG-607 real provider connect check, MG-609 native screenshot
  re-capture, MG-610 this integration and reconciliation), 2 blocked owner holds (MG-010 withdrawn, MG-135 release
  candidate). Round 4: 27 of 30 pass.
- Final reconciliation (MG-580, Round 4 summary added by MG-610): **incomplete** with 0 integrity errors while MG-607,
  MG-609 and MG-610 are pending; it reports complete once they pass (owner holds excepted).
- Release readiness (MG-571, Round 4 area added by MG-610): engineering verdict **no-go** (performance misses and the CI
  verdict recorded in Round 3), Round 4 area pending, licensing on hold.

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
  ([panel reference](panel-reference.md)).
- Validation (MG-606, MG-608): scripted Round 4 journeys ([scripted journeys](scripted-journeys.md)) and the Round 4
  accessibility gate ([accessibility gate](accessibility-gate.md)); owner Narrator, high-contrast and Axe.Windows checks
  stay pending.
- Role tool sets (MG-611, owner amendment 2026-12-02): the 20 role profiles are grouped by kind and each provider role
  gets an admissible set of at most 20 strict tools (generation roles propose-form generation tools, analysis roles
  evaluation tools, every role a draft check); tool-capable providers run role tasks through the durable tool loop with
  tools on by default and a switch in the Roles panel ([role tool sets](role-toolsets.md)).

## Resume

From the repository root in PowerShell (no personal paths needed):

```powershell
git switch main
git pull --ff-only origin main
python scripts/ledger.py validate
python scripts/ledger.py summary
python -I scripts/final_reconcile.py verify
python -I scripts/release_readiness.py verify
python -I scripts/handoff_check.py
gh run list --branch main --limit 5
```

Then start Claude Code in the repository and paste the one-shot prompt below. The newest checkpoint is
[2026-12-02-02](../../.autonomy/checkpoints/2026-12-02-02.md).

## One-shot prompt for the next session

```text
You are the lead agent for MidiGenesis (native Windows x64, C++20, MSVC, CMake presets, Qt 6 Widgets). Read CLAUDE.md,
.specify/memory/constitution.md, .autonomy/ledger.json (current, next_action, every feature not in state pass), the
newest checkpoint under .autonomy/checkpoints/, docs/round4/handoff.md, docs/round4/round4-plan.md,
docs/release/release-readiness.md and docs/release/final-reconciliation.md. Round 4 (MG-582..MG-610 plus MG-611) is the
active scope. Do not re-append ledger entries or rewrite historical records.

1. Finish the open Round 4 records in docs/round4/handoff.md "Open work": merge the MG-607 and MG-609 branches, run ONE
   gate on clean main with scripts/run-gates.ps1 -Steps
   "configure,build-debug,build-release,test-release,core-configure,core-build,core-test", record each ID from that
   manifest, regenerate python -I scripts/feature_evidence.py and python scripts/ledger.py owner-review --write, push.
2. Record MG-610 from the same or the next gate, then python -I scripts/release_readiness.py write,
   python -I scripts/final_reconcile.py verify --require-complete, write, commit, check; update this handoff and add a
   checkpoint.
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
| MG-607 | Real provider connect check | pending | being built in another agent session; merge, gate and record (real Claude and local Qwen connect run within the owner spend cap) |
| MG-609 | Native screenshot re-capture | pending | being built in another agent session; merge, gate and record; the visual review stays owner-pending |
| MG-610 | Round 4 integration and reconciliation | pending | this branch (tools, handoff, checkpoint); record after MG-607 and MG-609, then regenerate the reports |

The owner holds MG-010 (withdrawn) and MG-135 (release candidate, OD-4) stay blocked; see the Round 3 handoff.

## Owner actions

Real-validation sub-gates of the Round 4 records and the owner hands-on checks listed by the final reconciliation's
Round 4 summary (`ROUND4_OWNER_CHECKS` in `scripts/final_reconcile.py`). Nothing here has been performed by automation.
The earlier owner sub-gates (MG-092 .. MG-579) remain listed in the Round 3 handoff.

| ID or check | Sub-gate or check | Owner action |
|---|---|---|
| MG-607 | approved real Claude and local Qwen connect run within the owner spend cap | approve and observe the run (paste-key connect, LM Studio detection) within the cap |
| MG-608 | owner Narrator checks | NR-R4, HC-R4 and AX-R4 below |
| MG-609 | owner visual review of native screenshots | look at the re-captured native screenshots and record the review |
| NR-R4 | Narrator over the Round 4 surfaces (MG-608) | protocol in `docs/round4/accessibility-gate.md` |
| HC-R4 | High-contrast walk-through (MG-608) | studio High contrast theme and a Windows contrast theme |
| AX-R4 | Axe.Windows or FastPass scan (MG-608) | the owner installs the tool; nothing downloads automatically |
| SCREENSHOT-REVIEW | Visual review of the native screenshots (MG-609) | same as MG-609 |
| LISTENING | Listening with approved instruments and speakers (MG-092, MG-127, MG-294) | owner listening session |
| MIDI-DEVICE | Actual MIDI input and output device (MG-521, MG-523) | install loopMIDI, run `scripts/owner/midi-device-check.ps1` |
| GPU-CONSOLE | GPU at the physical console (MG-429) | run `scripts/owner/gpu-console-check.ps1` on a quiet host |
| CLEAN-VM | Clean Windows VM (MG-123, MG-299, MG-579) | run `scripts/owner/hyperv-clean-vm.ps1` as administrator (try `-DryRun` first) |
| POWER-CUT | Power-cut recovery (MG-351) | power-cycle step of `scripts/owner/hyperv-clean-vm.ps1` |
| ABLETON-IMPORT | Ableton Live manual import (no ledger sub-gate; MG-295 note) | import the production exports per `docs/production/daw-import-checklist.md` and record what was observed |
| OD-4 | publication hold | lift only by explicit authorization; nothing is tagged or published until then |

## Real-run results

Real provider runs approved by the owner (chat, 2026-12-01 and 2026-12-02) and recorded as real evidence; measured only,
no musical-quality claim. The spend ledger `.autonomy/evidence/real-runs-20261201/spend.md` (source data
`.autonomy/evidence/real-runs-20261201/spend.jsonl`) is authoritative; the numbers below are a snapshot taken
2026-12-02 before the MG-607 connect run.

- MG-375 full 140-window plan-only vs tool-use comparison (`.autonomy/evidence/MG-375/README.md`): Claude Opus 5.5 at
  effort low made 0 tool calls (14.768592 USD); at effort medium with 10 curated read/analyze tools and the draft-check
  instruction it made 520 tool calls with all 140 windows merged in both variants (32.479964 USD); local Qwen
  (qwen/qwen3.8-27b in LM Studio, 66048-token context) made 391 tool calls, plus an 8192-token-context plan-only record.
- MG-286 real-model arms: Claude direct, tools and A4 over a 30-prompt matched subset (334 requests, 13.016352 USD) and
  Qwen local-llm and local-llm-tools (398 requests); exploratory subset, no quality claim.
- Cumulative Claude spend 2026-12-01/02: 61.711733 USD of the 79.231769 USD total cap then in force (remaining
  17.520036 USD). Every send reserved its worst case before dispatch; one request killed in flight was charged at its
  worst case.

## Known limitations

| Topic | Limitation | Evidence |
|---|---|---|
| Real-provider runs | The per-role tool sets (MG-611) are tested with mocks only; their real-model benefit is not measured (planned with MG-607). | `docs/round4/role-toolsets.md` `docs/round2-owner-review.md` |
| Tool loop resume | An interrupted durable tool loop is recorded but not resumed automatically. | `docs/round2-owner-review.md` |
| Accessibility | Narrator, high-contrast and Axe.Windows checks of the Round 4 surfaces are owner-pending; contrast on the custom-drawn Edit and Arrange pages and stylesheet-only colours is not measured. | `docs/round4/accessibility-gate.md` |
| Screenshots | Native screenshots are being re-captured (MG-609); their visual review is owner-only. | `docs/round4/scripted-journeys.md` |
| Review hub | The hub's last-section preference is not stored when the shell builds the hub (follow-up). | `docs/round2-owner-review.md` |
| Performance and CI | Round 3 performance misses and the hosted CI verdict keep the engineering verdict no-go. | `docs/release/release-readiness.md` |
| Owner validation | Clean VM, devices, GPU console, speakers, Narrator and listening are owner-only and not performed; automation is not user research. | `docs/guides/owner-validation.md` |

## Future backlog

In priority order; each item names its source.

1. Merge, gate and record MG-607 and MG-609, then record MG-610 and regenerate `docs/release/final-reconciliation.md` (it must say complete).
2. Measure the per-role tool sets with a real provider within an approved cap (MG-611, MG-607) and record it as real evidence.
3. Resume interrupted durable tool loops on reopen with explicit consent (MG-611 limitation; never an automatic resend).
4. Store the Review hub's last section once the shell exists (MG-600 follow-up).
5. Owner checks in "Owner actions" (NR-R4, HC-R4, AX-R4, MG-609 review, MG-521, MG-523, MG-429, MG-123, MG-351), then the release decision (MG-135, OD-4).
6. Carry over the Round 3 backlog items still open in `docs/round3/handoff.md` (performance, packaging, CI Qt version).
