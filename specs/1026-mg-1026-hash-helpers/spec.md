# Feature Specification: One set of hash helpers (SHA-256, CRC-32, FNV-1a) and an oracle-contamination guard

**Feature Branch**: `round8/mg-1023-1027-errors-helpers`
**Created**: 2026-12-09
**Status**: Draft
**Input**: MG-1026 (Round 8, F08-4, group G6). Acceptance R8F08-AC03 (hash) and R8F08-AC06 (oracle contamination,
shared execution with R8F33-AC01), round8-master-plan.md section 6; planning note F08-shared-utilities.md §2.2, §2.3
Hashing, §3.3, §6. Depends on MG-1023 (error registry). Shared-file orders: S1 (repo_check CMake/registration and
tests/governance/r8, append) and S11 (tests/governance/CMakeLists.txt: MG-1004, then MG-1021, then MG-1026).

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is a documented reversible default (no blocking questions).

- Q: What exactly does the line-end-normalised hash change before hashing? → A: Only each CR immediately followed by
  LF is dropped (CRLF becomes LF); a lone CR is kept. This is exactly today's corpus rule (pyjson::lf), so corpus
  values stay the same.
- Q: Which code counts as "product" for the contamination check? → A: Build files and sources under `src/`,
  `include/` and `tools/`. Tests (including `tests/harness/` and the oracles themselves) are not product and may use
  oracle sources.
- Q: Does the large-file case run in every test run, and how is it kept from slowing parallel tests? → A: Yes, it runs
  every time as its own CTest case marked to run alone (RUN_SERIAL), writes the 300 MiB file into its own build-tree
  folder (sparse where the platform allows) and removes it at the end, pass or fail.
- Q: Are other hash families in the checker (its SHA-1 for git blob ids) in scope? → A: No. Only SHA-256, CRC-32 and
  FNV-1a are consolidated here; SHA-1 stays where it is.
- Q: Does the FNV-1a in the workspace id header (16-byte id hashing) move too? → A: Yes; it is a byte stream with the
  project basis, so it calls the shared routine with that basis and gives the same values.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every content hash in the product is the published SHA-256, and a read failure is never a hash (Priority: P1)

A maintainer relies on file and content hashes (manifests, evidence, release checks). Today the product's SHA-256
is computed by one core implementation, but the repository checker carries two more private copies and also compiles
the independent test oracle's SHA-256 into itself. The maintainer needs one product SHA-256, proven against the
published test vectors and a large streamed file, whose file form reports an unreadable file as an error and never as
the digest of empty content.

**Why this priority**: R8F08-AC03; a wrong or silently empty hash corrupts every manifest and evidence check.

**Independent Test**: A test types in the published FIPS 180-4 / NIST vectors and compares the helper's output; it
hashes a large streamed file and compares with a committed golden computed once by the independent oracle; it asks
for the hash of an unreadable path and expects an error.

**Acceptance Scenarios**:

1. **Given** the empty string, "abc", the 448-bit message, the 896-bit message and one million "a", **When** each is
   hashed in memory and through the file form, **Then** every digest equals the published value typed into the test.
2. **Given** a 300 MiB file of zero bytes, **When** its file hash is computed, **Then** the digest equals the committed
   golden and the reported size is 314572800 bytes, without reading the whole file into memory at once.
3. **Given** a missing path, a folder, or a file the process cannot open, **When** the file hash is asked for,
   **Then** an error with code `io.read` is returned and no digest is produced.
4. **Given** text with CRLF line ends, **When** the line-end-normalised hash is computed, **Then** it equals the hash of
   the same text with LF line ends and equals today's corpus value for the same file.

---

### User Story 2 - The repository checker uses the product hash and stops compiling the oracle (Priority: P1)

The repository checker links the product core, yet it keeps two private SHA-256 implementations and compiles the test
oracle's SHA-256 source into itself (a wrong-way link: an independent oracle stops being independent once product
tools depend on it). The maintainer needs the checker to call the product helpers and the oracle source removed from
the checker's build, with every checker output unchanged.

**Why this priority**: R8F08-AC06 (oracle contamination) and AC03 (one hash).

**Independent Test**: The checker's build no longer lists the oracle's SHA-256 source; the checker's existing tests
that print or compare hashes give the same results.

**Acceptance Scenarios**:

1. **Given** the checker's build description, **When** it is read, **Then** it does not compile the oracle SHA-256
   source; the oracle MIDI reader source stays, as a recorded deliberate exception (the DAW report comparers must read
   MIDI independently of the product reader).
2. **Given** the checker's existing tests, **When** they run after the change, **Then** they pass with the same output.

---

### User Story 3 - A product target that compiles or includes an oracle source is rejected (Priority: P1)

A reviewer needs a check that fails when a product target (library or tool) compiles a source file from the test
oracle folders or includes an oracle header, except the one recorded exception, and a planted case proving the check
catches it.

**Why this priority**: R8F08-AC06 / R8F33-AC01: "contamination rejected; generic harmless support only where rule R1
allows".

**Independent Test**: The check passes on the real repository and reports each planted contamination (a planted build
file that compiles an oracle source, a planted source that includes an oracle header) with its kind.

**Acceptance Scenarios**:

1. **Given** the real repository, **When** the check runs, **Then** it reports zero defects and lists the one allowed
   exception with its reason.
2. **Given** a planted build file in the check's fixture folder that adds an oracle source to a product target,
   **When** the check runs over the fixture, **Then** it reports that target and file.
3. **Given** a planted product source that includes an oracle header, **When** the check runs over the fixture,
   **Then** it reports that source and header.

---

### User Story 4 - One CRC-32 and FNV-1a with named starting values (Priority: P2)

CRC-32 is written three times and the FNV-1a hash many times. FNV-1a copies in the product start from a non-standard
value (1469598103934665603) and one from the standard value (14695981039346656037); both are pinned in outputs. The
maintainer needs one CRC-32 and one FNV-1a byte routine whose starting value is always named, so callers keep exactly
the value they use today.

**Why this priority**: duplication reduction with zero output change; lower risk than the SHA-256 work.

**Independent Test**: Published CRC-32 check value ("123456789" gives cbf43926); FNV-1a with the standard basis gives
the published values for "" and "a"; each moved caller's output on recorded inputs is unchanged.

**Acceptance Scenarios**:

1. **Given** "123456789", **When** CRC-32 is computed, **Then** the result is 0xcbf43926; chunked computation gives the
   same value.
2. **Given** "" and "a" with the standard basis, **When** FNV-1a is computed, **Then** the results are
   0xcbf29ce484222325 and 0xaf63dc4c8601ec8c.
3. **Given** the moved callers' existing tests and fixture hashes, **When** they run, **Then** every output is
   unchanged.

### Edge Cases

- Callers that hash structured values (XOR of whole 64-bit values, not a byte stream; src/analysis/analysis.cpp:596
  and src/pianoroll/render_cache.cpp:21) are not byte FNV-1a and stay as they are, listed with the reason.
- The seeded caller (pairwise judge: basis XOR seed, then chained) keeps its arithmetic by passing its own starting
  value.
- The ledger tool keeps its own SHA-256 (it does not link the core; shared-file order S2); the evidence tool's CRC-32
  (RC1 binary) is not edited.
- The independent oracle keeps its own SHA-256 (independence rule); this feature only stops product code from using it.
- SHA-1 (the checker's git blob ids) is out of scope and stays where it is.
- An empty file hashes to the published empty digest; an unreadable file is an error, never that digest.
- A file that changes size while it is hashed: the reported size is the number of bytes actually read.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The product MUST keep one SHA-256 implementation with an in-memory form and a file form that streams in
  fixed blocks (the streaming form; no separate public chunk interface is added) and returns either `(hex digest, byte count)` or a typed error.
- **FR-002**: The file form MUST return its existing code `io.read` for a missing path, a folder (not a regular file)
  and an open or read failure; it MUST NOT return a digest in those cases. The code stays `io.read` because 27 callers
  and their outputs already depend on it (plan research R2).
- **FR-003**: There MUST be a line-end-normalised hash (`sha256HexLf`) that hashes text after dropping each CR that is
  directly followed by LF (a lone CR is kept),
  giving exactly today's corpus values; the corpus helper becomes a forward to it.
- **FR-004**: The repository checker's private SHA-256 copies (shot_util.cpp:31, ux_inventory.cpp:63) and its use of
  the oracle SHA-256 (release_util.h:298, r6_283_util.h:248, and holdout_seal.h through release_util) MUST be replaced
  by the product helper, and the oracle SHA-256 source MUST no longer be compiled into the checker.
- **FR-005**: There MUST be one CRC-32 (IEEE, reflected 0xEDB88320, init and final XOR 0xFFFFFFFF) with a chunked
  update form (the running value starts at 0 and each call returns the value for all bytes so far, as the
  archive container's form does today); the product's archive container and the checker's screenshot utility MUST use it.
- **FR-006**: There MUST be one FNV-1a 64-bit byte routine taking its starting value, with two named constants: the
  project basis 1469598103934665603 and the standard basis 14695981039346656037; the existing `fnv1a64(text)` keeps the
  project basis. Byte-stream callers in `src/` and `include/` (including the workspace id hash) move to it keeping
  their current starting value.
- **FR-007**: A governance check MUST fail when a build file under `src/` or `tools/` names a source under
  `tests/oracles/`, or a source or header under `src/`, `include/` or `tools/` includes a file under `tests/oracles/`
  (tests are not product and are not scanned), except entries on an exception
  list stored with the check, each with a reason; the only initial entry is the checker's independent MIDI reader
  (MG-862). Each list entry names the product file, the oracle path and the reason.
- **FR-008**: The check MUST include planted contamination fixtures (one build-file case, one include case) that it must
  report, and print an OK line only when the real scan is clean and every planting was reported.
- **FR-009**: Every digest, checksum and FNV value written to any output MUST be unchanged; fixture hashes stay as
  they are.
- **FR-010**: The ledger tool's SHA-256, the evidence tool's CRC-32 and the oracle's own SHA-256 MUST NOT be edited.
- **FR-011**: The tests MUST type the published vectors by hand (not computed by the code under test); the large-file
  golden is computed once by the independent oracle and committed.

### Key Entities

- **Hash helper set**: SHA-256 (memory, streaming, file, LF-normalised), CRC-32, FNV-1a with named bases.
- **Exception list**: product target or file allowed to use an oracle source, with a reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 5 of 5 published SHA-256 vectors match in memory and through the file form; the 300 MiB file matches its golden;
  3 of 3 failure paths give an error and no digest.
- **SC-002**: The repository checker contains 0 private SHA-256 implementations and compiles 0 oracle SHA-256 sources.
- **SC-003**: The contamination check reports 0 defects on the real repository and 2 of 2 planted cases.
- **SC-004**: CRC-32 and FNV-1a published values match; 0 changed outputs in the existing tests of every moved caller.
- **SC-005**: The plan lists every hash copy with its disposition (moved, kept with reason).

## Assumptions

- The core SHA-256 in src/core/project.cpp is correct (it already passes existing tests); the vectors confirm it.
- 300 MiB of zero bytes can be written into the build tree for the test (a sparse file where the platform allows); the
  test removes it afterwards.
- No timing claims are made during the paid window.
