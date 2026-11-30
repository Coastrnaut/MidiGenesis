# Feature Specification: MG-299 Packaging and licensing

**Feature Branch**: `worktree-agent-a470481d01d320ebf` (spec directory `299-mg-299-packaging-and-licensing`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-299 Packaging and licensing: Revisit Qt LGPL source mechanism, VC++ redistribution, optional assets (FluidSynth + SoundFonts, libprojectM + GLEW: optional, user-installed, never bundled), API terms (Anthropic API, LM Studio / local Qwen) and the SBOM. Build an offline distribution checker (Python, scripts/, CTest) that cross-checks the package manifest/SBOM against docs/licenses/dependencies.json and THIRD_PARTY_NOTICES.md, refuses bundled optional assets, refuses missing license texts, verifies the Qt LGPL relinking/source-offer text, and refuses any unresolved distribution claim (every claim verified, not-shipped, or an open owner decision). Clean Windows VM / Sandbox install is a human/owner step: procedure written, recorded pending, never claimed passed. Licensing decisions needing the owner are listed as open owner decisions. Acceptance: no unresolved distribution claims; clean Windows VM if available. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No licensing decision is taken here; each
one that needs the owner becomes an open owner decision.

- Q: Where do the claim register and the human-readable review live? → A: `docs/licenses/distribution-claims.json` (schema `midigenesis.distribution-claims` v1) and `docs/licenses/packaging-review.md` (facts, owner-decision list with identifiers `OD-n`, clean-install procedure). The MG-133 review register stays as history and is linked, not rewritten.
- Q: What must the LGPL section of the notices say while the source mechanism is undecided? → A: A section headed "Qt and FFmpeg (LGPL): relinking and corresponding source" stating dynamic linking, unmodified libraries, that users may replace the DLLs with compatible builds (relinking), the exact upstream versions and source locations, and that the corresponding-source mechanism (written offer or source mirror) is an open owner decision. The check refuses wording that says a written offer is included or provided while that decision is open.
- Q: Which files count as bundled optional assets? → A: Case-insensitive basename patterns `*fluidsynth*`, `sdl3*.dll`, `*sndfile*`, `*projectm*`, `glew*.dll`, `*.milk`, `*.prjm`, `*.sf2`, `*.sf3`, `*.sfz`, `*.dls`, `*.gguf`, `*.safetensors`, `*.onnx`, `*.ckpt`, `*.pt`, taken from the register's not-shipped claims (the register is the single source of patterns).
- Q: Does the default automated test need a real package? → A: No. The default test checks the committed documents and synthetic packages; the real staged Release install is checked once for evidence (`--manifest`, `--sbom`) and never published.
- Q: How are API and local-model terms classified? → A: Anthropic API and LM Studio/Qwen are user-side services: no key, model, weights or app is shipped, so they are not-shipped claims citing the existing settings consent flow; the local model license (Apache-2.0 per the owner's statement) is recorded as unverified offline because the local GGUF file carries no license field. Whether to recommend a specific model in user docs is an open owner decision.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every distribution claim is accounted for (Priority: P1)

The owner, before deciding whether to publish a Windows package, wants one register that lists every
statement the project makes about what it distributes and under which terms (Qt and its bundled FFmpeg and
SQLite, the Visual C++ runtime, the project's own MIT code, optional user-installed components, external
model and API services), and for each claim whether it is verified with evidence, true because the component
is not shipped, or an open decision that only the owner can take. Nothing may remain in an unclassified or
"unresolved" state.

**Why this priority**: the acceptance criterion is "no unresolved distribution claims"; this register is that
criterion made checkable.

**Independent Test**: run the distribution check on the repository; it reports every claim with its class and
exits successfully only when no claim is unresolved, every verified claim points to evidence that exists, and
every open owner decision appears in the owner-decision list of the review document.

**Acceptance Scenarios**:

1. **Given** the committed register and notices, **When** the check runs, **Then** it lists each claim class count and the open owner decisions, and exits 0.
2. **Given** a register with a claim marked "unresolved" (or any unknown status), **When** the check runs, **Then** it exits non-zero and names the claim.
3. **Given** a claim marked verified whose evidence file is missing, **When** the check runs, **Then** it exits non-zero.
4. **Given** a runtime or optional dependency in the dependency manifest with no claim, **When** the check runs, **Then** it exits non-zero naming the dependency.

---

### User Story 2 - A package cannot silently carry optional assets or lose license texts (Priority: P1)

A maintainer who stages a package wants the check to refuse it when it bundles anything the project promises
not to distribute (FluidSynth and its SDL3/libsndfile companions, SoundFonts, libprojectM, GLEW, presets,
model weights) or when a required license text or notice is missing or empty, and to cross-check every
shipped file against the SBOM and the third-party notices.

**Why this priority**: these are the concrete failure modes that would turn a "not shipped" claim false or
breach a notice obligation.

**Independent Test**: synthetic package manifests (and trees) with one defect each are each refused with a
specific message; a complete synthetic package passes.

**Acceptance Scenarios**:

1. **Given** a package containing `libfluidsynth-3.dll`, `projectM-4.dll`, `glew32.dll`, `SDL3.dll`, `sndfile.dll`, a `.sf2` or a `.gguf`, **When** checked, **Then** each is refused as a bundled optional asset.
2. **Given** a package missing any required license text (MIT license, notices, Qt LGPL/GPL text, FFmpeg LGPL-2.1 text, Qt attributions, FDL text) or with one of zero bytes, **When** checked, **Then** it is refused.
3. **Given** an SBOM that lacks a shipped file, maps it to NOASSERTION, or whose recorded hash differs from the manifest, **When** cross-checked, **Then** it is refused.
4. **Given** a shipped runtime component whose name is absent from the third-party notices, **When** checked, **Then** it is refused.

---

### User Story 3 - The Qt LGPL relinking and source text is present and honest (Priority: P1)

A recipient of the package wants the notices to say how they can replace or relink the Qt and FFmpeg
libraries and how corresponding source is obtained, without the project claiming a source mechanism the
owner has not chosen.

**Why this priority**: the LGPL-3.0 relinking and source obligations are the open item that kept distribution
on hold (MG-133, MG-135).

**Independent Test**: the check finds the dedicated LGPL section in the notices with the required statements
(dynamic linking, replaceable libraries, unmodified libraries, upstream source location, the status of the
source offer); removing any statement fails the check.

**Acceptance Scenarios**:

1. **Given** the committed notices, **When** checked, **Then** the LGPL section and each required statement are found.
2. **Given** notices without the section or with a statement removed, **When** checked, **Then** the check fails naming the missing statement.

---

### User Story 4 - Clean-machine install procedure, recorded as pending (Priority: P2)

The owner wants a written, repeatable procedure for installing and launching the package on a clean Windows
machine (Windows Sandbox or a fresh VM), and a record that says this has not been performed by the agent.

**Why this priority**: the acceptance asks for a clean VM "if available"; an agent cannot honestly perform it,
so the deliverable is the procedure and a pending record that the check refuses to mark passed without
evidence.

**Independent Test**: the claim for the clean install is in the register as pending human validation; marking
it verified without an evidence file fails the check.

**Acceptance Scenarios**:

1. **Given** the committed register, **When** checked, **Then** the clean-install claim is reported as pending human validation.
2. **Given** that claim changed to verified without evidence, **When** checked, **Then** the check fails.

### Edge Cases

- Optional-asset names in different letter case (`LIBFLUIDSYNTH-3.DLL`) or in subdirectories are still refused.
- A package root given as a ZIP is handled by the existing package verifier; this check consumes its manifest.
- The SBOM may list repository source files in addition to package files; only package files are cross-checked against the manifest.
- A notices table row that only mentions a component in prose still counts if the component name appears in the notices text.
- An owner decision that is closed later must be moved to verified with evidence, not deleted.
- The check never touches the network and never reads key or credential files.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The project MUST keep a machine-readable distribution claim register covering every runtime dependency, every optional not-bundled item in the dependency manifest, the project's own code, API/model service terms, the SBOM, and the clean-install validation.
- **FR-002**: Each claim MUST have exactly one status from: verified, not-shipped, open-owner-decision, pending-human-validation; any other status (including "unresolved") MUST fail the check.
- **FR-003**: A verified claim MUST cite at least one evidence path that exists in the repository; a not-shipped claim MUST name the forbidden file patterns that prove it in a package, except an external service claim (nothing to ship), which MUST be marked as a service.
- **FR-004**: Every open-owner-decision claim MUST appear by identifier in the owner-decision list of the packaging review document, and every identifier in that list MUST be an open claim.
- **FR-005**: Every entry of `runtime` and `optional_not_bundled` in the dependency manifest MUST be covered by at least one claim.
- **FR-006**: Given a package manifest (or tree), the check MUST refuse any file matching an optional/not-shipped pattern, case-insensitively, anywhere in the package.
- **FR-007**: Given a package manifest, the check MUST refuse a missing or empty required license/notice text.
- **FR-008**: Given an SBOM and a package manifest, the check MUST refuse any shipped file absent from the SBOM, concluded as NOASSERTION, or with a differing SHA-256.
- **FR-009**: The check MUST verify that every runtime dependency name and every shipped third-party component family appears in the third-party notices.
- **FR-010**: The check MUST verify the notices contain the Qt/FFmpeg LGPL relinking and corresponding-source section with each required statement, and MUST NOT accept a statement that a written source offer is in place while the source-mechanism decision is open.
- **FR-011**: The clean-install claim MUST stay pending-human-validation unless an evidence file exists; the procedure MUST be documented.
- **FR-012**: The check MUST run offline with the standard library only, be registered as an automated test with negative cases on temporary copies, and exit 0 only when every check passes.
- **FR-013**: API terms MUST be recorded as user-side agreements (no key, model or service shipped), and the local model license MUST be recorded as user-supplied and not distributed.
- **FR-014**: Existing package verifier, SBOM generator and their tests MUST keep passing unchanged in behaviour.

### Key Entities

- **Distribution claim**: identifier, component, statement, status, evidence paths, forbidden patterns (for not-shipped), owner decision text (for open decisions), related dependency names.
- **Package manifest**: list of shipped files with path, size and SHA-256 (produced by the existing package verifier).
- **SBOM**: SPDX document with files, hashes and concluded licenses (produced by the existing SBOM generator).
- **Owner decision**: an open question only the owner can answer, with the facts gathered and the options.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 claims in the register have a status outside the four allowed classes, and 100% of dependency-manifest runtime and optional entries are covered.
- **SC-002**: 100% of the defined negative cases (bundled optional asset per family, missing text, empty text, SBOM gap/NOASSERTION/hash mismatch, missing notice, missing LGPL statement, unresolved status, missing evidence, orphan owner decision, uncovered dependency, clean install marked verified without evidence) are refused.
- **SC-003**: A complete synthetic package and the committed repository documents pass the check.
- **SC-004**: Every open owner decision is listed in one place with facts and options; none is marked resolved by the agent.
- **SC-005**: The clean-machine install is reported as pending, with a written step-by-step procedure.

## Assumptions

- The ZIP package format and install layout of MG-123 stay as they are; no installer framework or signing is added.
- Legal interpretation is out of scope; the register records facts, obligations and owner decisions, not legal advice.
- No network access in this pass: sources that could not be read offline are recorded as limitations, not as verified.
- The real staged package may be produced locally from the Release build for evidence; it is never published.
- The local Qwen model and LM Studio are user-supplied; their license is recorded from the owner's statement and upstream claims and is not verified offline.

## Amendment: Owner decisions 2026-11-30

The owner decided the open decisions in chat on 2026-11-30 (record:
`.autonomy/evidence/MG-299/owner-decisions/owner-decisions-2026-11-30.md`). No further approval is implied.

- **OD-1 written offer** (DC-05 verified): the notices carry a written offer for the complete corresponding source of
  the exact Qt and FFmpeg versions shipped, valid for at least three years from the last distribution of the binary,
  to any third party, at no more than the cost of physically performing distribution, requested by an issue in the
  project's GitHub repository; no e-mail or postal address. Counsel review is still advised before public release.
- **OD-2 verify, then ship** (DC-06 verified): checked against Microsoft's Visual Studio 2026 distributable-code page
  (S200) and the byte-identical provenance of the shipped CRT DLLs.
- **OD-3** (no owner choice; reversible default): compared; the component listing is complete but the component
  copyright notices and license texts are not shipped, so DC-15 stays open with the gap recorded.
- **OD-4 hold** (DC-18 `on-hold`): no tag, no release, no publication; revisit after MG-301, the clean install
  (DC-17) and OD-1/OD-2.
- **OD-5 name as a tested example** (DC-19 verified): user docs name `qwen/qwen3.8-27b` in LM Studio as tested, with
  the license stated on the official model card (S201) and a link; any OpenAI-compatible local server works.

Requirement changes: **FR-A01** the claim status set adds `on-hold` (needs `owner_decision`, `decided` and
`revisit`); every taken owner decision carries a `decided` date and is listed under "Decided owner decisions" in the
review. **FR-A02** with OD-1 decided, the notices must contain the section "Written offer for corresponding source
(Qt and FFmpeg)" with each element above, and must contain no e-mail address. SC-001 now counts five allowed
classes; the "no network" assumption is superseded for exactly the two read-only page fetches above.
