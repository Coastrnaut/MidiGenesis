# RP-222 Reproduction tracks (R19-11): leg receipts and labels (not run)

Date: 2026-12-10 EST. Feature: RP-222 (`specs/rp-222-reproduction-tracks/`); folds RP-H (REV-13); cites RP-033
(Replication, done). Sources: `docs/lab/research-review-audit/rev13-reproduction-plan.md` (order 2026-12-09: W, then
Linux, then macOS) and `docs/lab/paper/v2/reproduction-rules.md` (§1-§4 and record pins), both cited and not edited;
MG-1162 (B10, reproduction labels) on MG-954 (`mg_evidence reproduce`). Status: protocol, not run. Written outcome
blind: no reproduction output, run folder, result file or ruling was read. Blockers: X06; MG-1162; the research lead's
commit of this file.

## 1. Rules

1. Legs: W, A-L1, A-L2, A-L3, M-L1, M-L2, M-L3, all from commit `3190b5597e03c27e7654af6060f7b9c455e4675c`. Input sets
   are REV-13's; this file adds none.
2. SHA of a leg: the source commit plus the sha256 of the leg's binary manifest. W uses the frozen bin-root manifest
   (commit cddd8b152, 46 files).
3. Origin labels (MG-1162): `same-host` (W only); `WSL host and toolchain change` (A-L1..A-L3); `independent
   (verified)` (M-L1..M-L3 only with a build log and a host record from the macOS machine showing its own unpatched
   build of 3190b5597; same project team is always stated); `same-team cross-platform (independence not verified)`
   (macOS legs otherwise); `patched`; `not_run`.
4. Patched builds: any patch makes the leg `patched` with outcome `unavailable` (REV-13 §4 "not reproduced (platform
   patch needed)"). A patched build is never called same-commit.
5. Outcome label: exactly one of `exact`, `tolerance`, `unavailable`, as MG-1162 emits it. Research never edits it.
6. Consistency with the reproduction-rules §4 per-entry verdicts (`reproduced`, `reproduced within tolerance`,
   `failed (causes)`, `not reproduced (reason)`):
   - `exact` requires every compared entry `reproduced` with exact equality;
   - `tolerance` requires every entry `reproduced` or `reproduced within tolerance`, at least one within tolerance;
   - `unavailable` applies when the leg did not run, needed a patch, or lacked its inputs.
   A leg with any `failed` or `not reproduced` entry fits neither `exact` nor `tolerance`. Any mismatch between the
   emitted label and these rules is flagged `label conflict` in its receipt and in §4, with the label left as emitted.
7. Tolerances, units, causes (float_order, library_unspecified, toolchain_version, input_drift, unexplained) and verdict
   names are those of reproduction-rules.md and REV-13 §2-§4, never changed after an output is seen.
8. Order: no Linux receipt before W is filled and reviewed by research; no macOS receipt before A-L1..A-L3 are. Legs
   are never pooled with each other or with the record. E43 and E63: "not run in the record; nothing to reproduce";
   nothing under a holdout path is opened. 0 USD.

## 2. Legs

| Leg | Step | Input set (REV-13) | Expected origin label | Starts after |
|---|---|---|---|---|
| W | W | recompute every reported RC1 number from stored outputs on the frozen bin-root binaries | same-host | X06; MG-1162 |
| A-L1 | Linux | dev fixtures | WSL host and toolchain change | W reviewed |
| A-L2 | Linux | recompute from stored outputs (as W) | WSL host and toolchain change | A-L1 reported |
| A-L3 | Linux | re-execution of the offline entries | WSL host and toolchain change | A-L2 reported |
| M-L1 | macOS | as A-L1 | independent (verified) or same-team cross-platform | A-L3 reviewed |
| M-L2 | macOS | as A-L2 | as M-L1 | M-L1 reported |
| M-L3 | macOS | as A-L3 | as M-L1 | M-L2 reported |

## 3. Receipts (empty until each leg runs)

### Receipt W

- SHA (commit; binary manifest sha256): __
- OS: __
- Toolchain: __
- Patch status (none / patched): __
- Inputs (set and manifest sha256): __
- Log (path; sha256): __
- Origin label: __
- Outcome label (exactly one of exact / tolerance / unavailable): __
- Per-entry verdicts (reproduced / within tolerance / failed / not reproduced): __
- Label conflict (yes / no): __
- Research review (date EST, reviewer): __

### Receipt A-L1

- SHA (commit; binary manifest sha256): __
- OS: __
- Toolchain: __
- Patch status (none / patched): __
- Inputs (set and manifest sha256): __
- Log (path; sha256): __
- Origin label: __
- Outcome label (exactly one of exact / tolerance / unavailable): __
- Per-entry verdicts (reproduced / within tolerance / failed / not reproduced): __
- Label conflict (yes / no): __
- Research review (date EST, reviewer): __

### Receipt A-L2

- SHA (commit; binary manifest sha256): __
- OS: __
- Toolchain: __
- Patch status (none / patched): __
- Inputs (set and manifest sha256): __
- Log (path; sha256): __
- Origin label: __
- Outcome label (exactly one of exact / tolerance / unavailable): __
- Per-entry verdicts (reproduced / within tolerance / failed / not reproduced): __
- Label conflict (yes / no): __
- Research review (date EST, reviewer): __

### Receipt A-L3

- SHA (commit; binary manifest sha256): __
- OS: __
- Toolchain: __
- Patch status (none / patched): __
- Inputs (set and manifest sha256): __
- Log (path; sha256): __
- Origin label: __
- Outcome label (exactly one of exact / tolerance / unavailable): __
- Per-entry verdicts (reproduced / within tolerance / failed / not reproduced): __
- Label conflict (yes / no): __
- Research review (date EST, reviewer): __

### Receipt M-L1

- SHA (commit; binary manifest sha256): __
- OS: __
- Toolchain: __
- Patch status (none / patched): __
- Inputs (set and manifest sha256): __
- Log (path; sha256): __
- Origin label: __
- Outcome label (exactly one of exact / tolerance / unavailable): __
- Per-entry verdicts (reproduced / within tolerance / failed / not reproduced): __
- Label conflict (yes / no): __
- Research review (date EST, reviewer): __

### Receipt M-L2

- SHA (commit; binary manifest sha256): __
- OS: __
- Toolchain: __
- Patch status (none / patched): __
- Inputs (set and manifest sha256): __
- Log (path; sha256): __
- Origin label: __
- Outcome label (exactly one of exact / tolerance / unavailable): __
- Per-entry verdicts (reproduced / within tolerance / failed / not reproduced): __
- Label conflict (yes / no): __
- Research review (date EST, reviewer): __

### Receipt M-L3

- SHA (commit; binary manifest sha256): __
- OS: __
- Toolchain: __
- Patch status (none / patched): __
- Inputs (set and manifest sha256): __
- Log (path; sha256): __
- Origin label: __
- Outcome label (exactly one of exact / tolerance / unavailable): __
- Per-entry verdicts (reproduced / within tolerance / failed / not reproduced): __
- Label conflict (yes / no): __
- Research review (date EST, reviewer): __

## 4. Conflicts and summary (empty)

- Label conflicts: 0 rows until receipts exist.
- Legs receipted: 0 of 7.
