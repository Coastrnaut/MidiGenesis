# RP-221 deviation 002: check fixes, before any case ran

Date: 2026-12-10 (EST). Status: dated deviation note, written before any executor was bound, any fixture file existed
or any check ran. Doc-only research record.

- Applies to: `after-t6/rp-221-symbolic-checks.md` (byte-identical at e5f633a17, blob sha256
  f38b0293dfc0183de3e23c77086f602c5a75b60248416c75eb5bde3e8f62093d) and its deviation 001 (commit 848405f37, blob
  sha256 0c08d1476cb04da9e0b65e98a5a8381ea390e6ab58c5939a068ee6db5ad66853).
- Findings from: `after-t6/check-rp208-222-deviations.md` (non-writer check, commit 90689f6ae, blob sha256
  c3d67b8504c1280277ee806b78f7d8aad9788b5185ed39975f1630e22bbe28f9), §3 and §4 (K-7).
- Precedence: where this note differs from deviation 001 or the protocol, this note governs. Neither is edited. Under
  deviation 001's X-1 rule this note's commit and blob sha256 go in the Report header.
- Written by a research writer agent who wrote neither the protocol, deviation 001 nor the check. Outcome-blind: no
  rulings file, cells file, MidiGenesis-out content, lane log, run folder or output was opened, and no held-out path was
  opened, listed or searched. Nothing was built, run or sent. 0 USD.

## 1. Fixes

### K-7 (minor): the MIDI-lane manifest must be the driver's own

Added to deviation 001's 221-3. The song set is read only from the MIDI lane driver's closing manifest exactly as the
driver wrote it: unedited, not re-sorted and not rebuilt by hand. The sha256 the lead sends must equal the sha256 the
driver recorded when it wrote the manifest, and the file at the named commit must hash to it. A manifest that fails
either test is refused, and every table that would read it is `not_run (manifest not the driver's own)`. The "first 48
in manifest order" rule of deviation 001 is unchanged and applies only to a manifest that passes.

## 2. Deadlines

| Item | Deadline |
|---|---|
| K-7 manifest check | before the first row of any table read from the manifest |

## 3. Disposition table

| Check item | Severity | Disposition | Where fixed |
|---|---|---|---|
| K-7 | minor | fixed: driver's own manifest, sha256 checked against the driver's record | §1, K-7 |

Counts: 1 item; 1 fixed; 0 deferred; 0 rejected. The check found no other item for RP-221.
