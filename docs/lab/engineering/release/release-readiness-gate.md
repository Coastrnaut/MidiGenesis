# Release readiness gate (MG-571)

The release readiness gate answers one question per area: does the recorded evidence support a "ready" statement?
It reads evidence; it does not build, test, contact a network service, tag, release or edit the ledger. The generated
report is [release-readiness.md](../../../../tests/resources/generated/engineering/release/release-readiness.md) (and `.json`).

**Release decision: HOLD.** Owner decision OD-4 (2026-11-30, reaffirmed 2026-12-01): no tag, no release and no
publication without the owner's separate, explicit authorization. The tool has no input that can change this; an
all-go engineering verdict still reads "release: HOLD".

## Running it

```powershell
build/windows-msvc/Release/mg_repo_check.exe release-readiness verify   # print; exit 1 on an integrity error, 2 on a missing input
build/windows-msvc/Release/mg_repo_check.exe release-readiness write    # docs/lab/engineering/release/release-readiness.json and .md
build/windows-msvc/Release/mg_repo_check.exe release-readiness check    # committed report equals a recomputation
build/windows-msvc/Release/mg_repo_check.exe release-readiness summary  # one JSON line
```

CTest: `governance.release_readiness` (live `verify`) and `governance.release_readiness_negative` (33 planted cases on
synthetic repositories). The lead runs `write` after the last gate of the round and commits the report; `check` is
not a CTest because every ledger record would make it stale.

## Required extended test run (release checklist step)

The historical comparison tests (`research.r6_e*`, `research.r7_equiv_*`, `research.r7_runner_slim`) are in the
extended test tier, outside the default test presets and the gate's default steps (MG-1014 and MG-1087
amendments/001.md; owner, PM session 2026-12-10 18:22 EST). Before each step below, run the extended tier on that
step's commit and log the result (research §116); a failing or not-run test blocks the step:

1. the X06 candidate commit, before T6;
2. the final binary's commit, before the 400 USD study's H2 hash;
3. before the RP-222 reproduction;
4. before the rc.2 tag;
5. before every later release candidate. The attack test of E34 (`research.r6_e34`) must be among the tests that ran and passed (MG-4317, FR-012).

Run it in a gate with `-DGATE_EXTENDED=ON` (step test-extended, logged in the run's evidence folder) or directly with
`ctest --preset windows-msvc-tier-extended` (Ninja build: `windows-msvc-ninja-tier-extended`), saving the log with the
commit id.

Before every release candidate, also run the tests that the usual gate leaves out (labels `full` and `registered_run`): add the step test-release, or
run `ctest --preset windows-msvc-ninja-release`. That preset leaves out the extended tier, so both runs are needed.

## Areas

| Area | Features | Owner sub-gates (listed, never passed) | Blocking findings |
|---|---|---|---|
| Workspace and durability | MG-317..MG-356 | MG-351 power cut | - |
| Provider safety and privacy | MG-357..MG-376, MG-566, MG-576 | MG-286, MG-375 full real comparison, MG-496 | - |
| Performance | MG-542..MG-551 | MG-429 GPU and Remote Desktop | every `blockers` entry of `tools/repo_check/data/performance/gate-manifest.json` |
| Accessibility | MG-537..MG-541, MG-568 | MG-540 Narrator, MG-541 walkthrough | - |
| Fault suites | MG-558..MG-567 | MG-567 clean machine transfer | - |
| Journeys | MG-466, MG-481, MG-511, MG-552..MG-557 | MG-431, MG-569 owner walkthrough | - |
| Documentation | MG-572..MG-578 | - | - |
| Continuous integration | MG-570 | MG-142 | newest MG-570 `verify-*.json` verdict other than `verified` |
| Licensing and distribution | MG-123, MG-133, MG-135, MG-299 | MG-123, MG-135, MG-299, MG-579 clean VM and rights | - (open owner decisions make it "hold") |
| Round 4 AI-first studio (MG-610; only when the ledger declares Round 4) | MG-582..MG-610 plus recorded owner amendments (MG-611) | MG-607 real connect run, MG-608 Narrator checks, MG-609 screenshot visual review | - |

## Statuses

Precedence no-go > pending > hold > go.

- **no-go**: a feature failed, or blocked for a reason other than an owner hold; an integrity error; a blocking finding.
- **pending**: a feature not yet recorded as pass (merged work waiting for its gate counts here); CI with no recorded verdict.
- **hold**: only owner holds remain (MG-010 withdrawn, MG-135 release candidate, open owner decision OD-3).
- **go**: every feature passed with verified evidence (native Windows check, exit 0, log present with the recorded
  SHA-256, source revision) and no blocking finding. Go is an engineering statement, never a release authorization
  and never a musical-quality or usability claim.

The engineering verdict is no-go if any area is no-go (or an integrity error exists), else pending if any area is
pending, else go.

## Integrity rules (exit 1)

- RR1: an area names an ID that is not in the ledger.
- RR2: a pass without checks, without a native-windows check, with a non-zero exit code, a missing or changed log, or
  no source revision.
- RR3: a real-validation pass without real evidence, with missing or changed evidence, or with a mock marker
  (mock kind, mock path, `mock`/`fake`/`simulated` flags or provider).
- RR4: a git tag exists, or MG-135 (release candidate) is recorded as pass.

## Owner decisions reflected

From [packaging-review.md](../licenses-review/packaging-review.md): OD-1 written source offer for Qt and FFmpeg, requested by
an issue in the GitHub repository; OD-2 Visual C++ runtime: verify, then ship; OD-3 Qt third-party attribution: generate
the full page (decided 2026-12-01); OD-4 hold; OD-5 Qwen named as the tested local model. The evidence behind OD-1, OD-2,
OD-3 and OD-5 was found lost on 2026-12-12. It must be made again before any release. Other owner decisions relayed by the lead
and recorded in the ledger notes: real provider runs approved up to a 30 USD cap; REAPER installed (MG-104/MG-295 DAW
import observed); no human-participant study (human-only gates not applicable or owner-pending, never simulated).

## Limits

- The gate trusts the ledger as recorded on the checked revision; features merged but not yet gated are pending.
- Performance blockers make the area no-go for any claim that the design targets are met; the MG-551 regression gate
  itself passed on its own rule.
- The CI verdict is the newest recorded MG-570 report; a later green CI run counts only once it is verified and
  recorded with `cmake/GateEvidence.cmake` MODE=verify (`mg_repo_check gate-evidence verify`).
