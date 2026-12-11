# RP-218 deviation 001: red-team fixes, before any case ran

Date: 2026-12-10 (EST). Status: dated deviation note, written before any fixture file was made and before any host
step or comparison ran. Doc-only research record.

- Applies to: `after-t6/rp-218-reaper-comparisons.md`, first committed in b1e5f72cf and byte-identical at e5f633a17
  (the commit whose message says "protocols fixed at this commit"), blob sha256
  e6366634e05b2818efe6ac7fedfc02cbcb897bec3bbdf80111824cc1ad7eb6c7.
- Findings from: `after-t6/review-rp208-222.md` (non-writer review) at commit 06d7ba7b4, blob sha256
  62b56bb57a5c0032edf1fd980910ae2166b31dfba363fefee313cd2e1acfcd76, §5 (218-1..218-7) and §10 (X-1).
- Precedence: where this note and the protocol differ, this note governs. The protocol is not edited. A later change
  is deviation 002 under the protocol's version rule.
- Outcome-blind: the author did not open rulings-2026-12-10.md, any cells file, MidiGenesis-out, any lane log, any run
  folder or output, or any receipt, and opened, listed or searched no held-out path. Nothing was built, installed, run
  or sent. 0 USD.

## 1. Fixes

### 218-1 (major): planted-mismatch controls

Added to §1 and §3. Each comparison C1-C5 gets one control that compares a real host readback with a reference table
research has altered on purpose. The controls need no extra host step and no manual step.

| Control | Comparison | Readback used | Altered reference | Expected |
|---|---|---|---|---|
| M1 | C1 | F01 | F01's source events with the 5th note's onset moved 1 tick later | `mismatch` |
| M2 | C2 | F03 | F03's tempo map with the 140 bpm change set to 141 bpm (bar lines after it move by about 12 ms per bar) | `mismatch` |
| M3 | C3 | F04 | F04's meter events with 7/8 replaced by 6/8 | `mismatch` |
| M4 | C4 | F02 | F02's track list with tracks 2 and 3 swapped in order | `mismatch` |
| M5 | C5 | F01 | F01's song end with the last note ending 1 tick later | `mismatch` |

A comparison is valid on a host build only if its control gives `mismatch` there. If the control gives `match`, every
row of that comparison on that build (including its C8 rows) is `invalid (control gave match)` and is not read. The
control rows appear in the Report before the fixture rows.

### 218-2 (major): pre-fixed cause order

Replaces "chosen" causes with a fixed order. For each `mismatch`, the first cause in this list that applies is the
cause:

1. receipt defect: any receipt hash (script, input or output) fails to verify;
2. host rounding: every difference is within 1 tick after rescaling to the export's ticks per quarter, or within 1 ms
   on the tempo map, or is a non-integer tick after rescaling (218-5);
3. host import setting: an import setting recorded in the receipt explains every difference;
4. export defect: an independent read of the exported file (the released binary's documented MIDI read command, or
   the MG-1156 receipt's own event dump) differs from the fixture's source events;
5. unknown.

A second research reader, who did not assign the first cause, confirms each cause from the receipt files. If the two
readers disagree, the cause is `unknown` and both readings are listed.

### 218-3 (major): C6 and C7 without fixtures

C6 (take lanes) and C7 (stem set) are `not_run (no fixture)` until a dated deviation defines their fixtures from the
MG-1157 and MG-1158 fixture contracts, before any C6 or C7 row runs. Blockers: MG-1157 and MG-1158 (owner: engineering
lead for the contracts; research lead for the dated deviation).

### 218-4 (major): MIDI-lane songs picked by a stated rule, not by the lead

Replaces "a named, hashed list the lead sends". The derivative input set is every song listed in the MIDI lane's
closing manifest, for each build (frozen, optimised) and each T2 cell, in manifest order. The lead sends only the
manifest's path, commit and sha256; research takes every listed song in that order, with no sampling and no choice. A
song whose path lies in a held-out folder is skipped unopened and counted. If one table would hold more than 48 songs,
the first 48 in manifest order are used and the rest are counted, not compared.

### 218-5 (minor): scope and fixture details

- Fixture set per comparison: C1-C5 use F01-F06; C8 is C1-C5 on F07-F12; C6 and C7 as 218-3.
- F05 exact values: one track, 120 bpm, 4/4, 480 ticks per quarter, channel 1. Six notes at bar starts:
  pitch 60 at tick 0 (velocity 1, duration 1 tick); 62 at 1920 (velocity 2, duration 2); 64 at 3840 (velocity 63,
  duration 240); 65 at 5760 (velocity 64, duration 480); 67 at 7680 (velocity 126, duration 1920); 69 at 9600
  (velocity 127, duration 7680, four bars). Song end tick 17280.
- F12: one size, 64 tracks of 32 bars each, 120 bpm, 4/4; track k (1..64) is named "T" plus its two-digit number,
  plays one quarter note per beat at pitch 35 + k, on channels 1-16 in turn with channel 10 skipped. If the MG-1156
  fixture step cannot make it, F12 is `not_run (fixture unsupported)`; no other size is substituted.
- Rescaling rule: readback ticks are rescaled to the export's ticks per quarter (tick x export ppq / readback ppq). A
  non-integer result is a `mismatch` with cause host rounding (218-2 order).
- F11's reference is its source event table (the events written with running status); C1 compares the readback with
  that table.

### 218-6 (minor): host crash and partial run

A step that crashes the host is `not_run (host failure)` and is retried once with the same script and input. If the
retry crashes too, the row stays `not_run (host failure)`. Rows already run stand; a partial run reports the rows run
and lists the rest with their reasons.

### 218-7 (minor): expectations for the stress fixtures

For F07-F10 (overlap, zero length, tempo and meter at one tick, events after end) there is no expected outcome: the
label is recorded, described, and not counted as a finding about the export or the host. F11 and F12 are expected to
`match`, as C1-C5.

### X-1 (minor, cross-cutting): Report header commit rule

Replaces the header line "List sha (research lead's commit of this file)". The header names: (1) the protocol base,
commit e5f633a17 with the protocol's blob sha256 above; (2) the commit that adds this note, with this note's blob
sha256; (3) every later dated deviation commit with its blob sha256. No edit to the protocol or to any deviation note
is allowed between the last of these commits and the first row; a later change is a new dated deviation committed
before the rows it governs, and rows already filled keep the versions they used. Research re-checks each blob sha256
before the first row.

## 2. Disposition table

| Finding | Severity | Disposition | Where fixed |
|---|---|---|---|
| 218-1 | major | fixed | §1, 218-1: controls M1-M5, each must give `mismatch` |
| 218-2 | major | fixed | §1, 218-2: pre-fixed cause order and a second reader |
| 218-3 | major | fixed (C6, C7 `not_run (no fixture)`); fixtures deferred, blockers MG-1157 and MG-1158, owner engineering lead (contracts) and research lead (deviation) | §1, 218-3 |
| 218-4 | major | fixed | §1, 218-4: every song in the closing manifest, in manifest order; the lead sends only path, commit and sha256 |
| 218-5 | minor | fixed | §1, 218-5 |
| 218-6 | minor | fixed | §1, 218-6 |
| 218-7 | minor | fixed | §1, 218-7 |
| X-1 | minor | fixed | §1, X-1 |

Counts: 7 findings (4 major, 3 minor) plus the shared X-1; 8 fixed (1 with a deferred fixture step); 0 rejected.
