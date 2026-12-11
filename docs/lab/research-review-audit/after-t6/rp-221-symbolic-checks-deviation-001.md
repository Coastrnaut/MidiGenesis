# RP-221 deviation 001: red-team fixes, before any case ran

Date: 2026-12-10 (EST). Status: dated deviation note, written before any executor was bound, any fixture file existed
or any check ran. Doc-only research record.

- Applies to: `after-t6/rp-221-symbolic-checks.md`, first committed in b1e5f72cf and byte-identical at e5f633a17, blob
  sha256 f38b0293dfc0183de3e23c77086f602c5a75b60248416c75eb5bde3e8f62093d.
- Findings from: `after-t6/review-rp208-222.md` (non-writer review) at commit 06d7ba7b4, blob sha256
  62b56bb57a5c0032edf1fd980910ae2166b31dfba363fefee313cd2e1acfcd76, §8 (221-1..221-6) and §10 (X-1).
- Precedence: where this note and the protocol differ, this note governs. The protocol is not edited. A later change
  is deviation 002 under the protocol's rule 4.
- Outcome-blind: the author did not open rulings-2026-12-10.md, any cells file, MidiGenesis-out, any lane log, any run
  folder or output, and opened, listed or searched no held-out path. Nothing was built, run or sent. 0 USD.

## 1. Fixes

### 221-1 (major): the executor binding is committed before any fixture runs

Replaces rule 3's "Binding is the last edit before the commit" with:

1. The binding table (check, released command or metric with exact flags, output-to-label mapping, the declared-input
   field of 221-4) is committed as a dated deviation before any fixture is run through any command.
2. One binding per version. A check found `invalid` on its planted pair stays `invalid` under that version.
3. A rebinding is a new dated version, committed before it runs, that reports the failed binding, its fixture
   results and the reason for the new one. The first binding's result is always reported.
4. Trying commands or mappings on a fixture before the binding commit is not allowed; any such try, if it happens, is
   reported and the affected check is `invalid (binding tried before commit)`.

### 221-2 (major): input form per fixture

| Check | Level | Form of both P and F fixtures |
|---|---|---|
| S01, S02, S03, S05, S06, S07, S08 | event | raw event file (Standard MIDI File) written straight from the listed events, not through the MGL exporter |
| S04, S09, S10, S11, S12 | score | MGL score |

Raw event files come from the MG fixture step (or a released, documented command that writes events unchanged);
research writes no code for them. Before any check runs, an independent read of each raw file (the fixture step's
event dump or the released binary's documented MIDI read) shows that the planted event is present as listed; a file
without it is remade, never scored. If no path can write raw event files, the event-level checks are `not_run (no raw
fixture path)` (blocker: the fixture step, owner engineering lead).

### 221-3 (major): songs picked by a stated rule, not by the lead

Replaces rule 6's "the lead's hashed list". The song set is every song listed in the MIDI lane's closing manifest, for
each build and lane, in manifest order. The lead sends only the manifest's path, commit and sha256; research takes
every listed song in that order, with no sampling and no choice. A song whose path lies in a held-out folder is
skipped unopened and counted. If one table would hold more than 48 songs, the first 48 in manifest order are used and
the rest are counted, not checked.

### 221-4 (minor): where declared inputs are read

The binding (221-1) names, for each declared input (song end tick, drum map, track range, key and scale-only role,
leap limit and monophonic flag, lock set), the exact MGL plan field it is read from. For score fixtures the same field
is written in the fixture's MGL. For raw event fixtures, which have no plan, the declared values are in a sidecar text
file `<fixture>.declared.txt`, hashed with the fixture. For songs only the MGL plan field is read: a song without it is
`not_applicable (not declared)`, and research never writes a sidecar for a song.

### 221-5 (minor): S04 on the score only

S04 runs on the MGL score only, never on an event file. If the executor accepts velocity 0 (for example by converting
the note to a note-off) instead of rejecting it, S04-F's observed label is `pass`, and S04 is `invalid` under rule 2.

### 221-6 (minor): bar starts from the meter map

For S07, bar starts are computed from the declared meter map: the meter at tick 0 and every meter event after it, each
bar lasting its meter's length in ticks at 480 ticks per quarter. Tick 0 is always a bar start.

### X-1 (minor, cross-cutting): Report header commit rule

Replaces §4's "List sha (research lead commit)". The header names: (1) the protocol base, commit e5f633a17 with the
protocol's blob sha256 above; (2) the commit that adds this note, with this note's blob sha256; (3) the binding commit
of 221-1 and every later dated deviation commit, each with its blob sha256. No edit to any of these files is allowed
between the last of these commits and the first row; a later change is a new dated deviation committed before the
rows it governs, and rows already filled keep the versions they used.

## 2. Disposition table

| Finding | Severity | Disposition | Where fixed |
|---|---|---|---|
| 221-1 | major | fixed | §1, 221-1: binding committed before any fixture runs; one binding per version; rebinding reports the failed one |
| 221-2 | major | fixed (forms fixed now; raw event files depend on the fixture step, owner engineering lead) | §1, 221-2 |
| 221-3 | major | fixed | §1, 221-3: every song in the closing manifest, in manifest order; the lead sends only path, commit and sha256 |
| 221-4 | minor | fixed | §1, 221-4 |
| 221-5 | minor | fixed | §1, 221-5 |
| 221-6 | minor | fixed | §1, 221-6 |
| X-1 | minor | fixed | §1, X-1 |

Counts: 6 findings (3 major, 3 minor) plus the shared X-1; 7 fixed; 0 deferred; 0 rejected.
