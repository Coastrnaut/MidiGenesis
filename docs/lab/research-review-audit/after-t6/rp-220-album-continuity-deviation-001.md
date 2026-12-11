# RP-220 deviation 001: red-team fixes, before any case ran

Date: 2026-12-10 (EST). Status: dated deviation note, written before any fixture existed and before any measure ran.
Doc-only research record.

- Applies to: `after-t6/rp-220-album-continuity.md`, first committed in b1e5f72cf and byte-identical at e5f633a17,
  blob sha256 83d9a2395ca852164e98d80a4065f6e964ac614e1bd66ecf5b56025f184758dd.
- Findings from: `after-t6/review-rp208-222.md` (non-writer review) at commit 06d7ba7b4, blob sha256
  62b56bb57a5c0032edf1fd980910ae2166b31dfba363fefee313cd2e1acfcd76, §7 (220-1..220-6) and §10 (X-1).
- Precedence: where this note and the protocol differ, this note governs. The protocol is not edited. A later change
  is deviation 002 under the protocol's version rule.
- Outcome-blind: the author did not open rulings-2026-12-10.md, any cells file, MidiGenesis-out, any lane log, any run
  folder or output, or any E31 or E32 result, and opened, listed or searched no held-out path. Nothing was built, run
  or sent. 0 USD.

## 1. Fixes

### 220-1 (major): the realised key field is named

A3's realised field is the key and mode returned by the released key-estimate command at its shipped setting, read
from the track's notes. The command is named, with its exact flags, in a dated line before any fixture runs. The
key-signature event is not read for A3. If no released key-estimate command exists at T6, A3 is `not_run (no released
key estimate)`; it never falls back to the key-signature event. FX-A3-F transposes the notes of one track up a whole
tone and leaves its key-signature event unchanged, so the fixture changes exactly the field A3 reads.

### 220-2 (major): A4 key relations listed and a second fail case

- Allowed key relations (closed list), from track i to track i+1: `same` (same tonic and mode); `relative` (major to
  the minor 3 semitones below, or minor to the major 3 semitones above); `dominant` (tonic 7 semitones above, same
  mode); `subdominant` (tonic 5 semitones above, same mode); `parallel` (same tonic, other mode). A declared relation
  outside this list is `not_applicable (not declared)` for the key part.
- The realised keys come from A3's field (220-1). If A3 is `not_run` or `invalid`, A4's key part is `not_run (A3 not
  valid)`, and A4 is read on its tempo part only, labelled so.
- Added fixture FX-A4-F2: every seam's tempo within its band; one seam declared `dominant` whose track i+1 is realised
  6 semitones above track i. Expected `violated`.
- A4 is valid only if FX-A4-P gives `holds` and both FX-A4-F and FX-A4-F2 give `violated`. The planted cases become 15; FX-A4-F2 and the
  FX-A3-F condition of 220-1 are asked of MG-1161 with the other cases (handoff, owner engineering lead), and until
  FX-A4-F2 exists A4 is `not_run (fixture missing)`.

### 220-3 (major): the H1 pair set

H1 checks two pair sets, reported separately and then summed:

1. Within an album: all unordered pairs of hooks of two different tracks of one album at one seed (n tracks give
   n(n-1)/2 pairs).
2. Across seeds: for each track of an album plan and arm, all unordered pairs of that track's hooks at different seeds.

A track's hook is the one E32's guard extracts for it. If the guard extracts several per track, every cross pair of
the two tracks' (or seeds') hooks is checked and the count of hooks per track is listed. FX-H1-P and FX-H1-F are scored
on the same two sets.

### 220-4 (major): album lists picked by a stated rule, not by the lead

Replaces "a hashed list the lead sends". The album input set is every recorded offline album of E31 listed in E31's
run manifest, in manifest order, one table per build and arm. The lead sends only the manifest's path, commit and
sha256; research takes every listed album, with no sampling and no choice. An entry whose path lies in a held-out
folder is skipped unopened and counted. Nothing is read before E31 and E32 have reported.

### 220-5 (minor): a track's realised tempo

A2's realised tempo is the tempo in force at the track's first note-on. The number of tempo events after it in the
track is reported beside the row, descriptive only.

### 220-6 (minor): approximate H1 interval

The H1 Wilson interval is labelled "approximate (pairs share tracks and seeds, so they are not independent)".

### X-1 (minor, cross-cutting): Report header commit rule

Replaces the header line "Protocol sha (research lead's commit of this file)". The header names: (1) the protocol
base, commit e5f633a17 with the protocol's blob sha256 above; (2) the commit that adds this note, with this note's
blob sha256; (3) every later dated deviation commit with its blob sha256. No edit to the protocol or to any deviation
note is allowed between the last of these commits and the first row; a later change is a new dated deviation committed
before the rows it governs, and rows already filled keep the versions they used.

## 2. Disposition table

| Finding | Severity | Disposition | Where fixed |
|---|---|---|---|
| 220-1 | major | fixed | §1, 220-1: released key estimate from notes; no fallback; FX-A3-F changes that field |
| 220-2 | major | fixed | §1, 220-2: five listed relations; FX-A4-F2 added |
| 220-3 | major | fixed | §1, 220-3: within-album and across-seed pair sets |
| 220-4 | major | fixed | §1, 220-4: every offline album in E31's manifest, in manifest order; the lead sends only path, commit and sha256 |
| 220-5 | minor | fixed | §1, 220-5 |
| 220-6 | minor | fixed | §1, 220-6 |
| X-1 | minor | fixed | §1, X-1 |

Counts: 6 findings (4 major, 2 minor) plus the shared X-1; 7 fixed; 0 deferred; 0 rejected.
