# Feature Specification: Reproduction labels

**Feature Branch**: `round8/specs-batch3` (spec folder `specs/1162-mg-1162-reproduction-labels`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1162 (allocated in 155f0642d from the engineering allocation draft; research table row B10; priority P2;
kind new; batch S3). Scope as drafted: "Label contract per leg: same-host W, WSL (host/toolchain change), independent
macOS only if verified, patched and not_run separate; a patched build is never 'same-commit'. Beside R19-11; the 1094
matrix is not a substitute." Acceptance as drafted: `evidence.reproduce_labels`: planted patched leg refused as
same-commit; each label emitted with SHA, OS and toolchain; each leg also carries exactly one outcome label (exact /
tolerance / unavailable); a planted tolerance leg is never labelled exact. Predecessor: MG-954 (`mg_evidence
reproduce`, pass). Specify input from the lead's allocation notes: add the outcome label `failed` for a leg with a
failed entry, distinct from exact / tolerance / unavailable (research RP-222 handoff,
`specs/rp-222-reproduction-tracks/handoff.md` on research/paper, which asks which label such a leg gets and for the exact
field names; until answered research flags "label conflict"). The research protocol
(`docs/lab/research-review-audit/after-t6/rp-222-reproduction-tracks.md` on research/paper, §1 items 3-6) names the legs
W, A-L1..A-L3 (Linux/WSL) and M-L1..M-L3 (macOS), the origin labels and the per-entry verdict rules from
`docs/lab/paper/v2/reproduction-rules.md` §4 (`reproduced`, `reproduced within tolerance`, `failed (causes)`,
`not reproduced (reason)`).

## Clarifications

### Session 2026-12-10

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: What are the exact field names in the emitted leg record (RP-222 ask)? → A: `leg_id`, `origin_label`,
  `outcome_label`, `source_sha`, `manifest_sha256`, `os`, `toolchain`, `patch_status` (`none` or `patched`) and
  `entry_counts` (one count per per-entry verdict); research quotes these names in the RP-222 receipts.
- Q: How does the command know a build is patched? → A: The leg's build record must give the source tree hash; if it
  differs from the tree of `source_sha`, or the build record lists any applied patch, `patch_status` is `patched`. A
  build record without a source tree hash is refused, never assumed unpatched.
- Q: Which label does a native (non-WSL) Linux leg get? → A: `WSL host and toolchain change` only when the host record
  shows WSL; a native Linux leg gets `same-team cross-platform (independence not verified)`, like an unverified macOS leg.
- Q: Which gaps did research find when checking this spec against RP-222 (after-t6/rp-222-reproduction-tracks.md
  L16-29, L50-62 and deviation 001), as relayed by the lead? → A: Research: "fields: input set + its manifest sha256,
  log path + sha256, per-entry verdicts (reproduced / within tolerance / failed / not reproduced) beside entry_counts;
  a label_conflict flag (yes/no) when the emitted label disagrees with RP-222's rules, the label itself left as
  emitted; the full origin set same-host (W only), WSL host and toolchain change (A-L1..A-L3), independent (verified)
  (macOS only, build log and host record from that machine showing its own unpatched build of 3190b5597), same-team
  cross-platform (independence not verified) for other macOS legs, patched, not_run; patched forces outcome
  unavailable, never same-commit (REV-13 §4); macOS independent (verified) needs a build-log sha and a host-record sha,
  refused without them." All five are adopted as FR-011..FR-015.

## User Scenarios & Testing *(mandatory)*

The users are research, who fill the R19-11 reproduction receipts and must quote labels exactly as the tool emits them,
and the engineering lead, who runs the reproduction legs on Windows, WSL/Linux and macOS.

### User Story 1 - Every leg gets one origin label with its identity (Priority: P1)

For each reproduction leg the reproduce command emits one origin label from a fixed set: `same-host` (the Windows run of
record host only), `WSL host and toolchain change`, `independent (verified)` (macOS only with a build log and host
record showing its own unpatched build of the same commit), `same-team cross-platform (independence not verified)`,
`patched`, `not_run`. The label is emitted with the source commit SHA, the sha256 of the leg's binary manifest, the OS
and the toolchain.

**Why this priority**: R19-11 needs labels that cannot overstate how independent or how same a reproduction was.

**Independent Test**: planted leg records for each origin produce the expected label with SHA, manifest hash, OS and
toolchain fields present.

**Acceptance Scenarios**:

1. **Given** a planted Windows leg on the record host with no patch, **Then** the label is `same-host` with all identity
   fields.
2. **Given** a planted macOS leg without a build log and host record, **Then** the label is `same-team cross-platform
   (independence not verified)`, never `independent (verified)`.
3. **Given** a planted leg that did not run, **Then** the label is `not_run`.

---

### User Story 2 - A patched build is never same-commit (Priority: P1)

Any leg whose build carries a patch (source differs from the commit, or a platform patch was applied) gets the origin
label `patched` and the outcome label `unavailable`; a request to label it `same-host` or to call it same-commit is
refused with a named reason.

**Why this priority**: steer scope and reproduction-rules §4 ("not reproduced (platform patch needed)").

**Independent Test**: a planted patched leg is labelled `patched`/`unavailable`, and forcing a same-commit label is
refused.

**Acceptance Scenarios**:

1. **Given** a planted patched leg, **Then** it is labelled `patched` with outcome `unavailable`.
2. **Given** an attempt to label that leg same-host or same-commit, **Then** the command refuses and names the patch.

---

### User Story 3 - Exactly one outcome label per leg, derived from the entry verdicts (Priority: P1)

Each leg carries exactly one outcome label derived from its per-entry verdicts: `exact` when every compared entry is
`reproduced` with exact equality; `tolerance` when every entry is `reproduced` or `reproduced within tolerance` and at
least one is within tolerance; `failed` when any entry is `failed` or `not reproduced` in a leg that ran unpatched with
its inputs; `unavailable` when the leg did not run, needed a patch or lacked its inputs.

**Why this priority**: research must never have to override a label; a tolerance or failed leg must never read as exact.

**Independent Test**: planted legs for each case give exactly the stated label; a planted tolerance leg is never `exact`;
a planted leg with one failed entry is `failed`.

**Acceptance Scenarios**:

1. **Given** all entries exactly reproduced, **Then** `exact`.
2. **Given** one entry within tolerance and the rest exact, **Then** `tolerance`, never `exact`.
3. **Given** one `failed` or `not reproduced` entry in an unpatched leg that ran, **Then** `failed`.
4. **Given** a leg that did not run or lacked inputs, **Then** `unavailable`.

### Edge Cases

- A leg with zero compared entries that ran: `unavailable` (nothing to compare), never `exact`.
- A leg with both a failed entry and a patch: `patched` / `unavailable` (the patch rule wins).
- Unknown verdict text in an entry: the leg is refused with the entry named.
- The MG-1094 platform matrix is not read as a reproduction leg and gives no label.
- The command never writes over a run of record or the sealed holdout, never touches the frozen bin-root, and makes no
  network connection; tests use planted leg records only.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_evidence reproduce` MUST emit, per leg, exactly one origin label from the fixed set `same-host`,
  `WSL host and toolchain change`, `independent (verified)`, `same-team cross-platform (independence not verified)`,
  `patched`, `not_run`.
- **FR-002**: Each leg record MUST carry the source commit SHA, the binary manifest sha256, the OS and the toolchain.
- **FR-003**: `independent (verified)` MUST be emitted only for a macOS leg with a build log and host record showing its
  own unpatched build of the same commit; otherwise macOS legs get `same-team cross-platform (independence not
  verified)`.
- **FR-004**: A patched leg MUST be labelled `patched` with outcome `unavailable`; any request to label it same-host or
  same-commit (the option `--claim-origin same-host` or `--claim-origin same-commit`) MUST be refused naming the patch.
- **FR-005**: Each leg MUST carry exactly one outcome label from `exact`, `tolerance`, `failed`, `unavailable`, derived
  from the per-entry verdicts as in User Story 3; a leg with any within-tolerance entry MUST never be `exact`.
- **FR-006**: An unknown entry verdict MUST refuse the leg with the entry named.
- **FR-007**: `evidence.reproduce_labels` MUST cover every origin label and every outcome label on planted leg records,
  including a patched leg forced to same-commit (refused), a tolerance leg (never exact) and a failed-entry leg, plus
  these refusals: an unknown entry verdict, a build record without a source tree hash, a Windows leg off the record host,
  `independent (verified)` claimed without both sha256 values, and an existing output file.
- **FR-008**: The leg record MUST use the field names `leg_id`, `origin_label`, `outcome_label`, `source_sha`,
  `manifest_sha256`, `os`, `toolchain`, `patch_status` (`none` or `patched`) and `entry_counts`.
- **FR-009**: `patch_status` MUST be `patched` when the build record's source tree hash differs from the tree of
  `source_sha` or lists an applied patch; a build record without a source tree hash MUST be refused.
- **FR-010**: `WSL host and toolchain change` MUST be emitted only when the host record shows WSL; a native Linux leg
  MUST get `same-team cross-platform (independence not verified)`.
- **FR-011**: The leg record MUST also carry `input_set`, `input_manifest_sha256`, `log_path`, `log_sha256` and
  `entry_verdicts` (one per compared entry: `reproduced`, `reproduced within tolerance`, `failed` or `not reproduced`),
  in addition to `entry_counts`.
- **FR-012**: The leg record MUST carry `label_conflict` (`yes` or `no`), set to `yes` when the emitted origin or outcome
  label disagrees with the RP-222 rules (origin set and leg mapping of FR-013, patched rule of FR-014, outcome rules of
  User Story 3); the emitted labels MUST stay as emitted.
- **FR-013**: The origin label set MUST be exactly: `same-host` (leg W only); `WSL host and toolchain change` (legs
  A-L1..A-L3); `independent (verified)` (macOS legs only, per FR-015); `same-team cross-platform (independence not
  verified)` (other macOS legs, and native Linux per FR-010); `patched`; `not_run`.
- **FR-014**: A patched leg MUST get outcome `unavailable` (REV-13 §4 "not reproduced (platform patch needed)") and MUST
  never be called same-commit or `same-host`.
- **FR-015**: `independent (verified)` MUST be refused unless the leg record gives the sha256 of a macOS build log and the
  sha256 of a host record from that machine, both showing its own unpatched build of the leg's `source_sha`
  (3190b5597 for the RP-222 legs); without them the leg gets `same-team cross-platform (independence not verified)`.

- **FR-016**: Rule order MUST be fixed. Origin, first match wins: did not run -> `not_run`; patched -> `patched`; Windows
  on the record host -> `same-host`; WSL host -> `WSL host and toolchain change`; macOS with the FR-015 evidence ->
  `independent (verified)`; other macOS or native Linux -> `same-team cross-platform (independence not verified)`.
  Outcome, first match wins: did not run, patched or inputs missing -> `unavailable`; ran with zero compared entries ->
  `unavailable`; any `failed` or `not reproduced` entry -> `failed`; any `reproduced within tolerance` entry ->
  `tolerance`; otherwise `exact`.
- **FR-017**: A Windows leg that is not on the record host MUST be refused (the origin set has no label for it); no label
  is invented.
- **FR-018**: The per-entry verdicts MUST be read from the MG-954 track document (`midigenesis.r7.reproduce_track.v1`),
  whose tokens `reproduced`, `reproduced_within_tolerance`, `failed` and `not_reproduced` map one to one to the FR-011
  spellings; the RP-222 leg map (which origin labels each leg id may carry) MUST be read from a protocol file given to the
  command, and `label_conflict` (FR-012) is `yes` when the emitted origin is not allowed for the leg id there (`patched`
  and `not_run` are always allowed) or the leg id is not in the file.
- **FR-019**: The command MUST refuse to overwrite an existing leg record and MUST refuse an output path under the
  sealed holdout, the frozen bin-root or a run of record.

### Key Entities

- **Leg**: id, step (Windows, Linux, macOS), input set and its manifest sha256, build identity, patch status, log path
  and sha256, per-entry verdicts, label_conflict flag, and for verified macOS legs the build-log and host-record sha256.
- **Origin label**: how the leg relates to the run of record host.
- **Outcome label**: exact, tolerance, failed or unavailable.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of planted legs get the expected origin and outcome labels.
- **SC-002**: 0 patched legs are labelled same-host or same-commit; 0 tolerance or failed legs are labelled exact.
- **SC-003**: 100% of leg records carry SHA, manifest hash, OS and toolchain.
- **SC-004**: Research's "label conflict" case (failed entry) has a defined label, so the RP-222 receipts need 0 manual
  overrides on the planted set.
- **SC-005**: 100% of planted legs whose emitted label breaks an RP-222 rule carry `label_conflict: yes`; 0 macOS legs
  without both build-log and host-record sha256 are labelled `independent (verified)`.

## Assumptions

- The per-entry verdicts and causes are those MG-954 already computes under reproduction-rules §4; this feature adds the
  leg-level labels only.
- Adding `failed` to the outcome set (beyond the drafted exact / tolerance / unavailable) is the lead's answer to the RP-222 handoff; research is told the label and field
  names after clarify.
- The leg list (W, A-L1..A-L3, M-L1..M-L3) is research's protocol data, not hard-coded in the command.
