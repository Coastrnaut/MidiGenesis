# RP-218 deviation 002: check fixes, before any case ran

Date: 2026-12-10 (EST). Status: dated deviation note, written before any fixture file was made and before any host step
or comparison ran. Doc-only research record.

- Applies to: `after-t6/rp-218-reaper-comparisons.md` (byte-identical at e5f633a17, blob sha256
  e6366634e05b2818efe6ac7fedfc02cbcb897bec3bbdf80111824cc1ad7eb6c7) and its deviation 001 (commit 848405f37, blob
  sha256 bf12723f11a389877c73f8489183fd056ee9512c0106bd276b07116aa0cedb57).
- Findings from: `after-t6/check-rp208-222-deviations.md` (non-writer check, commit 90689f6ae, blob sha256
  c3d67b8504c1280277ee806b78f7d8aad9788b5185ed39975f1630e22bbe28f9), §3 and §4 (K-3 and K-7).
- Precedence: where this note differs from deviation 001 or the protocol, this note governs. Neither is edited. Under
  deviation 001's X-1 rule this note's commit and blob sha256 go in the Report header.
- Written by a research writer agent who wrote neither the protocol, deviation 001 nor the check. Outcome-blind: no
  rulings file, cells file, MidiGenesis-out content, lane log, run folder or output, or receipt was opened, and no
  held-out path was opened, listed or searched. Nothing was built, installed, run or sent. 0 USD.

## 1. Fixes

### K-3 (minor): one named independent read, and export defects checked before host rounding

Replaces deviation 001's 218-2 cause list.

- **The independent read** of an exported file is the MG-1156 receipt's own event dump. Only when a receipt has no
  event dump is it the released binary's `studio smf dump --input <file> --json` (MG-917). The read used is recorded per
  row. No other read is used, and the choice is never made after a row's result is seen.
- **Cause order** for each `mismatch` (the first that applies is the cause):
  1. receipt defect: any receipt hash (script, input or output) fails to verify;
  2. export defect: the independent read of the exported file differs from the fixture's source events;
  3. host rounding: every difference is within 1 tick after rescaling to the export's ticks per quarter, or within
     1 ms on the tempo map, or is a non-integer tick after rescaling;
  4. host import setting: an import setting recorded in the receipt explains every difference;
  5. unknown.
- Moving the export check before host rounding means host rounding is assigned only when the independent read of the
  export matches the source events, as the check asked. A real 1-tick export defect is therefore filed as an export
  defect, not as host rounding.
- The second-reader rule of deviation 001 is unchanged.

### K-7 (minor): the MIDI-lane manifest must be the driver's own

Added to deviation 001's 218-4. The derivative input set is read only from the MIDI lane driver's closing manifest
exactly as the driver wrote it: unedited, not re-sorted and not rebuilt by hand. The sha256 the lead sends must equal
the sha256 the driver recorded when it wrote the manifest, and the file at the named commit must hash to it. A manifest
that fails either test is refused, and every table that would read it is `not_run (manifest not the driver's own)`.

## 2. Deadlines

| Item | Deadline |
|---|---|
| K-3 read and cause order | in force now; before the first row |
| K-7 manifest check | before the first row of any table read from the manifest |

## 3. Disposition table

| Check item | Severity | Disposition | Where fixed |
|---|---|---|---|
| K-3 | minor | fixed: MG-1156 event dump first, released `studio smf dump` only without one; export defect checked before host rounding | §1, K-3 |
| K-7 | minor | fixed: driver's own manifest, sha256 checked against the driver's record | §1, K-7 |

Counts: 2 items; 2 fixed; 0 deferred; 0 rejected.
