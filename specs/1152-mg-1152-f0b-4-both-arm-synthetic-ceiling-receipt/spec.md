# Feature Specification: F0b-4 both-arm synthetic ceiling receipt

**Feature Branch**: `round8/specs` (spec folder `specs/1152-mg-1152-f0b-4-both-arm-synthetic-ceiling-receipt`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1152 (allocated in 155f0642d from the engineering allocation draft, steer.md 844e3741f §8 B1 item 1;
research table row B1; priority P1; batch S1). Scope as drafted: "0 USD mock receipt at one ceiling for both arms;
denominator and domain committed before pricing; G1 rule (at most 4 of 40 paths stop on the ceiling in each arm).
Feeds B1 item 1 (RT-reviewed). Guard: execution (not specify) pauses in quiet windows (E06/E13/E29/E41/E46/E49) and
never touches the frozen bin-root." Acceptance as drafted: `mg_evidence f0b4-receipt --mock` exits 0 with spy = 0;
receipt JSON has per-arm cap-stop counts and the pre-pricing domain hash; a planted 5/40 arm reports G1 fail.
Research sources (research/paper): b102/part-1-methods.md (G1: at most 10% of the declared synthetic ordinary GEN paths
and of P+ paths reach C; RT reviews representativeness independently of the path builder), b102/part-2 §5.3 (P-line
cost fields only as a labelled scale reference), RP-190 (domain and denominator), RP-191 (owner floor record, committed
1f799af77 at 18:40 EST, dated before any price receipt). Predecessors: MG-1147 (G6 GEN mock), MG-1127 (W pricing,
request-byte bound), MG-1133 (study inputs, F16 form).

This specification produces no receipt and no price. It only defines the command that will.

## Clarifications

### Session 2026-12-10

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Is the denominator always 40 per arm, or can the domain declare another number? → A: Always 40 per arm, as steer
  §8 states; the G1 limit is 4. Any other count is refused (exit 7). A different denominator needs a new MG id.
- Q: On the mock adapter no money moves, so what makes a path "stop on the ceiling"? → A: The same check as the real
  per-song cap (MG-1127 `--song-cap-usd`): before each request the booked worst case of the requests so far plus this
  request's worst case, priced with the dated price table, is compared with C; if it would exceed C the path stops there
  as a ceiling stop. The receipt records the price-table sha256 and date.
- Q: Where is the receipt written, and may it replace an earlier one? → A: To the path given by a required `--out PATH`;
  an existing file is never overwritten (exit 7). The command does not commit anything; committing the receipt is the
  lead's separate step.
- Q (plan phase, 2026-12-10): Which exit codes does the command use, given that `mg_evidence` follows the one
  canonical exit-code table (MG-1023), where 1 means an internal error? → A: 0 = G1 pass; 5 (validation) = G1 fail, the
  receipt is still written with the fail verdict; 2 (usage) = a missing or malformed option (no `--mock`, C not an
  integer micro-USD); 7 (refused) = an input refused before anything runs (denominator not 40, empty arm, uncommitted or
  modified domain, existing `--out` file, quiet window, protected path, census or binary mismatch, a nonzero spy count),
  with no receipt; 3 (io) = a read or write failure. The earlier drafts' "exit 1" and "exit 2" for these cases are
  replaced so the command agrees with the table.
- Lead decision 2026-12-10 (reversible): there is one quiet-window convention, shared with MG-1145: a quiet window is
  active while the machine-wide marker file `.claude/worktrees/build-tokens/quiet-window` exists in the main checkout;
  protected roots are the absolute paths listed one per line in that file or in the sibling
  `.claude/worktrees/build-tokens/protected-roots.txt`, read by the command itself in addition to any
  `--protected-root` options. `--quiet-marker` (tests plant a marker folder) and the environment variables
  `MG_QUIET_WINDOW` and `MG_PROTECTED_ROOTS` are test overrides only.

## User Scenarios & Testing *(mandatory)*

The users are the research lead and the red team (RT), who must close study-method item B1 before any pricing of the
study, and the engineering lead, who runs the receipt at 0 USD. Steer §8 B1 item 1 needs "the lead's both-arm F0b-4
synthetic receipt at the same ceiling (G1: at most 4 of 40 paths stop on the ceiling in each arm, denominator and
domain fixed before pricing, RT-reviewed)".

### User Story 1 - One receipt shows both arms at one ceiling, with no money spent (Priority: P1)

A command runs the declared synthetic paths of both arms (GEN tools and P+) on the mock adapter at one ceiling C and
writes a receipt with the cap-stop count per arm.

**Why this priority**: it is the receipt B1 item 1 asks for.

**Independent Test**: `mg_evidence f0b4-receipt --mock` on a planted 40-path domain per arm exits 0, the transport spy
counts 0 sends, and the receipt JSON lists per arm the number of paths that stopped on C out of 40.

**Acceptance Scenarios**:

1. **Given** a committed domain file with 40 declared paths per arm and one ceiling C, **When** the command runs,
   **Then** each path runs once on the mock adapter at C in its arm, and the receipt records per arm: paths run, paths
   stopped on C, the stopped path ids, and C.
2. **Given** any run, **Then** no key file is read, no provider is built, no ledger or spend file changes and the spy
   counts 0 sends.
3. **Given** the same inputs twice, **Then** the two receipts are byte-equal apart from the run time field `run_utc`.

---

### User Story 2 - The G1 rule is applied per arm (Priority: P1)

The receipt states G1 pass only when at most 4 of 40 paths stop on C in each arm separately.

**Why this priority**: G1 is the B1 gate; a pooled count would hide one arm's stops.

**Independent Test**: planted domains with 4/40 and 4/40 give pass; 5/40 in one arm and 0/40 in the other give fail
naming that arm.

**Acceptance Scenarios**:

1. **Given** cap-stop counts 4 and 4, **Then** G1 is pass and the exit code is 0.
2. **Given** 5 in one arm, **Then** G1 is fail naming the arm and its count, and the exit code is 5 (the receipt is still written, with the fail verdict).
3. **Given** a domain whose path count per arm is not 40 (for example 39), **Then** the command refuses with exit 7
   before running anything.

---

### User Story 3 - Domain and denominator are fixed before any price (Priority: P1)

The receipt can only be made from a domain file that was committed before the receipt, and it records that file's hash
and commit so RT can check the order.

**Why this priority**: steer §8 B1 ("denominator and domain fixed before pricing"); RP-191's floor is dated before any
price receipt.

**Independent Test**: an uncommitted or modified domain file is refused; the receipt carries the domain sha256 and the
commit that added it.

**Acceptance Scenarios**:

1. **Given** a domain file that is not committed, or differs from its committed blob, **Then** the command refuses
   (exit 7) and writes no receipt.
2. **Given** a committed domain file, **Then** the receipt records its path, sha256, blob id, commit id and commit time,
   and the denominator (40 per arm).
3. **Given** P-line cost or process fields are used as a scale reference, **Then** they come only from a pre-fixed field
   list named in the domain file and are labelled by build and route in the receipt, never used to choose C.

### Edge Cases

- A path that ends for another reason (invalid answer, refusal by a G2/G4 code): counted as "not stopped on C" and
  listed with its reason; only ceiling stops count for G1.
- A path whose first request already exceeds C: it is a ceiling stop.
- C given with more precision than micro-USD: refused (exit 2); C is integer micro-USD.
- A quiet window is active: the command does not start and says so; it never reads or writes the frozen bin-root.
- An arm with no declared paths: refused (exit 7).
- A path that completes its script: counted as "done"; every path ends as exactly one of ceiling stop, done or other.
- A path run that times out, crashes, gives no readable result, is not labelled mock or reports a nonzero spy count:
  the whole receipt is refused (exit 7, no receipt); such a run is never counted as a path end.
- The census names a different study binary than the one given: refused (exit 7).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_evidence f0b4-receipt --mock --out PATH` MUST run every declared synthetic path of both arms (GEN
  tools and P+) once on its arm's mock adapter (the MG-1147 scripted GEN mock and the MG-1144 P+ mock) at one ceiling C given in integer micro-USD; a path stops on C when the booked
  worst case so far plus the next request's worst case, priced with the dated price table, would exceed C (the MG-1127
  per-song cap check). An existing file at PATH is never overwritten (exit 7); the command commits nothing.
- **FR-002**: The command, and every path run it starts, MUST read no key file, build no provider, change no ledger or
  spend file and send nothing (spy 0 in each path run and in total); without `--mock` it MUST refuse (exit 2).
- **FR-003**: The receipt JSON MUST be labelled `mock` and MUST record per arm: denominator, paths run, paths stopped on
  C, stopped path ids, paths done, other ends with reasons (stopped + done + other = paths run = denominator); plus C,
  the price-table sha256 and date, the study binary sha256, the GEN census hash (MG-1145) and the domain file record
  (FR-006). The census MUST name the same study-binary sha256 as the binary given, else exit 7.
- **FR-004**: G1 MUST be pass only when the ceiling stops are at most 4 of 40 in each arm separately; the exit code is 0
  on pass and 5 on fail (the receipt is still written), and a fail names the arm and count.
- **FR-005**: The denominator is fixed at 40 paths per arm; a domain with any other count per arm MUST be refused
  (exit 7) before anything runs.
- **FR-006**: The domain file and every path script and scale-reference source it names MUST be committed and
  unmodified: tracked in the repository holding the domain, with working bytes equal to the blob at HEAD. The receipt
  MUST record the domain's repo-relative path, sha256, blob id, the id and time of the last commit that changed it, and
  each script's path and blob id; otherwise exit 7 and no receipt.
- **FR-007**: P-line cost and process fields MAY appear only from a pre-fixed field list named in the domain file, labelled
  by build and route, and MUST NOT be inputs to C.
- **FR-008**: Two runs on the same inputs MUST give byte-equal receipts apart from the run time field `run_utc`.
- **FR-009**: The command MUST NOT start while the quiet-window marker file `.claude/worktrees/build-tokens/quiet-window`
  is present in the main checkout (plan research R4) and MUST NOT touch the frozen bin-root or the reserve-build
  binaries: any input or the output inside a protected root (listed one per line in the marker file or in the sibling
  `protected-roots.txt`, or given with `--protected-root`) is refused (exit 7) before anything runs.
- **FR-010**: All tests MUST use planted domains and the mock adapter (0 real sends).
- **FR-011**: The receipt MUST hold no credential or key material, no absolute host path or user name and no provider
  identity.

### Key Entities

- **Synthetic path**: one declared, scripted sequence of model and tool turns of ordinary GEN or P+ use.
- **Domain file**: the committed list of synthetic paths per arm, the denominator and the scale-reference field list.
- **Ceiling C**: one per-song cost ceiling in integer micro-USD, the same for both arms.
- **Receipt**: the JSON record of one run with per-arm counts and the G1 verdict.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On a planted domain the command exits 0 with 0 sends and a receipt holding both arms' counts.
- **SC-002**: 2 of 2 G1 cases are classified correctly (4/4 pass; 5/0 fail naming the arm).
- **SC-003**: 3 of 3 refusal cases (wrong denominator, uncommitted domain, modified domain) exit 7 with no receipt.
- **SC-004**: Two runs on the same inputs give byte-equal receipts apart from the run time field `run_utc`.

## Assumptions

- The synthetic paths themselves (which scripts, how representative) are declared by research and reviewed by RT
  independently of the path builder; engineering builds the command and the planted test domains only.
- C's value is chosen by research and the owner at F0 exit; this feature takes C as an input and never proposes one.
- The GEN mock (MG-1147), P+ variant (MG-1144) and W pricing (MG-1127) exist before implement.
- The real receipt is made only after this feature passes, in a non-quiet window, on the study build.
