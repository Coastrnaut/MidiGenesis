# Feature Specification: Release documentation build (wave 6)

**Feature Branch**: `specs/r8-1171-1182` (spec folder `specs/1182-mg-1182-release-documentation-build-wave-6`)

**Created**: 2026-12-11

**Status**: Draft (PARKED: starts after rc.2; never deleted or archived; specified now, not implemented before then)

**Input**: MG-1182 (allocated in 155f0642d from the engineering allocation draft alloc-eng.md; phase "Parked
documentation (starts after rc.2; never deleted or archived)"; wave 6; predecessors MG-1173 (docs CI job) and MG-1181
(loss audit); kind "PARKED (publication needs owner)"). Scope as drafted: "Versioned HTML, PDF on demand, redaction
allowlist, offline link integrity; publication is a separate owner action". Acceptance as drafted: "clean HTML build;
planted private path blocked by the allowlist". Sources: `docs/lab/engineering/backlog.md` wave plan row 6 ("Release
docs, independent final audit, versioned HTML/PDF"; publication separately authorized; no spec folders retired by
default), steer 11.10 Q7 (one manual, honest count) and Q9 (research originals stay in place, internal curated
references, public summaries separately authorized; read at 3294afcef); CLAUDE.md documentation exception (locked docs
environment, separate docs CI job, one local docs command; documentation never a CMake target, build, test-preset or gate
step; no product build, test or runtime reads `manual/`); DOCMOD AC-018 (zero broken required links), AC-019
(warning-controlled HTML build), AC-020 (PDF manuals), AC-024 (zero unauthorized restricted disclosures), AC-025
(publication rights verified).

**Core rule**: this feature builds release documentation for review only. It publishes nothing, uploads nothing, creates
no tag or release and commits no rendered output.

## Clarifications

### Session 2026-12-11

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Where is the redaction allowlist kept and what does it hold? → A: One plain tab-separated file in the manual
  source tree, `manual/release-allowlist.tsv`, with rows of three kinds: `allow<TAB>path` (a page or file that may
  appear), `cleared<TAB>path<TAB>owner words<TAB>time EST<TAB>session` (a research summary cleared for public release)
  and `blocked<TAB>path` (a path that may never be mentioned or linked). It is read only by the docs environment.
- Q: Which paths are blocked from the start? → A: `out/r6-holdout`, `MidiGenesis-holdout-backup`, `.autonomy/evidence`,
  `MidiGenesis-out`, `.claude/`, any credential store or key file location named in the product's credential code, and
  `out/` run folders; more rows may be appended, none removed without the owner's words.
- Q: How does the release build know the final audit passed? → A: It requires the signed release audit file
  `tests/fixtures/wave_audits/release-<version>.tsv` (MG-1181 format) with its signature statement
  `0 unmapped obligations`, and a release record line naming the batch gate in which `governance.wave_loss_audit` passed
  for the same commit. The docs environment only reads these files; it runs no product tool and no CTest.
- Q: Where does the output go? → A: `build/manual/release/<version>/html/` and, with the PDF option,
  `build/manual/release/<version>/pdf/`; the build folder is ignored by git and nothing there is committed.
- Q: How fast must the release HTML build be? → A: The DV-03 proposed budget applies: a cold HTML build of at most
  120 seconds for 2,000 needs and at most 2 GiB peak memory on the Windows machine of record; the PDF has no time bound.

## User Scenarios & Testing *(mandatory)*

The users are the engineering lead preparing a release candidate, the owner who decides whether and where the documents
are published, and any later reader of a release's documentation, who must find the version matching their release.

### User Story 1 - A versioned HTML manual for one release (Priority: P1)

For a given release version and source commit, the local docs command and the docs CI job build the manual as HTML in
the build folder, labelled with the version and the source commit, with warnings treated as errors and every internal
link resolved offline.

**Why this priority**: This is the drafted acceptance ("clean HTML build"); every other output depends on it.

**Independent Test**: build the release HTML for a planted version at a fixed commit; the build passes with 0 warnings
and 0 broken internal links, and every page shows the version and commit.

**Acceptance Scenarios**:

1. **Given** a clean checkout at the release commit, **When** the release build runs, **Then** it produces HTML in the
   build folder with 0 warnings and 0 broken internal links, and each page shows the version and source commit.
2. **Given** a manual page with a broken internal link, **When** the release build runs, **Then** it fails naming the
   page and the link.
3. **Given** the same commit and version built twice, **When** the outputs are compared, **Then** they are byte-identical.

---

### User Story 2 - Nothing private leaves in the release documents (Priority: P1)

Only pages and files on the redaction allowlist may appear in the release output. A planted private path (for example a
holdout path, a provider credential location, a private run folder or a research original not cleared for public
summary) makes the build fail before any output is written.

**Why this priority**: This is the drafted acceptance ("planted private path blocked by the allowlist") and AC-024.

**Independent Test**: plant a page that includes or links a private path; the build fails naming the page and the path.

**Acceptance Scenarios**:

1. **Given** a page that is not on the allowlist, **When** the release build runs, **Then** it fails naming the page.
2. **Given** an allowlisted page that mentions a blocked path (for example `out/r6-holdout`), **When** the release build
   runs, **Then** it fails naming the page and the blocked path, and no release output is written.
3. **Given** an allowlisted page that links a research original, **When** the release build runs, **Then** the link is
   accepted only if the allowlist names it as cleared; otherwise the build fails.

---

### User Story 3 - PDF on demand and no publication (Priority: P2)

A PDF of the release manual is built only when asked for with an explicit option; nothing is published or uploaded by
any build, and publication is recorded only as a separate owner action.

**Why this priority**: PDF is useful for review but slow; publication is an owner decision (CLAUDE.md).

**Independent Test**: run the release build without the PDF option (no PDF produced) and with it (one PDF produced);
in both runs, with networking disabled, the build makes 0 outbound connections and writes nothing outside the build
folder.

**Acceptance Scenarios**:

1. **Given** the release build without the PDF option, **When** it runs, **Then** no PDF is produced.
2. **Given** the PDF option, **When** the release build runs, **Then** one PDF per manual is produced in the build
   folder with the version and commit on its title page.
3. **Given** any release build, **When** it runs, **Then** it makes no network connection and writes only inside the
   build folder; no file is committed, uploaded, tagged or released.

### Edge Cases

- A release build started from a commit that has no passing MG-1181 final audit fails with a plain message; it does not
  build without the audit.
- A version string that is not of the form `vMAJOR.MINOR.PATCH` with an optional `-rc.N` (for example `v0.1.0-rc.2`)
  is refused.
- An external (network) link is not checked by the required build; it is listed in a report for the separate link
  audit job and never followed.
- A page excluded by the allowlist but linked from an allowlisted page: the link fails the build (no dangling public
  link to private material).
- The build never reads `out/r6-holdout`, its backup, `.autonomy/evidence` contents or any MidiGenesis-out run folder.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The local docs command and the docs CI job MUST offer a release build that takes a version and builds the
  manual at the current commit as HTML in `build/manual/release/<version>/html/` (PDFs in `.../pdf/`), with the version
  and source commit on every page; nothing in the build folder is committed.
- **FR-002**: The release build MUST treat every warning as an error and MUST fail on any broken internal link (AC-018,
  AC-019), naming the page and the link. The build writes into a staging folder inside the build folder and moves it to
  `build/manual/release/<version>/` only when it finishes with no findings, so a failed build leaves no partial release
  output.
- **FR-003**: The release build MUST include only pages and files listed on one redaction allowlist
  (`manual/release-allowlist.tsv`, rows `allow`, `cleared` and `blocked`; starting blocked paths as in Clarifications), and MUST fail
  before writing output when a page outside the allowlist is included or linked, or when an allowlisted page mentions a
  blocked path from the allowlist's blocked-path list (the path's text appears in the page source or in any link target,
  compared as plain text) (AC-024).
- **FR-004**: Research originals MUST appear only as internal curated references unless the allowlist marks a summary
  as cleared for public release by a separate owner authorization (steer 11.10 Q9).
- **FR-005**: A PDF MUST be built only when an explicit PDF option is given, one per manual, with version and commit on
  its title page (AC-020).
- **FR-006**: The release build MUST read only `manual/`, `manual/release-allowlist.tsv`, the release audit file and the
  release record, and MUST NOT publish, upload, tag, release or commit anything, and MUST make no network
  connection; external links are listed for the separate link audit job and not followed.
- **FR-007**: The release build MUST refuse to run when the release commit has no passing MG-1181 final audit: the
  signed file `tests/fixtures/wave_audits/release-<version>.tsv` with the statement `0 unmapped obligations` and a
  release record line naming the gate where `governance.wave_loss_audit` passed for that commit. The docs environment
  only reads these files.
- **FR-008**: The release build MUST be reproducible: two builds of the same commit and version give byte-identical
  output files, with no allowed differences; the build date shown is the release commit's time.
- **FR-009**: The release build MUST run only in the locked docs environment (MG-1172) and the docs CI job (MG-1173);
  it is never a CMake target, build step, test-preset step or gate step, and no product build, test or runtime reads its
  output or `manual/`.
- **FR-010**: Publication MUST be a separate owner action recorded with the owner's words, time (EST) and session; this
  feature does not perform it.
- **FR-011**: A cold release HTML build MUST take at most 120 seconds for 2,000 needs and at most 2 GiB peak memory on
  the Windows machine of record (DV-03 budget); the PDF has no time bound.
- **FR-012**: Every finding MUST carry one of the finding codes listed in `data-model.md` and name the page and the
  path or link in plain words.

### Key Entities

- **Release build request**: version, source commit, PDF option.
- **Redaction allowlist**: allowed pages and files, cleared research summaries (with their owner authorization), blocked
  paths.
- **Release output**: HTML tree and optional PDFs in the build folder, with version and commit.
- **Finding**: page, path or link, rule, plain message.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The release HTML build passes with 0 warnings and 0 broken internal links.
- **SC-002**: Each planted private-path case (page outside the allowlist, blocked path mention, uncleared research link)
  fails the build, and no release output is written.
- **SC-003**: Two builds of the same commit and version produce byte-identical output.
- **SC-004**: 0 outbound connections, 0 committed rendered files and 0 tags or releases result from any release build.
- **SC-005**: A reader can match release documentation to its release by version and commit on 100% of pages.

## Assumptions

- Parked: starts only after rc.2 and the owner's unpark; wave 6 comes after the subsystem waves and the final audit.
- MG-1172 provides the locked environment and the local docs command; MG-1173 the docs CI job and its offline link
  check; MG-1181 the audit records.
- Where the documents are published (if ever) is the owner's separate decision (DOCMOD-10).
