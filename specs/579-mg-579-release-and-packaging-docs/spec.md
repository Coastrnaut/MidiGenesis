# Feature Specification: MG-579 Release and packaging docs

**Feature Branch**: `579-mg-579-release-and-packaging-docs`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-579 Release and packaging docs: Update native Windows package, Qt modules and legal holds; no publish without owner. Acceptance: Clean VM/device checks separated, accurate README. Lead brief: native Windows package docs, Qt modules, legal holds (written source offer OD-1 via a GitHub repository issue; VC++ runtime ship OD-2), README accuracy, separate clean-VM/device checks (scripts/owner/hyperv-clean-vm.ps1). No publication."

**Dependency and divergence**: Depends on MG-578 (pass). Builds on the MG-123 install/ZIP package, MG-133 SBOM and
license register, MG-299 packaging review (OD-1..OD-5), MG-135 release candidate (blocked, owner hold) and the owner
scripts in `scripts/owner/`. Runs alongside MG-571 (release readiness gate), whose report it links. The release stays
on HOLD (OD-4, reaffirmed 2026-12-01): nothing is tagged, uploaded or published by this feature.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. Owner blockers stay as
recorded: OD-3 open, OD-4 hold, clean-VM and device checks owner-only.

- Q: Should this feature add the workspace CLI and MCP server to the installed package? → A: No; it documents them as a known gap and backlog item, because changing the package needs a staged rebuild plus SBOM and distribution re-review, and the release is on hold anyway.
- Q: Where does the release and packaging document live? → A: `docs/release/packaging.md`, linked from the README, the build guide and the release readiness gate document; the MG-299 packaging review stays the record of owner decisions and is amended only where Round 3 changed a fact.
- Q: Which build files define the documented Qt modules? → A: `cmake/MidiGenesisQt.cmake` (`MG_QT_COMPONENTS`; Test is test-only), `src/gui/CMakeLists.txt` (optional OpenGL, OpenGLWidgets) and `tests/CMakeLists.txt` (GuiPrivate, test-only).
- Q: How does the checker know whether a clean-VM or device claim is allowed? → A: From the ledger: a claim sentence is allowed only when the matching sub-gate (MG-123, MG-135, MG-299, MG-579, MG-521, MG-523) records real evidence; otherwise the sentence fails the check.
- Q: How does the README describe hosted CI? → A: As a fact about the workflow (it builds and tests main) with a pointer to the release readiness report for the current verdict; no promise that it is green.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reader learns exactly what the Windows package contains and what it does not (Priority: P1)

A developer or the owner reads one release and packaging document and learns: how the package is built (install
tree, ZIP), which executables it contains and which Round 3 tools it does not yet contain, which Qt modules the
product uses (including the optional modules added in Round 3) and which are test-only, which runtime files are
shipped, what is never shipped, and which checks must be re-run on a fresh staged package before any release.

**Why this priority**: The acceptance asks for an accurate package description; Round 3 added Qt modules and command
line tools that earlier package documents do not mention.

**Independent Test**: A checker compares the Qt module list in the document with the modules the build files request
and fails on any missing or extra module.

**Acceptance Scenarios**:

1. **Given** the build requests a Qt module, **When** the document omits it, **Then** the documentation check fails naming the module.
2. **Given** the document lists a Qt module the build does not request, **When** checked, **Then** the check fails.
3. **Given** a Round 3 tool that is built but not installed, **When** the document is read, **Then** it states the tool is not in the package.

---

### User Story 2 - Legal holds and owner decisions are explicit and current (Priority: P1)

The document states each owner decision that governs distribution: OD-1 written offer for Qt and FFmpeg
corresponding source, requested through an issue in the GitHub repository (no e-mail or postal address); OD-2 Visual
C++ runtime files verified against the official distributable list, then shipped app-local; OD-3 Qt attribution
completeness open; OD-4 hold (no tag, no release, no publication); OD-5 Qwen named as the tested local model.

**Independent Test**: the checker fails when any decision is missing, when OD-4 is not stated as hold, or when the
document contains an e-mail address.

**Acceptance Scenarios**:

1. **Given** the document, **When** checked, **Then** OD-1..OD-5 each appear with their recorded decision words.
2. **Given** a document that claims a release was published or a download is available, **When** checked, **Then** the check fails.

---

### User Story 3 - Clean-VM and device checks are separated from automated evidence (Priority: P1)

Owner-only checks (clean Windows VM install and launch, virtual power cut, MIDI devices, GPU at the console, speaker
listening, Narrator) are listed in their own section, each with its owner script or procedure and its state
(owner-pending), apart from what automation verified on the development host.

**Independent Test**: the checker fails when the owner-check section is missing, when a referenced owner script does
not exist, or when the document claims a clean-VM or device result that the ledger does not record as real evidence.

**Acceptance Scenarios**:

1. **Given** `scripts/owner/hyperv-clean-vm.ps1`, **When** the document is checked, **Then** the clean-VM row references it and says owner-pending.
2. **Given** a sentence such as "verified on a clean machine", **When** checked while the clean-VM sub-gates are pending, **Then** the check fails.

---

### User Story 4 - The README states the real status (Priority: P1)

The README states that MidiGenesis is a research preview, that Round 3 Studio 2.0 is largely implemented with pending
features listed in the evidence (not "planned, not implemented"), that the release is on hold, that the REAPER DAW
import was observed (other DAWs pending), that hosted CI state is reported in the release readiness report rather
than promised, and links the Round 3 guides and the release documents.

**Independent Test**: the checker fails on stale README statements (planned/not implemented, DAW never observed while
REAPER evidence is recorded, an unconditional CI promise) and on missing links to the release documents.

### Edge Cases

- A Qt module requested only by tests (Test, GuiPrivate) must be listed as test-only, not shipped.
- A Qt module requested conditionally (OpenGL, OpenGLWidgets when present) must be listed as optional.
- The checker reads the build files and the ledger only; missing inputs exit 2.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A release and packaging document MUST describe the build of the package (install tree, ZIP), its layout, shipped executables, runtime files, never-shipped items and the pre-release re-check commands, marking that nothing is published.
- **FR-002**: It MUST list the Qt modules in three groups (shipped, optional, test-only) equal to the modules requested by the build files.
- **FR-003**: It MUST state that the Round 3 command line tools (song workspace CLI and MCP server) are built but not installed in the package, as a known gap.
- **FR-004**: It MUST state OD-1..OD-5 with their recorded decisions, including the written offer through a GitHub repository issue and the VC++ runtime decision, and MUST contain no e-mail address.
- **FR-005**: It MUST have a separate owner-only checks section listing the clean Windows VM checks (with `scripts/owner/hyperv-clean-vm.ps1`), devices, GPU, speakers and Narrator, each marked owner-pending unless the ledger records real evidence.
- **FR-006**: The README MUST state research preview status, the release hold, the actual Round 3 status, the observed REAPER import, and link the packaging document, release readiness report and Round 3 guides; it MUST NOT contain the stale statements named in US4.
- **FR-007**: The license documents MUST be updated where Round 3 changed facts (OpenGL modules now linked optionally).
- **FR-008**: A checker with a negative self-test MUST enforce FR-002, FR-004..FR-006 and forbidden claims (published, download available, clean VM or clean machine verified/passed while pending), registered in CTest.

### Key Entities

- **Qt module group**: shipped, optional, test-only; source of truth is the build files.
- **Owner decision**: id, decision words, state (open/decided).
- **Owner check**: name, script or procedure, ledger sub-gate, state.

## Success Criteria *(mandatory)*

- **SC-001**: The documented Qt modules equal the build's requested modules (0 missing, 0 extra).
- **SC-002**: 5 of 5 owner decisions are stated; 0 e-mail addresses.
- **SC-003**: Every owner check row references an existing script or procedure; 0 unverified clean-VM or device claims.
- **SC-004**: The negative self-test detects every planted defect class (0 misses).

## Assumptions

- Changing what the package installs (adding the workspace CLI and MCP server) is out of scope: it needs a staged package rebuild, SBOM and distribution re-review, and the release is on hold; it is recorded as a gap and backlog item.
- No package was rebuilt in this feature; statements about deployed DLLs for the optional OpenGL modules are expectations until the next staged package check.
- Owner decisions are those recorded in the packaging review and the lead's relayed 2026-12-01 decisions; nothing new is decided here.
