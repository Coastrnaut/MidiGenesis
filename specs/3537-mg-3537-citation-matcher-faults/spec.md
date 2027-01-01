# Feature Specification: Citation matcher faults are fixed

**Feature Branch**: `feat/mg-3536-3537` (folder `specs/3537-mg-3537-citation-matcher-faults`)

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-3537 (source RP-735). Research's audit found that the paper's citation matcher counted co-author
surnames, tool names and neighbouring citations as hits (61 false_match verdicts in claim files C03-C08) and missed
mentions by name alone (about a dozen in C06), with related faults in the register fields and the literature search
client. AC-1: each fault on research's list has one small case that fails before and passes after the fix. AC-2: the
counted links of the current paper are the same before and after, or each change is listed. MG-741 is about critique
facts, not citations. Research delivered the fixes in its own tools on research/paper: 10779d87b (search client),
8f50caf6a (precise citation matching) and 9aa264845 (register field checks), all RP-735.

## Clarifications

### Session 2026-12-18

- Q: How does a case "fail before" when the old tool had no such mode or check? → A: The same planted input goes
  through the old tool's nearest path (the plain matcher, the old request function, the old generator's exit code);
  the case fails before when that result differs from the wanted one.
- Q: Does the lead's note on `scripts/experiments/citations.py` mean that file changes? → A: No. The faults are in
  research's matcher, register generator and search client under docs/lab/paper/tools; citations.py only reads the
  counting rule, so it is left as it is (FR-005).
- Q: Which matcher outputs must be unchanged for AC-2? → A: The counted outputs, the review counts, and the plain
  matcher's output for all 20 claims (C01-C20).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reviewer trusts the matcher's hits (Priority: P1)

A reviewer asks the matcher where a claim's manuscript cites a work. Before the fix, a line citing another work by a
co-author, a work's own reference entry naming a co-author, or a neighbour in a list of citations counted as a hit,
and a mention by the work's name alone was missed. After the fix the precise mode reports a citation, a reference
entry, a name mention or "unclear" only where that is what the line holds.

**Independent Test**: one planted line per matcher fault, run through the old plain matcher and the new precise
matcher.

**Acceptance Scenarios**:

1. **Given** a line citing a different work by a co-author, **When** the matcher looks for the work, **Then** the old
   matcher reports a hit and the new precise matcher reports none.
2. **Given** another work's reference entry that names the co-author, **When** matched, **Then** old: hit; new: none.
3. **Given** a list of citations whose neighbour shares the surname, **When** matched, **Then** old: hit; new: none.
4. **Given** a line naming the work by its name alone, **When** matched, **Then** old: no hit; new: a name mention,
   and a longer name that only starts with it is not a mention.
5. **Given** the same surname and year for two works, **When** matched, **Then** the new matcher marks the citation
   "unclear" rather than guessing.

---

### User Story 2 - The register refuses unusable link fields and names hidden overlaps (Priority: P2)

**Independent Test**: plant one bad field in a scratch copy of a claim file and run the old and the new generator.

**Acceptance Scenarios**:

1. **Given** a link whose music-domain label is not true or false, **When** the register is generated, **Then** the
   old generator exits 0 and the new one refuses (non-zero exit, message naming the validation report).
2. **Given** a link read in an arXiv copy whose version does not say so, **When** generated, **Then** the new
   generator lists it in the validation report (report only).
3. **Given** two counted works of one reason that share an author's exact name, **When** generated, **Then** the new
   generator lists the pair (report only).

---

### User Story 3 - The search client refuses silent or wasteful calls (Priority: P2)

**Independent Test**: the client's offline planted calls, through its request function with a stand-in service and a
made-up key, run against the old and the new client.

**Acceptance Scenarios**:

1. **Given** no key, **When** a call is made, **Then** old: the call is sent; new: refused, nothing sent.
2. **Given** a 429 within the wait, or a logged refusal inside it, **When** a call is made, **Then** old: sent; new:
   refused.
3. **Given** a page size above 50, **When** a call is made, **Then** old: sent; new: refused.
4. **Given** an unreadable reply, **When** it arrives, **Then** old: the client fails without booking the cost; new:
   the cost is booked and the reply is marked unreadable.
5. **Given** a good reply, or a call after the wait, **Then** both old and new send it and book it (unchanged).

---

### User Story 4 - Counting does not move (Priority: P1)

**Independent Test**: generate the counted outputs and the plain matcher's results with the old and the new tools on
the same inputs and compare.

**Acceptance Scenarios**:

1. **Given** the same inputs, **When** the counted outputs (evidence register, claim-evidence matrix) are generated
   by the old and new generator, **Then** they are byte-identical (AC-2).
2. **Given** the same inputs, **When** the plain matcher and the review counts run with the old and new matcher,
   **Then** their outputs are identical (the precise mode is opt-in).

### Edge Cases

- A citation split over two lines is still found by the precise matcher.
- The search client never prints or logs the key, including in the planted calls.
- The planted cases use a temporary log and a stand-in service; no call leaves the machine.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each matcher fault on research's list (co-author citation, co-author in another work's entry, neighbour
  in a list of citations, name-only mention missed) MUST have a planted case that the old matcher gets wrong and the
  precise matcher gets right (AC-1).
- **FR-002**: Each register-field and search-client fault fixed under RP-735 MUST likewise have a planted case that
  fails before and passes after (AC-1).
- **FR-003**: The counted links MUST be byte-identical before and after; any change would be listed (AC-2).
- **FR-004**: The plain matcher's results for all 20 claims and the review counts MUST be unchanged; the precise mode is opt-in.
- **FR-005**: The fixes live in research-owned files on research/paper. Engineering MUST NOT re-implement or
  cherry-pick them (lead decision 2026-12-18); `scripts/experiments/citations.py` is not changed (it reads the
  counting rule, not the matcher), and no hashing is added.
- **FR-006**: Verification MUST run offline with `python -I` on a scratch checkout of research/paper, with no network
  call, no spend, no use of a real key, and no repository write.
- **FR-007**: MG-3537 is recorded only from a gate whose revision contains research/paper 10779d87b, 8f50caf6a and
  9aa264845. (Contained by content: on main they are ddff7ab72f, f107012380, afe8185ba0 and e6679ee2e8.)
- **FR-008**: The items RP-735 leaves open (record each cached file's real format; compare the reference list with
  the register; check manuscript file:line statements by tool; licence and origin notes) are not citation-matcher
  faults and stay with research under RP-735; they are listed, not closed, here.

### Key Entities

- **Fault list**: RP-735's findings, each mapped to a planted case or to "left with research".
- **Planted case**: a small made-up input with an expected result, run through the old and the new tool.
- **Counted links**: the links the paper's counting rule accepts (evidence register, claim-evidence matrix).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4 of 4 matcher fault cases fail on the old matcher and pass on the precise matcher; the 5 other matcher
  cases pass.
- **SC-002**: 5 of 5 search-client fault cases fail on the old client and pass on the new; the 2 unchanged cases pass
  on both.
- **SC-003**: the planted music-domain fault exits 0 on the old generator and is refused by the new one; on the
  current inputs the old generator's validation report has no section for unstated arXiv copies or shared authors,
  and the new one lists 111 arXiv-copy links and 35 shared-author pairs (RP-735's recorded numbers).
- **SC-004**: counted outputs, plain-matcher output and review counts are byte-identical before and after.

## Assumptions

- "Research's list" is RP-735's findings on research/paper (rev f91f77541 of the paper ledger row); the verification
  revision is research/paper 306462d32 (2026-12-18).
- Reversible lead decision: FR-008's four items are outside "citation matcher faults" and stay open under RP-735.
- Scratch scripts are not committed; commands and results are kept in quickstart.md.
