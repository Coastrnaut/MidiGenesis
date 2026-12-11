# RP-220 deviation 002: check fixes, before any case ran

Date: 2026-12-10 (EST). Status: dated deviation note, written before any fixture existed and before any measure ran.
Doc-only research record.

- Applies to: `after-t6/rp-220-album-continuity.md` (byte-identical at e5f633a17, blob sha256
  83d9a2395ca852164e98d80a4065f6e964ac614e1bd66ecf5b56025f184758dd) and its deviation 001 (commit 848405f37, blob
  sha256 15ff3125498ca77cfc19252ff8346e0b3f127b78a93b58019eb24f6f8141cf19).
- Findings from: `after-t6/check-rp208-222-deviations.md` (non-writer check, commit 90689f6ae, blob sha256
  c3d67b8504c1280277ee806b78f7d8aad9788b5185ed39975f1630e22bbe28f9), §1.2, §3 and §4 (K-1, K-2, the manifest addition of
  K-7 as it applies here, and the A3 report note).
- Precedence: where this note differs from deviation 001 or the protocol, this note governs. Neither is edited. Under
  deviation 001's X-1 rule this note's commit and blob sha256 go in the Report header.
- Written by a research writer agent who wrote neither the protocol, deviation 001 nor the check. Outcome-blind: no
  rulings file, cells file, MidiGenesis-out content, lane log, run folder or output, or E31 or E32 result was opened, and
  no held-out path was opened, listed or searched. Nothing was built, run or sent. 0 USD.

## 1. Fixes

### K-1 (required): a seam with no declared key relation

Replaces deviation 001's sentence "A declared relation outside this list is `not_applicable (not declared)` for the key
part", which named the wrong case and gave a declared relation a "not declared" label.

- A seam that declares a tempo band but no key relation has its key part recorded `undeclared`. That is neither `holds`
  nor `violated`, and it is not counted in the k or the n of the key part. The seam is read on its tempo part alone, and
  its row says so ("tempo part only; key relation undeclared").
- A seam that declares a key relation but no tempo band is read on its key part alone in the same way, with its tempo
  part `undeclared`. (Writer's addition, the same rule the other way round; flagged for the non-writer check.)
- A seam that declares neither stays `not_applicable (not declared)`, as the protocol says.
- A declared relation outside the closed list of five is `not_run (relation not in list)` for the key part. It is
  never `not_applicable (not declared)`, because it was declared.
- `undeclared` is added to the protocol's row labels for the parts of A4 only.

### K-2 (minor): A4 validity when A3 is not valid, and when FX-A4-F2 is missing

A4 has two parts, and each part's validity rests only on the fixtures it can read:

| Part | Valid when | Otherwise |
|---|---|---|
| tempo part | FX-A4-P gives `holds` on its tempo part and FX-A4-F gives `violated` | `invalid (fixture check failed)`; the tempo part is not read on any album |
| key part | A3 is `valid`, FX-A4-P gives `holds` on its key part and FX-A4-F2 gives `violated` | `not_run (A3 not valid)` when A3 is `not_run` or `invalid`; `not_run (fixture missing)` while FX-A4-F2 does not exist; `invalid (fixture check failed)` when a fixture gives the wrong label |

- This replaces deviation 001's "A4 is valid only if FX-A4-P gives `holds` and both FX-A4-F and FX-A4-F2 give
  `violated`", which could not hold when A3 is not valid, because FX-A4-F2 needs A3's field.
- It also replaces deviation 001's "until FX-A4-F2 exists A4 is `not_run (fixture missing)`": only the key part waits on
  FX-A4-F2; the tempo part does not need it. (Writer's change, with that reason; flagged for the non-writer check.)
- The Report gives the two parts' statuses separately on the "Measure status" line (A4 tempo, A4 key).

### 220-2 disposition wording (minor, from §1.2)

Deviation 001 marked 220-2 "fixed" and counted "0 deferred", but FX-A4-F2 waits on MG-1161. The corrected disposition
is "fixed (fixture FX-A4-F2 deferred to MG-1161, owner engineering lead)", and deviation 001's counts read: 7 fixed, 1
of them with a deferred fixture step; 0 rejected. The table below records it; deviation 001 is not edited.

### K-7 as it applies here (minor): the E31 manifest must be the runner's own

Added to deviation 001's 220-4. The album input set is read only from E31's run manifest exactly as E31's runner wrote
it: unedited, not re-sorted and not rebuilt by hand. The sha256 the lead sends must equal the sha256 the runner recorded
when it wrote the manifest, and the file at the named commit must hash to it. A manifest that fails either test is
refused, and its tables are `not_run (manifest not the runner's own)`.

### A3 report note (from §3 of the check)

Key estimators confuse relative keys (C major and A minor) and parallel keys (C major and C minor). An exact A3 rule on
real albums may therefore show violations caused by the estimator. The Report describes each A3 or A4 key violation
that is a relative or parallel confusion as such, in its own count, and still reports it as `violated`. It is never
explained away or relabelled.

## 2. Deadlines

| Item | Deadline |
|---|---|
| K-1, K-2 rules | in force now; before any A4 fixture runs |
| FX-A4-F2 | from MG-1161 (owner engineering lead); the key part of A4 stays `not_run (fixture missing)` until it exists |
| E31 manifest provenance check | before the first row of any table read from it |

## 3. Disposition table

| Check item | Severity | Disposition | Where fixed |
|---|---|---|---|
| K-1 | required | fixed: `undeclared` key part, not counted; out-of-list relation `not_run (relation not in list)` | §1, K-1 |
| K-2 | minor | fixed: A4 split into a tempo part and a key part, each with its own validity | §1, K-2 |
| 220-2 wording | minor | fixed: "fixed (fixture deferred to MG-1161, owner engineering lead)" | §1, 220-2 disposition wording |
| K-7 (manifest, as applied to E31) | minor | fixed | §1, K-7 |
| A3 estimator note | note | added as a Report rule | §1, A3 report note |

Counts: 5 items; 5 fixed (1 waits on the MG-1161 fixture, named above); 0 rejected. Writer's choices flagged for a
non-writer check: the tempo-side `undeclared` rule (K-1) and the split of A4's validity so the tempo part does not wait
on FX-A4-F2 (K-2).
