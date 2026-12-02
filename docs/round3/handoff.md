# Round 3 handoff and next steps (MG-581)

Written 2026-12-01 at the end of the Round 3 campaign (Studio 2.0, MG-302..MG-581). The open-work and owner-action
lists below are checked against the live ledger by `python -I scripts/handoff_check.py` (CTest `governance.handoff`):
an item that is not passed in the ledger but missing here fails the check, and items that pass after this was written
are reported as information. Current numbers always come from the ledger and the generated reports, not from this page.

## Status

- **MidiGenesis is a research preview.** Version 0.1.0, native Windows x64. Written on source revision `6709f185`
  (branch of the MG-571..MG-581 closing agent, merged with main at that point).
- **Release: HOLD.** Owner decision OD-4 (2026-11-30, reaffirmed 2026-12-01): no tag, no release, no publication. See
  [release and packaging](../release/packaging.md) and the [release readiness report](../release/release-readiness.md).
- Ledger at writing time: 581 features; 540 pass, 39 pending, 2 blocked (owner holds). Round 3: 241 of 280 pass. The
  remaining Round 3 features are merged or being merged and wait for their gate record (see Open work).
- Release readiness (MG-571) at writing time: engineering verdict **no-go** (performance targets missed, hosted CI
  refused, several areas pending their gate records); licensing area on hold (OD-3 open, MG-135 held).
- Final reconciliation (MG-580): **incomplete** with 0 integrity errors (39 open features), as expected until the last
  gate; the lead runs `final_reconcile.py write` after it ([scope and procedure](../release/final-reconciliation-scope.md)).
- Owner decisions reflected: real provider runs approved up to a 30 USD cap (lead, 2026-12-01; recorded spend 1.45 USD
  in the MG-375 note); REAPER installed and its import observed (MG-104, MG-295); Qwen (`qwen/qwen3.8-27b` in LM Studio)
  named as the tested local model (OD-5); no human-participant study (human-only gates owner-pending or not
  applicable, never simulated); OD-1 written source offer through a GitHub repository issue; OD-2 VC++ runtime verified,
  then shipped; OD-3 open; OD-4 hold.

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
[2026-12-01-01](../../.autonomy/checkpoints/2026-12-01-01.md).

## One-shot prompt for the next session

```text
You are the lead agent for MidiGenesis (native Windows x64, C++20, MSVC, CMake presets, Qt 6 Widgets). Read CLAUDE.md,
.specify/memory/constitution.md, .autonomy/ledger.json (current, next_action, every feature not in state pass), the
newest checkpoint under .autonomy/checkpoints/, docs/round3/handoff.md, docs/release/release-readiness.md and
docs/release/final-reconciliation-scope.md. Round 3 (MG-302..MG-581) is the active scope. Do not re-append ledger entries
or rewrite historical records.

1. Finish the open Round 3 features listed in docs/round3/handoff.md "Open work": merge any finished agent branches,
   run ONE full gate per batch on clean main with scripts/run-gates.ps1 -Steps
   "configure,build-debug,build-release,test-release,core-configure,core-build,core-test", record each ID from the gate
   manifest, regenerate python -I scripts/feature_evidence.py and python scripts/ledger.py owner-review --write, push.
   Features without a spec directory (MG-552..MG-557) need the full eight-skill Spec Kit workflow first.
2. Keep CI green: inspect gh run list --branch main; fix the hosted failures in scoped commits.
3. After the last gate: python -I scripts/release_readiness.py write, python -I scripts/final_reconcile.py verify, then
   write, commit, check; update docs/round3/handoff.md and add a new checkpoint.
4. Then work the "Future backlog" in priority order.

Rules that stay in force: offline by default, no provider call without the owner's approval and within the approved
cap, no tag, release or publication (owner decision OD-4: hold), owner-only real validation stays owner-pending until
the owner records evidence, no fabricated listening, device, VM or human results, commit per feature, push after every
merge and record commit, never force-push.
```

## Open work

Every ledger feature that is not pass at writing time. "Merged" means its branch and evidence are on main and it waits
for the lead's gate record.

| ID | Name | State | Next step |
|---|---|---|---|
| MG-010 | Withdrawn feature | blocked | hold: withdrawn by owner decision; stays blocked |
| MG-135 | Release candidate | blocked | hold: owner decision OD-4; needs a clean-machine install and the owner's release authorization |
| MG-477 | Agent filters | pending | merged; gate and record |
| MG-478 | Task queue controls | pending | merged; gate and record |
| MG-479 | Per-role configuration | pending | merged; gate and record |
| MG-480 | Reviewer dashboard | pending | merged; gate and record |
| MG-481 | Visualization integration | pending | merged; gate and record |
| MG-507 | Candidate branch promotion | pending | merged; gate and record |
| MG-508 | Selective acceptance | pending | merged; gate and record |
| MG-509 | Reject and retain | pending | merged; gate and record |
| MG-510 | Candidate export | pending | merged; gate and record |
| MG-511 | Comparison journey | pending | merged; gate and record (journey divergences recorded in `docs/round3/comparison-journey.md`) |
| MG-552 | Task success harness | pending | being merged by the lead (no spec directory on this revision) |
| MG-553 | New user workflow | pending | being merged by the lead |
| MG-554 | Professional workflow | pending | being merged by the lead |
| MG-555 | Guided workflow | pending | being merged by the lead |
| MG-556 | Collaborative workflow | pending | being merged by the lead |
| MG-557 | Autonomous workflow | pending | being merged by the lead |
| MG-558 | Crash before dispatch | pending | merged; gate and record |
| MG-559 | Crash after dispatch | pending | merged; gate and record |
| MG-560 | Crash after candidate commit | pending | merged; gate and record |
| MG-561 | Crash during approval | pending | merged; gate and record |
| MG-562 | Crash during manual edit | pending | merged; gate and record |
| MG-563 | Disk full and access failure | pending | merged; gate and record |
| MG-564 | Corruption recovery | pending | merged; gate and record |
| MG-565 | Concurrent edit race | pending | merged; gate and record |
| MG-566 | Provider consent and privacy race | pending | merged; gate and record |
| MG-567 | Archive portability test | pending | merged; gate and record |
| MG-568 | Accessibility usability test | pending | merged; gate and record (open findings KJ-F1..F7) |
| MG-569 | Owner walkthrough protocol | pending | merged; gate and record |
| MG-570 | Regression and CI | pending | merged; gate and record |
| MG-571 | Release readiness gate | pending | this closing branch; gate and record |
| MG-572 | Workspace format guide | pending | merged; gate and record |
| MG-573 | User quickstart | pending | merged; gate and record |
| MG-574 | Professional guide | pending | merged; gate and record |
| MG-575 | AI composer guide | pending | merged; gate and record |
| MG-576 | Privacy and security guide | pending | merged; gate and record |
| MG-577 | Developer architecture guide | pending | merged; gate and record |
| MG-579 | Release and packaging docs | pending | this closing branch; gate and record |
| MG-580 | Final reconciliation | pending | this closing branch; gate and record, then `final_reconcile.py write` |
| MG-581 | Handoff and next steps | pending | this closing branch; gate and record |

## Owner actions

Real-validation sub-gates that only the owner can close (pending at writing time), plus the open owner decisions.
Nothing here has been performed by automation.

| ID | Sub-gate | Owner action |
|---|---|---|
| MG-092 | real rendered audio comparison | cross-engine listening with approved instruments |
| MG-099 | real audio device smoke | local speaker test (the remote-session smoke is not audibility) |
| MG-123 | clean Windows VM launch | run `scripts/owner/hyperv-clean-vm.ps1` as administrator (try `-DryRun` first) or the Windows Sandbox procedure in `docs/release/packaging.md` |
| MG-127 | human listening review | owner listening, optional (no participant study) |
| MG-129 | real overnight campaign | an overnight real campaign run |
| MG-135 | clean machine install | clean-machine install of the release ZIP, then the release decision (OD-4) |
| MG-286 | real model and human comparison | real-model arms in progress in another agent session; human comparison not required (owner decision) |
| MG-294 | real speaker and approved instrument validation | owner listening session with FluidSynth and the approved SoundFont |
| MG-299 | clean Windows VM | `scripts/owner/hyperv-clean-vm.ps1` (same run as MG-123) |
| MG-302 | native actual GUI screenshot inventory | owner review of the native screenshot inventory or record not applicable with a reason |
| MG-314 | native measured task baseline | owner-timed task baseline or record not applicable with a reason |
| MG-351 | optional hardware power-cut validation | `scripts/owner/hyperv-clean-vm.ps1` power-cycle step (virtual power cut; physical cut optional) |
| MG-375 | approved real Claude/Qwen full-song run | full 140-window comparison in progress in another agent session (reduced 7-window run recorded); within the 30 USD cap |
| MG-429 | native GPU and remote desktop evidence | `scripts/owner/gpu-console-check.ps1` at the physical console on a quiet host |
| MG-431 | native visual/interaction smoke | interactive visual check of the layered roll by a person |
| MG-521 | actual MIDI input device | install loopMIDI, run `scripts/owner/midi-device-check.ps1` (virtual, then physical) |
| MG-523 | actual MIDI output device | same script as MG-521 |
| MG-526 | actual speaker/DAW validation | speaker listening and device-loss check (REAPER import already observed) |
| MG-540 | owner Narrator walkthrough | Narrator NR1..NR5 and high contrast HC1..HC3 (`docs/round3/evaluation/keyboard-journey.md`) |
| MG-541 | owner accessibility walkthrough | keyboard-only KB1, Narrator, FastPass tab stops |
| MG-567 | clean machine transfer | move a portable archive to a second clean machine, if available |
| MG-569 | owner feedback/listening, optional | owner walkthrough per `docs/round3/evaluation/owner-walkthrough.md` |
| MG-571 | owner release approvals and real validation | release decision after the items above (OD-4 stays hold until then) |
| MG-579 | clean Windows VM and distribution rights | clean VM run plus OD-3 and counsel review of OD-1 |
| OD-3 | Qt third-party attribution completeness | choose: ship the per-module attribution pages, or accept the overview on counsel advice |
| OD-4 | publication hold | lift only by explicit authorization; nothing is tagged or published until then |

## Known limitations

Collected from the Round 3 evidence and divergence notes; each row cites where it is recorded.

| Topic | Limitation | Evidence |
|---|---|---|
| CI Qt version | The hosted CI workflow went back to Qt 6.8.3 (commit 82906c99: aqtinstall 3.3.0 cannot read the Qt 6.11 repository layout) while native gates and the package use Qt 6.11.1; the owner decision of 2026-12-01 was to test 6.11.1 and the CI guide still says so, so CI does not test the shipped Qt version. | `.github/workflows/windows-ci.yml` `docs/guides/regression-and-ci.md` |
| CI verdict | The newest recorded CI verification (MG-461 gate commit) was refused: 3 accessibility GUI tests failed or crashed on the hosted runner while passing natively; later runs failed installing Qt. | `.autonomy/evidence/MG-570/verify-MG-461-20261201T165902Z.json` |
| Performance targets | On the development host (not a designated reference host, loaded by parallel builds), notes1m frame and commit p95 miss the 33 ms and 100 ms targets, notes100k zoom misses 33 ms, studio rows are "different settings" (offscreen vs windows baseline); the 1M-note import row stays failed until re-measured. | `docs/round3/performance/gate.md` `docs/round3/performance/gate-manifest.json` |
| Accessibility findings | Keyboard journey findings KJ-F1..KJ-F7 open (classic roll has no note cursor or track key, no reachable Reject control, keyboard reference focus); Axe.Windows reports 5 / 35 rule errors from Qt's UIA bridge. | `docs/round3/evaluation/keyboard-journey.md` `.autonomy/evidence/MG-541/README.md` |
| Undocked panels | The MG-497..MG-506 comparison panels and the MG-454 approval inbox, MG-477 agent filters and MG-480 reviewer dashboard panels are not yet placed in the Studio 2.0 shell; the comparison journey is verified at workspace level and per panel. | `docs/round3/comparison-journey.md` `docs/round3/research/mg-480-reviewer-dashboard.md` |
| Package contents | The package installs only the command line and the studio; the workspace CLI and the MCP server are not installed; the optional OpenGL DLLs are unverified until a staged package is rebuilt. | `docs/release/packaging.md` |
| Owner validation | Clean VM, devices, GPU console, speakers, Narrator and listening are owner-only and not performed; automation is not user research. | `docs/guides/owner-validation.md` `docs/release/packaging.md` |
| Real-provider runs | The full MG-375 plan-only vs tool-use comparison (140 windows) and the MG-286 real-model arms are in progress in another session; only the reduced 7-window run and the smoke runs are recorded. | `.autonomy/evidence/MG-375/README.md` |
| Release readiness | Engineering verdict no-go; release HOLD. | `docs/release/release-readiness.md` |

## Future backlog

In priority order; each item names its source.

1. Gate and record the merged features MG-477..MG-481, MG-507..MG-511, MG-558..MG-570, MG-572..MG-577 and this branch's MG-571, MG-579..MG-581 (one gate per batch), then `final_reconcile.py write`.
2. Finish MG-552..MG-557 (journey workflows) through the full Spec Kit workflow and the lead gate.
3. Restore green hosted CI: settle the Qt version (`.github/workflows/windows-ci.yml` vs `docs/guides/regression-and-ci.md`) and fix the hosted-only accessibility failures recorded for MG-570.
4. Close the open keyboard findings KJ-F1..KJ-F7 (MG-530, MG-454, MG-538) and dock the comparison and review panels into the Studio 2.0 shell (MG-497..MG-506, MG-454, MG-477, MG-480).
5. Performance follow-up: designate a reference host, re-measure on a quiet host, address notes1m frame/commit and notes100k zoom (MG-544, MG-545, MG-551).
6. Package the workspace CLI and MCP server, rebuild a staged package, re-run `scripts/check_package.py`, `scripts/sbom.py` and `scripts/distribution_check.py` (MG-579 known gap).
7. Owner validations and decisions in "Owner actions" (MG-123, MG-299, MG-351, MG-429, MG-521, MG-523, MG-540, MG-541, OD-3), then the release decision (MG-135, OD-4).
8. Complete the real-provider comparison MG-375 (full) and MG-286 within the approved cap and record it as real evidence.
