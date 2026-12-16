# MGChart engineering takeover and review programme

Approved 2026-12-16 · 30 owner decisions · 30 deliverables · Windows first

**Start with F01–03, then audit all 292 registrations before replacing any implementation.** The first milestone is a reproducible baseline and a defensible inventory. The last is a clean replay and a qualified release report. The copy-ready Claude Desktop instruction is at the end.

## Transfer record

Read the [15:29 handoff and 15:50 EST closeout](https://github.com/Coastrnaut/MidiGenesis/blob/e2ccdcebe11280fa06b02cfafbe6cf0edd4a0db1/STEER.md) together. The closeout controls ownership, pins and timing. Claude leads engineering, gate, sole ledger writing, Music A/B and DAW coordination. Acknowledge actual receipt on steer/codex. No running work or permission to launch private audio was transferred.

- [Published main](https://github.com/Coastrnaut/MidiGenesis/tree/27fd91429ade53d1bf0c3c4db9500a381a3bb7e1) includes the ledger update and [owner revision notes](https://github.com/Coastrnaut/MidiGenesis/blob/27fd91429ade53d1bf0c3c4db9500a381a3bb7e1/docs/lab/engineering/revise.md). Treat the notes as observations to check against source and readback. The former local writer branch is retired.
- [Gated product](https://github.com/Coastrnaut/MidiGenesis/tree/61ae372c61be2d9c33e84391fc367a61433c15d2) supersedes failed pin 83dea2365. Codex reports Windows product run 20261216T203415Z, 2,188 passed, 0 failed, 4 skipped, 819.72 seconds. Check the local manifest SHA-256 e12ee8794977b833f50da49f4e53a004cee54f73af1f2509dff22e95a47ce4ec and its three log hashes where available. Record missing evidence explicitly.
- Hosted runs on the product pin were cancelled. Check current [Windows](https://github.com/Coastrnaut/MidiGenesis/actions/runs/49901500145), [Linux](https://github.com/Coastrnaut/MidiGenesis/actions/runs/49901500189) and [macOS](https://github.com/Coastrnaut/MidiGenesis/actions/runs/49901500219) separately. All three were running at the planning snapshot. Distinguish core inventory regressions from prior E31 multiplicity failures. Refer unresolved research semantics to research ownership without suppressing tests.

## Owner decisions

| ID | Approved direction |
|---|---|
| 1C | Reassess the entire MGChart architecture. |
| 2B | Keep, replace or consolidate existing code according to evidence. |
| 3A | Start the catalogue audit immediately after baseline reproduction. |
| 4B | Reopen technical assumptions while protecting compatibility and acceptance. |
| 5B | Exactly 30 deliverables with subordinate implementation tasks. |
| 6C | Review every registration, including mature entries. |
| 7C | Inspect source, mathematics, parameters, tests and reproducibility. |
| 8B | Revalidate each of the 175 reported profiles. |
| 9B | Share proven duplicates while preserving public identities. |
| 10B | Version the machine-readable registry and derive documentation from it. |
| 11B | Verify ranges, units, interactions and protected fields. |
| 12C | Measure differential, boundary, determinism and property coverage. |
| 13B | C++20 core and Python orchestration. |
| 14B | Shared Python package with compatible entry points. |
| 15A | MGChart is authoritative. MIDI and audio are derived. |
| 16C | Preserve bytes outside explicitly authorized edit spans. |
| 17C | Immutable branching revisions with atomic promotion and rollback. |
| 18B | Test upgrades and preserve supported older histories and clients. |
| 19B | Audit scoring independently and preserve the official contract. |
| 20A | Keep strict unrounded thresholds and integrity checks. |
| 21C | Report independent source, performance, structure and fidelity diagnostics. |
| 22B | Stop proven infeasible cases only under recorded assumptions. |
| 23B | Evaluate supplied alternatives and declared linked groups with attribution. |
| 24C | Capture inputs, outputs, environment, timing, failures and replay instructions. |
| 25B | Unattended execution of declared private review jobs. |
| 26C | Adapt parallelism to measured resources and compare against serial. |
| 27B | SQLite index over immutable JSON evidence and portable replay directories. |
| 28C | CLI, MCP and an integrated Qt monitoring and revision workspace. |
| 29B | Isolated REAPER qualification, calibration reconciliation and read-only Live audit. |
| 30B | One Claude PM and specialist engineering, verification, experiment and DAW roles. |

## Operating contract

Work with finite supplied choices and explicitly directed edits of supplied material. The catalogue audit examines existing implementations. It does not commission autonomous composition, replacement passages or unrestricted score rewriting. Preserve the trusted reference when evidence is incomplete, inconsistent or stale. A selected private revision never implies installation, distribution, paid calls or permission to change owner projects.

**Acceptance for the funk study.** Compare each result to its own immutable credited parent. Require native CHART > 0.90, CHART delta > 1e-9 and MIDI delta > 1e-9, all unrounded. MIDI has no absolute 90 threshold. Check the native hard gate and every previously known metric by identity. Keep the fixed funk dialect and weights, named lead and track, credit, tempo, 28 ordered chunks including conductor and empty lanes, controllers, bends, resets, written stops and protected attacks/releases. Preserve all bytes outside authorized spans. A linked group passes as a whole. Use a compatible native reader for ordered TAKE (Review34 or later). Report composition-independent diagnostics separately from the official score.

**Inventory.** Verify 200 unique installed funk IDs against the private baseline, assignments, parent digests and installed200.json. Seven reported V3 titles (001, 002, 031, 060, 061, 073, 146) and 193 V2 titles, including 14 active and 179 others. Reconcile latest14.json and goldlatest.json with later private comparison records. Keep checkpoint 03, prior versions, the separate industrial catalogue and original histories intact. One writer per title. Count private improvements, strict passes, audio qualifications and installations separately. There is no V3.1 tier.

**Implementation boundaries.** Read main's CLAUDE.md and local roster, respect QUIET and build tokens. Use fresh isolated worktrees and the repository's current branch policy. Keep steer/codex for coordination. Map F01–30 to live ledger entries before creating IDs. MG-3596 and MG-3604 underpin MG-3605. Reference the passed MG-3605 receipt without reopening it. Use mg_ledger for changes, validate and refresh required views. Write a short Spec Kit spec for risky changes or public contracts. Keep generated reports out of tracked docs and respect the 40-file docs limit. Do not resume held X06 retirements.

## Delivery sequence

F identifiers are planning references. Each row is one deliverable. The dependency column names direct prerequisites. Estimates are initial engineer-hours including focused tests, excluding unattended runtime, private listening, runner waits and unrelated repairs. Re-estimate after F03 and F09. The PM records actual effort, host time and queues separately.

### Take ownership and reproduce the baseline

#### F01 · Transfer and gate reconciliation

PM · 2–4 h · Start here

Diff the two pins, check hosted jobs, receipt, skips, worktrees and ledger. Record ownership and unresolved issues.

**Acceptance** — Every result names SHA, suite and evidence location. No stale lock or conflicting writer is inherited.

#### F02 · Windows reproduction

Engineering · 4–8 h · Requires F01

Reproduce the handoff's funk-002.mgchart walkthrough in a fresh directory. Use credited Pair A export, reader-check, BASS section 3 extract with preserve, chart-write and re-export.

**Acceptance** — Parent and round-trip MIDI digests match. Verify the supplied plan, status and local stdio response against the 15:29 expected results. Record build and Python versions.

#### F03 · Baseline evidence

Verification · 6–10 h · Requires F02

Separate shareable fixtures from private data. Capture serial CLI results and reconcile the 200-title inventory. Start public fixture work even if private storage is unavailable.

**Acceptance** — Replay in an empty workspace. Reject a stale parent, duplicate ID and missing metric. Report any inaccessible titles as unknown.

### Reassess the entire catalogue

#### F04 · Registration census

Engineering · 6–12 h · Requires F03

Enumerate native registrations from src/generators/catalog.cpp and registration paths. Join stable ID, version, implementation, family, parameters, existing tests and exposed APIs.

**Acceptance** — Reconcile all 292 historical IDs one-to-one. Report additions, removals and aliases explicitly. Duplicate identity fails validation.

#### F05 · Independent source review

Engineering · 36–72 h · Requires F04

Read each implementation and trace its documented mathematical claims, units, dependencies, state, seed policy, complexity and thread assumptions. Link findings to source symbols at the audit SHA.

**Acceptance** — Every row has evidence and a reviewer disposition. A second reviewer checks disputed claims and at least one example per family. Surface untested claims.

#### F06 · Profile revalidation

Verification · 24–48 h · Requires F04

Trace performance_edit.cpp, performance_curves.cpp, performance_selection.h and performance_windows.h. Compare documented existing behavior with explicit fixture edits and protected-field refusals.

**Acceptance** — Account for 175 historical profiles and the 47 attack-motion subset. Record changed fields, no-ops, refusals and unsupported properties per ID.

#### F07 · Overlap and gaps

Engineering · 10–18 h · Requires F05, F06

Reconcile the three explicit actions, 11 selectors and 103 other entries. Classify shared code, equivalent behavior, unsupported contracts and genuinely distinct functions separately.

**Acceptance** — Every ID has a primary category and independent flags. Require source and differential evidence before recommending consolidation. Preserve legacy names.

#### F08 · Parameter contracts

Engineering · 12–24 h · Requires F05, F06

Compare C++ declarations, CLI parsing, performance_policy_schema.h and Python validation. Record units, optionality, defaults, bounds, mutual exclusions and locks.

**Acceptance** — Min, max, outside range, missing, wrong-type and illegal pair cases agree across exposed interfaces. A refused request leaves no partial revision.

#### F09 · Catalogue verification matrix

Verification · 18–36 h · Requires F07, F08

Build table-driven tests for the audited contracts. Check deterministic replay on existing fixtures, state isolation and serial versus concurrent reads. Record unsupported and untestable cases separately.

**Acceptance** — Publish per-ID test links, coverage denominator, reproducible failures and exceptions. Require an explicit disposition for every gap before shared code changes.

### Modernize the source and interface contracts

#### F10 · Versioned capability interface

Engineering · 12–24 h · Requires F09

Expose audited metadata from a single native authority. Derive the machine-readable snapshot and reference view. Define schema version, unknown-field policy and compatibility checks.

**Acceptance** — Two clean builds produce identical metadata. A removed identity or changed unit fails the compatibility test until explicitly migrated.

#### F11 · Consolidate core and Python

Engineering · 24–48 h · Requires F10

Move shared validation to C++20 and factor orchestration into a repository-local Python package. Keep old script paths as thin shims. Correct conflicting Python location guidance.

**Acceptance** — Exercise all 17 modules through supported entry points from a clean installation or checkout. Compare exit status, JSON, paths and failure behavior with F03. Roll back each extraction independently.

#### F12 · Protected source identity

Engineering · 12–22 h · Requires F03, F09

Bind the parent digest, exact authorized spans, section, lane, original indices and protection manifest to each request in chart_writer.cpp. Reject ambiguous overlaps and stale references.

**Acceptance** — Change a parent byte, protected event or index between validation and write. Each case refuses with a precise reason and no output promotion.

#### F13 · Lossless readback

Engineering · 14–26 h · Requires F12

Exercise chart_reader.cpp, chart_expand.cpp, chart_writer.cpp and chart_smf.cpp across supported dialects, ordered TAKE, empty lanes, comments, line endings and tied notes.

**Acceptance** — Compare untouched byte ranges and ordered MIDI events. Reproduce 058 tick 29414 ordering. Reject an incompatible reader before delivery. Preserve archival hashes.

#### F14 · Differential test harness

Verification · 12–24 h · Requires F11, F13

Use deterministic nonmusical fixtures and approved archival tests to exercise malformed input, interrupted writes, old clients and repeated exports. Save minimized failures with seed and pin.

**Acceptance** — Run native, CLI and stdio contracts. Verify no corruption on truncation, access failure or cancellation. Reproduce each failure independently.

### Verify scoring and comparison

#### F15 · Independent score audit

Verification · 16–32 h · Requires F03

Trace CHART and MIDI terms, denominators, rounding, weights and common components from the native implementation. Independently recalculate selected existing fixture results.

**Acceptance** — Show intermediate values and tolerated numeric error. Test equality at 0.90 and delta 1e-9, just above and just below. Neither equality passes. Preserve official scoring.

#### F16 · Per-metric explanations

Engineering · 10–18 h · Requires F15

Extend review_evidence.py and review_summary.py with known-term sets, deltas, pitch-range and timing validity, dynamics, structural gaps, instrument evidence and missing-data reasons.

**Acceptance** — Reject a lost known term even when the aggregate coverage is unchanged. Report unknown audio separately. Demonstrate 147 lost-leap evidence and 006 tied results.

#### F17 · Conditional bounds

Verification · 10–20 h · Requires F15, F16

Review src/cli/suggest.cpp assumptions against revise.md. Store bound inputs, validity domain and invalidation conditions. Stop only with a proven bound for this declared job.

**Acceptance** — Replay the 058 fixed-assumption cap near 89.911498 points. Changing an assumption invalidates that proof. Separate the 14-title study from the different 193-title observation.

#### F18 · Supplied comparison protocol

Experiments · 14–26 h · Requires F13, F16

Preserve mg.experiment/1 and mg.experiment.result/1. Compare supplied rows and declared linked groups against a single parent. Check attribution, aliases, omitted controls and incomplete work.

**Acceptance** — Replay 124 linked choices and 006 ties. Match serial and parallel hashes and scores. A group with an unresolved required member remains unqualified.

#### F19 · Independent acceptance

Verification · 10–20 h · Requires F14, F17, F18

Recheck the selected artifact from disk in a separate process against the frozen contract. Record strict pass, retained reference, inconclusive or error and exact causes.

**Acceptance** — Reject equal threshold, mismatched lead, missing chunk, transient loss when audio is required, or disagreement on repeat. Reproduce 146 retention without changing installed V3.

### Automate declared reviews

#### F20 · Experiment lifecycle

Experiments · 14–26 h · Requires F19

Unify experiment.py single-parent execution and review_queue.py multi-title coordination while retaining mg.shadow/1. Persist queued, running, paused, completed, retained and failed states.

**Acceptance** — Exercise status, cancellation, timeout, exact resume and stale plan rejection. Inspect every title even if the process exits zero. Prevent duplicate title ownership.

#### F21 · Resource-aware scheduling

Experiments · 12–24 h · Requires F20

Start with serial verification. Admit a second worker only with CPU, memory, scratch and token headroom. Back off under pressure and honor QUIET. Keep DAW access serialized.

**Acceptance** — Run 30, 90 and 300 second profiles at one and two workers. Inject disk pressure and cancellation. Verify equivalent completed outcomes and explain incomplete rows.

#### F22 · Replay cache

Engineering · 10–20 h · Requires F20

Key immutable results by source, reference MIDI, plan, effective settings, protection policy, toolchain, reader and relevant host digests. Keep failed and partial records distinguishable.

**Acceptance** — Cold, warm and resumed runs agree. Changing any material key forces a miss. Corrupt cache entries are quarantined and never promoted.

#### F23 · Revision store and recovery

Engineering · 20–38 h · Requires F20, F22

Add a rebuildable SQLite index for jobs, parent-child revisions, artifact hashes and receipts. Keep immutable JSON authoritative. Use queue_store.py for an atomic private pointer with a checked prior value.

**Acceptance** — Simulate crashes before and after publication. Rebuild from JSON, recover two sibling revisions, roll back and verify digest equality. Reject a concurrent stale promotion.

#### F24 · Experiment reporting

Experiments · 10–18 h · Requires F21, F23

Summarize unique titles, strict passes, retained reasons, CPU, wall time, scratch, cache rate, first eligible result and QA time. Preserve raw observations and distinguish correlated repeats.

**Acceptance** — Replay the six 124 runs as one title and 48 results. Report zero new strict titles. Never extrapolate delivery from evaluations per second.

### Integrate, qualify and hand back

#### F25 · CLI and MCP parity

Engineering · 16–30 h · Requires F11, F23, F24

Check src/cli/main.cpp, src/mcp/tools, morph_stdio.py, tool schemas and action audit. Keep server-owned paths and inline client data separate. Version breaking changes.

**Acceptance** — Compare normalized CLI and MCP outcomes, cancellation, size limits and invalid requests. Reject client filesystem injection. Refresh tool inventory, glossary and Studio audit tests.

#### F26 · Qt monitoring and revision review

Engineering · 24–48 h · Requires F25

Integrate a Qt workspace with queue filters, title details, revision tree, protected diffs, score explanations, evidence links and safe status controls using shared services.

**Acceptance** — Offscreen tests exercise keyboard navigation, stale data, reconnect, cancellation and rollback. Long reads never block the UI. Keep the core build Qt-free.

#### F27 · REAPER and calibration

DAW · 10–22 h · Requires F19, F23

Reconcile 200 references, 712084 attacks, 351 probes, 111 titles and 44 batches. Join nine low peaks and 12 unknown loudness cases including ten organ openings by ID. Verify host and routing manifests.

**Acceptance** — Show exact overlap and missing evidence. Use only an authorized isolated finalist for live checks. Confirm patch identity, drum routing, winds, organ, clipping, transients and repeats. Report unavailable audio as pending.

#### F28 · Ableton compatibility

DAW · 6–14 h · Requires F03, F27

Audit available copies and metadata for Live version, devices, library paths, mappings, templates and drift. Compare against REAPER evidence without assuming host equivalence.

**Acceptance** — Report verified, missing and unverified dependencies. Hashes of originals remain unchanged. No new Live projects or reruns of historical private writers.

#### F29 · Catalogue reconciliation

PM · 8–16 h · Requires F24, F26, F27, F28

Join assignment, installed baseline, latest private revision, review evidence and DAW status by three-digit ID. Publish a private report and a redacted aggregate.

**Acceptance** — Reconcile seven plus fourteen plus 179, detect duplicate or missing rows and preserve unresolved status. Verify a rollback drill on a disposable copy. No automatic installation.

#### F30 · Release and handback

PM · 12–24 h · Requires F29

Run an independent clean replay, product gate, ledger validation, generated-view checks and relevant hosted suites. Document supported operations, limitations, recovery and timings.

**Acceptance** — Attach exact pinned receipts, skip reasons and remaining blockers. A second operator can reproduce the fixture and restore the prior private pointer. Report each platform and DAW separately.

## Implementation and gate map

The planning sum is **394–772 engineer-hours** across roles. This is a scope estimate based on the work above. It is neither measured velocity nor an album deadline. Recalculate from the first audited sample, then the full census. Have the lead report a range for the critical path using measured concurrency, verification work and actual gate waits.

| Review point | Evidence required before advancing | Recovery |
|---|---|---|
| F01–03 | Receipt, baseline fixture, private access gaps | Return to the pinned package in a fresh folder |
| F04–09 | Complete census, independent dispositions and test coverage | Keep current registry and report discrepancies |
| F10–14 | Compatible metadata and lossless differential replay | Revert the failing extraction, keep old readers |
| F15–19 | Independent score checks and refusal fixtures | Retain the reference and quarantine divergent reports |
| F20–24 | Serial parity, resource limits, crash drills, reindex proof | Drain workers, restore last good pointer and rebuild index |
| F25–30 | Client parity, UI tests, host status, clean product receipt | Withhold affected release, preserve verified previous build |

These are evidence checkpoints. Group related changes under the existing product gate and use focused checks for routine work. Keep one integration candidate per gate. Never merge a red candidate by inference from an earlier pin. On failure preserve logs, isolate the first failing check, repair the cause and rerun on the exact replacement commit. A missing DAW host can leave qualification pending while portable tests proceed.

### Existing components and tests to reuse

- **Source and controls.** Start with include/midigenesis/mgl/chart_writer.h, src/mgl, src/generators and tests/mgl/chart_writer_check.cpp. Use tests/cli/chart_write.cmake, curve_edit_test.py, dual_mode_edit_test.py and suggest_test.py to establish existing behavior. Add negative checks for preserved source boundaries.
- **Review.** Map catalog_review.py, chart_review.py, morph.py, review_evidence.py, review_summary.py and deliver_review.py to their callers before extraction. Preserve tests/cli/catalog_review_test.py, chart_review_test.py, morph_batch_test.py and review_evidence_test.py.
- **Execution.** Keep experiment.py, morph_stdio.py, review_queue.py, queue_store.py and queue_evidence.py aligned with tests/cli/test_experiment.py, review_stdio_test.py and test_queue.py. Distinguish fixture-only contracts from tests requiring a second private input. Preserve default 50-choice and 90-second behavior with its reserve. Deep mode supports up to four supplied batches of 50 within 300 seconds. Verify actual limits on the installed pin.
- **Audio.** Trace register_queue.py, calibrate_queue.py, calibration_status.py, recover_calibration.py, queue_render.py and review_audio.py. Check tools/daw adapters independently of private host scripts. Do not rerun the catalogue to establish a baseline.
- **Research.** Inspect scripts/experiments/studio.py and evidence.py for existing delegation to mg_evidence. Use smf.py for independent event comparisons where compatible. Keep study data, evidence registrations and research conclusions separate from engineering regressions.
- **Compatibility.** Preserve tests/unit/test_mcp_generators.cpp, the Studio coverage map, toolsafety census and core test inventory. Update generated views through their owning tools. Explicitly test the three areas that failed the first gate, including glossary wording and both Studio audit checks.

### Reproduction and reporting

Use the 15:29 handoff's Windows path key and fixture commands. Preserve exact package pins for older histories. A new measurement gets a clean directory and records executable digest, Git SHA, script hashes, machine profile, input hashes, plan digest, reader, weights, lead, worker count and resource limit. In the first benchmark run one and two workers on identical declared inputs at 30, 90 and 300 seconds. Alternate order, record interference and separate cold from warm. The historical 124 result was 10.969 versus 6.453 seconds at 90 seconds. All 48 observations agreed across six runs but produced no new strict qualification. Do not convert one title's speedup into a catalogue forecast.

Keep private evidence off GitHub. For each checkpoint report completed IDs, tested SHA, test counts, regressions, changed public contracts, inventory reconciliation, pending host checks, remaining hours, next action and responsible role. Publish a music completion estimate only once there is a measured positive rate of new unique verified titles and a separate QA estimate.

## Claude Desktop one-shot

Copy the entire block into the incoming Claude Desktop engineering session.

```text
Take ownership of Coastrnaut/MidiGenesis on the Windows workstation. Act as programme manager for this approved 30-feature MGChart review programme. Execute it through verification and handback. Keep a durable progress record so another session can resume from the last tested SHA.

1. Locate C:\GIT\MidiGenesis and confirm the remote. Fetch origin main and steer/codex without resetting local work. Read origin/steer/codex:MGCHART-TAKEOVER.md in full, both December 16 handoff entries at 15:29 and 15:50 EST and later owner instructions. Read main's CLAUDE.md, the constitution, the MG-3605 spec, docs/lab/engineering/revise.md, CLI and MCP references. Check .claude/worktrees/ROSTER.md, QUIET, live jobs, worktree ownership and build tokens. Respect local untracked files. Acknowledge receipt in STEER.md on steer/codex with the actual time, baseline and first action. Keep private data out of the acknowledgement.

2. Compare origin/main with 27fd91429ade53d1bf0c3c4db9500a381a3bb7e1. Verify corrected gate 20261216T203415Z on 61ae372c61be2d9c33e84391fc367a61433c15d2 and check the latest hosted jobs. Record any divergence. Use the final closeout over earlier provisional instructions. Do not recreate retired branches. Use a clean product worktree based on current main for changes.

3. Run the 15:29 offline funk-002 walkthrough with the correct package, a fresh temporary workspace and a test token. Verify reader compatibility, parent and round-trip hashes, the supplied plan, status and expected results. Use the authorized local stdio client if available. Record missing private prerequisites, then continue independent fixture work. Keep historic experiments pinned. Reconcile the private 14-title overlay before assigning catalogue work.

4. Maintain one ledger writer and one gate owner. Map F01 through F30 to current MG work and dependencies. Use mg_ledger for new capabilities and changed contracts, validate and regenerate the required views. Keep existing pass records. Create focused Spec Kit specifications where required. Assign engineering, independent verification, experiments and DAW roles in separate available sessions or use clearly separated passes if a role is unavailable. Assign nonoverlapping files and a single writer to each private title. No worker independently merges to main or changes the ledger.

5. Begin F04–09 immediately after baseline reproduction. Inspect all 292 registrations independently. Account for the 175 historical profiles, 47-subset, three actions, eleven selectors and 103 other entries without double counting. Supply source and test evidence for every disposition. Do not assume complete coverage or require a rewrite quota. Review disputed entries independently before consolidation.

6. Implement the remainder in dependency order using the approved decisions, evidence checkpoints and recovery procedures in this plan. Keep the C++20 authority, compatible Python package, CLI and MCP parity, SQLite rebuildability and Qt-free core. Compare only supplied alternatives and explicit edits. Preserve exact source spans, strict thresholds, named lead, known metrics and protected MIDI. Reject uncertainty and keep the reference. Never change scoring to make a title pass.

7. Verify serial behavior before concurrent work. Test 006, 058, 124, 146 and 147 where authorized, plus portable fixtures. Check cold, warm, restart, cancellation, stale-parent, invalid-reader and disk-pressure behavior. Keep installed V3 and private alternatives distinct. Perform only authorized isolated audio qualification. Keep Live project creation on hold. No bulk render, installation, owner-project overwrite, paid service, cloud experiment, external distribution or research-data rewrite.

8. For each candidate capture the tested SHA, focused results and independent review. Follow current repository gate and merge authority. Repair failures and rerun on the replacement pin. Continue unblocked work when a host or decision is missing. Report the specific blocker, evidence, owner and next check. Do not request routine rankings or auditions.

9. Close with a 30-row status matrix, gate and hosted CI links, coverage counts, performance evidence, unresolved limits, private inventory totals and precise resume instructions. Only mark a feature accepted when its stated evidence exists. Post a short redacted steering update at each material gate and final handback. Start with F01 now.
```
