# Feature Specification: Reference theory checkers follow-up (MG-875)

**Feature Branch**: `feat/mg-875-reference-v2`

**Created**: 2026-12-06

**Status**: Draft

**Input**: Round 6 entry "MG-875 — Reference theory checkers follow-up (MG-728 red-team follow-up)" in
docs/lab/engineering/autocreator.md: the reference-side follow-through under MG-728's reference maintenance rule
(specs/728-mg-728-reference-theory-checkers-built-from-the-frozen/contracts/reference-cli.md). Lead brief: (1) the
clean-room scan also refuses `..` path segments that escape the reference folder; (2) the reference moves to MG-874's
definitions version 2 with a reference version bump and a protocol change-log entry, version 1 kept; (3) the
known-fixture notes drop the MG-725 fixture defects that MG-874 fixed; (4) every MG-728 dispositions row deferred to
MG-875 gets a fixed or rejected disposition; (5) the protocol's Frozen hashes block is regenerated.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Independence scan closes the `..` escape (Priority: P1)

The lead (and the E51 analysis) relies on the clean-room scan of the frozen check to prove that the reference reads no
other experiment code. Today a path such as `scripts/experiments/theory_reference/../corpus.py` names another
experiments file while passing the "own folder" allowance. After this feature the scan reports it.

**Why this priority**: it is a hole in the B5 independence guard that every later reference version depends on.

**Independent Test**: `python -I scripts/experiments/theory_reference/test_theory_reference.py frozen` plants such a
path in a temporary copy and expects it reported; the existing planted cases still behave as before.

**Acceptance Scenarios**:

1. **Given** a copy of the reference folder whose `theory_reference.py` names
   `scripts/experiments/theory_reference/../corpus.py`, **When** the scan runs on the copy, **Then** it reports a
   problem naming the escaping path.
2. **Given** a copy that names only `scripts/experiments/theory_reference/x.py`, **When** the scan runs, **Then** it
   reports nothing (the own folder stays allowed).
3. **Given** the planted forbidden path, network import and other experiments path of MG-728, **When** the scan runs,
   **Then** each is still reported.

---

### User Story 2 - Reference version 2 runs on definitions version 2 (Priority: P1)

E51 and the product checkers that implement definitions version 2 need a second, independently written implementation
of the version 2 rules. After this feature `theory_reference.py check NOTES.json --definitions 2` applies version 2
(C1-C13 of theory-definitions-v2.md) and reports `definitions_sha256` = the version 2 sha256; without the option, or
with `--definitions 1`, the output is byte-identical to reference version 1.

**Why this priority**: it is the acceptance line of the MG-875 entry.

**Independent Test**: `test_theory_reference.py dev` scores the 158 version 2 development passages with version 2 and
the 415 version 1 passages with version 1, 0 unadjudicated mismatches; `selftest` checks the version 2 rule cases
typed from the version 2 text.

**Acceptance Scenarios**:

1. **Given** the 158 version 2 labels, **When** `dev` runs, **Then** every scored rule, worked example and rule-level
   not-applicable dict agrees (0 mismatches outside the known-label-defects list) and the per-rule counts are printed.
2. **Given** the 415 version 1 labels, **When** `dev` runs, **Then** the version 1 counts of MG-728 are unchanged
   (0 mismatches, 415 passages).
3. **Given** any version 1 development note list, **When** `check` runs with no `--definitions` option, **Then** the
   output bytes equal reference version 1's output (recorded as evidence over all 415 passages).
4. **Given** the version 2 cases (held leading tone, prepared seventh, ornamented resolution, crossed whole note,
   diminished-to-perfect fifth, pop melody severity, a polyphonic pad track, performed MIDI), **When** `selftest`
   runs, **Then** each gives the finding the version 2 text states.

---

### User Story 3 - Fixture notes and dispositions are current (Priority: P2)

A reader of the reference's known-fixture notes and of MG-728's dispositions sees only open items.

**Why this priority**: bookkeeping that keeps the audit trail honest; no verdict changes.

**Independent Test**: `dev` prints the number of fixture notes; a reviewer reads the dispositions table.

**Acceptance Scenarios**:

1. **Given** MG-874 fixed the we-10c `bass_pc` (C3) and the 12 doubly listed `hn.cadence_*` labels (C2), **When**
   `dev` runs, **Then** the version 2 notes list neither (they stay recorded for the version 1 fixtures, whose files
   are frozen and still carry the defects).
2. **Given** MG-728's dispositions table, **When** `mg728-dispositions-check.md` is read, **Then** every row of the
   table is listed with whether it was deferred to MG-875, and every deferred row has `fixed` or `rejected` with
   evidence.

---

### User Story 4 - Frozen set re-pinned (Priority: P2)

**Independent Test**: `frozen` reports 0 problems against the regenerated block; the protocol records the version 1
set hash a317540b... as reference version 1 and the new set as reference version 2.

**Acceptance Scenarios**:

1. **Given** the changed files, **When** `hashes` is run and its output replaces the Frozen hashes block, **Then**
   `frozen` prints `theory reference frozen: OK`.

### Edge Cases

- A version 2 passage with overlapping notes in one voice (a polyphonic pad track): version 2 separates it (sep/1);
  version 1 still refuses it with exit 5.
- Performed MIDI (`--performed`, version 2 only): onsets and ends are snapped by pre/1; a note still off the grid makes
  findings located on it diagnostics, not verdicts.
- A tendency tone whose voice rests at tc - 1: nothing is checked (RD-V2-3).
- A rest inside a spacing or crossing run: not an element of E(i, j), the run continues (V12; version 1 already).
- A crossing of one onset that lasts a beat or more is a finding under V6 (version 2) but not under D1 (version 1).
- `--definitions 2` with `--profile as`: unchanged from version 1 (`profile_status: unverified`; MG-876 owns `as`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The clean-room scan MUST refuse any path in the reference files that starts with the reference folder
  prefix and contains a `..` segment (`/../` or a trailing `/..`), reporting the file and the path; the self-test of
  `frozen` MUST plant `scripts/experiments/theory_reference/../corpus.py` and expect the report.
- **FR-002**: The `check` command MUST accept `--definitions 1|2` (default 1). Version 1 output MUST stay byte-identical
  to reference version 1 (all 415 version 1 development passages compared before and after).
- **FR-003**: With `--definitions 2` every finding and the result MUST carry the version 2 sha256
  `202eeebd3eed9754cdf9ac4f4ea516669e3fd41d6cd655d8864bad4d50ab4760` and the result MUST carry
  `"definitions_version": 2`; version 1 results carry no new field.
- **FR-004**: Version 2 MUST implement each change of theory-definitions-v2.md that changes a verdict or a report:
  V5 (the note sounding at tc - 1), V6 (crossing persistence and `persistence_ticks`), V7 (sep/1 and the pop
  severities), V8 (ornamented resolution and a tendency tone left inside the span), V11 (`vl.dim_to_perfect_fifth`),
  V13 (pre/1 under `--performed`); V1, V9, V12 MUST hold (they state version 1 behaviour); V2, V3, V4, V10 are label or
  fixture changes and MUST be honoured by the dev scoring.
- **FR-005**: `dev` MUST score the version 2 fixture set (manifest `mg.theory.fixture_manifest/2`, 158 passages) with
  version 2: worked examples by their checker family (V2), hard negatives by `expected` then `expected_absent`, new
  passages by `scored_rules` only, and the rule-level not-applicable dict for every rule passage. It MUST still score
  the 415 version 1 passages with version 1. Pass = 0 mismatches outside `KNOWN_LABEL_DEFECTS`.
- **FR-006**: Every version 2 mismatch that is decided against the label MUST appear in `KNOWN_LABEL_DEFECTS` with its
  deciding version 2 or version 1 sentence and an adjudication row in the protocol; no row is decided by "matches the
  label" alone.
- **FR-007**: The known-fixture notes MUST no longer list, for the version 2 fixtures, the we-10c `bass_pc` defect and
  the doubly listed `hn.cadence_*` labels; they MAY remain as version 1 notes because the version 1 files are frozen
  and still carry them, marked "fixed in version 2 (MG-874 C2/C3)".
- **FR-008**: `selftest` MUST add version 2 cases typed from the version 2 text (not copied from the fixtures): at
  least V5 (held leading tone, prepared seventh resolved and unresolved), V6 (whole-note and re-struck crossing equal,
  one quarter at one onset under a beat a negative), V7 (sep/1 split and the info severity on M), V8 (retardation,
  suspension, appoggiatura, passing away), V11 (similar and contrary), V13 (snap, bridge, off-grid diagnostic); the
  version 1 cases MUST keep passing under version 1.
- **FR-009**: The protocol MUST gain a section "Reference version 2 (MG-875)" holding: the version list (v1 set
  `a317540b...`, v2 set), the change-log rows (quoted definitions sentence, rule, files, reason) for every change, the
  reading decisions RD-V2-n, the dev counts of version 2, the opened-file list of this feature and the statement that
  no product checker source was opened.
- **FR-010**: Every row of MG-728's redteam-dispositions.md deferred to MG-875 MUST get a `fixed` or `rejected`
  disposition with evidence, recorded in this feature's `mg728-dispositions-check.md` and protocol section 12. MG-728's
  spec directory is frozen at its gate (CTest `governance.r6_spec_frozen_at_gate`, FROZEN-DRIFT), so its file is not
  edited; when no row is deferred, the record says so row by row.
- **FR-011**: The protocol's Frozen hashes block MUST be the output of `test_theory_reference.py hashes` after the
  last change of the two files, and `frozen` MUST pass.
- **FR-012**: Independence (B5): this feature reads only the MG-728 contract and protocol, theory definitions v1 and
  v2, the fixture files and manifests, the MG-874 spec text and the MG-875 entry. It MUST NOT open src/**, include/**,
  tests/r6/theory/*.cpp or any product checker. No new Python file; standard library only; run with `python -I`.
- **FR-013**: Offline: no network, no provider, 0 USD; no user paths or personal data in any committed file.
- **FR-014**: Evidence: each of the three modes and the version 1 byte-identity comparison is run once on the final
  revision and logged under `.autonomy/evidence/MG-875/` (one log per command plus `evidence.md` listing command,
  exit code, log sha256 and revision); each mode finishes well inside the CTest TIMEOUT of 300 s.

### Reading decisions (version 2)

- **RD-V2-1** (V5 + V8 item 2): n is the note sounding at tc - 1 when its pitch class is the tendency pitch class;
  otherwise, when the voice sounds at tc - 1, n is the voice's last note of that pitch class with onset in [ta, tc)
  that is followed by another note before tc.
- **RD-V2-2** (V8 item 1): walking the voice's notes after n in order, a re-strike of n.pitch is skipped; a note of a
  resolution pitch with onset in [tc, tc + 480] resolves when at most one other note lies between and that note is a
  non-chord tone; any other note counts as a note between; a second note between, or no resolution note by
  tc + 480, is unresolved. The evidence `resolution` is the resolving pitch, else the first different pitch with onset
  in [tc, tc + 480], else null.
- **RD-V2-3**: a voice that rests at tc - 1 is not checked at tc (TD 9 step 2 by analogy: the line ended before the
  change). Step 2 (a rest in [tc, end) ends the line) is unchanged.
- **RD-V2-4**: a non-chord tone is a note whose pitch class is not in the pitch classes of the span sounding at its
  onset; an unknown span or no span has no pitch classes.
- **RD-V2-5** (V6): persistence runs from the run's first inverted onset to the first later time (any onset or note
  end of either voice) at which the pair is not inverted or either voice is silent; a run is a finding when it has at
  least two elements or persistence >= 480. The evidence of every crossing finding adds `persistence_ticks`.
- **RD-V2-6** (V7): a pop passage is one whose first voice is named `M`. A voice with overlapping notes is separated
  (sep/1): each note's line is its pitch rank (highest first) among the voice's notes sounding at its onset; within a
  line a note ends where the line's next note begins. Lines are named `<voice>.<k>` and take the track's place in role
  order; `tracks` holds the source track index; every finding involving a line has `separation: "sep/1"` in its
  evidence. On pop passages spacing and crossing on the pair (M, C1) and the leading-tone rule on M have severity info.
- **RD-V2-7** (V13): pre/1 is applied only when the caller declares performed input (`--performed`); the result
  records `"preprocessing": "pre/1"`. Snapping uses grid points k * 120 and k * 80 within 30 ticks, nearest first,
  120 grid on a tie; a note whose snapped end is not after its onset keeps one grid step; a rest shorter than 120 ticks
  between two notes of a voice is bridged by extending the earlier note. A note whose onset or end stays off both grids
  is listed in `diagnostics`; findings located at its onset move from `findings` to `diagnostics`. `--performed`
  with version 1 is a usage error (exit 2): version 1 has no preprocessing step.
- **RD-V2-8** (V11): `vl.dim_to_perfect_fifth` uses the pair transitions of TD 2 on every pair; class 6 at t1, class 7
  at t2, motion similar (non-parallel, as the classes differ); evidence as TD 3 plus `motion: "similar"`; it is never
  rule-level not applicable.

### Key Entities

- **Reference version**: number, definitions version and sha256, frozen set hash, change-log rows.
- **Known label defect**: passage id, deciding sentence, adjudication row.
- **Fixture note**: a defect recorded but still scored; per fixture version.

## Success Criteria *(mandatory)*

- **SC-001**: The scan reports 1 of 1 planted `..` escape and 0 problems on the real folder.
- **SC-002**: 158 of 158 version 2 development passages scored with 0 unadjudicated mismatches; 415 of 415 version 1
  passages with 0 mismatches.
- **SC-003**: Version 1 output byte-identical on 415 of 415 version 1 note lists.
- **SC-004**: Every version 2 change that alters a verdict (V5, V6, V7, V8, V11, V13) has at least one selftest case.
- **SC-005**: 0 rows of MG-728's dispositions remain deferred to MG-875 without a fixed or rejected disposition.
- **SC-006**: The three CTest-registered commands print `theory reference selftest: OK`, `theory reference: OK` and
  `theory reference frozen: OK`.

## Clarifications

### Session 2026-12-06

(recorded by the feature agent; no question was put to a person; each answer is a reversible lead decision)

- Q: Which definitions version does `check` use when the caller names none? → A: version 1 (byte-identical to
  reference version 1), because the MG-742 oracle test and E51's pre-registered v1 agreement call `check` without an
  option; version 2 is `--definitions 2` (FR-002).
- Q: When a version 2 label and the version 2 text disagree on a passage, which decides? → A: the definitions text;
  the passage goes to `KNOWN_LABEL_DEFECTS` with the quoted sentence and a protocol adjudication row, and the defect
  is handed to a definitions/fixtures follow-up (MG-874's successor id); the label files are never edited here
  (FR-006).
- Q: Do the version 1 known-fixture notes (we-10c, `hn.cadence_*`) disappear entirely? → A: no; they are removed from
  the version 2 notes (MG-874 fixed them) and stay listed for the version 1 fixtures, marked "fixed in version 2",
  because the frozen version 1 files still carry the defects and version 1 is still scored (FR-007).
- Q: Do the MG-728 selftest cases that version 2 reverses (a leading tone begun before the dominant span and held, a
  leading tone held across V -> V7) stay? → A: yes, under version 1; version 2 gets its own cases with the version 2
  outcome (FR-008).
- Q: Is pre/1 applied to every version 2 input? → A: no, only to input declared performed (`--performed`), because
  V13 says "before the definitions apply to performed or humanised MIDI" and TD 2 keeps quantised input as the scope
  (RD-V2-7).

## Assumptions

- Reversible lead decision: `--definitions` defaults to 1 so every existing caller (the MG-742 oracle test calls
  `check`) keeps byte-identical output; version 2 is opt-in until the product checkers implement version 2.
- The 415 version 1 passages stay scored with version 1 (theory-definitions-v2.md V2: "the other version 1 rule
  passages stay version 1 fixtures and are scored with version 1").
- MG-874 is merged on main (fixtures-v2 present); MG-876 owns the `as` profile, unchanged here.
- No CMake change is needed: the three CTest entries call the same commands.
