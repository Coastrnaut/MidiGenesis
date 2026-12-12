# Feature Specification: Canonical resources tree, manifest and build embed (MG-1018)

**Feature Branch**: `round8/mg-1018-1022-resources` (group G5; spec folder bound by `mg_ledger bind MG-1018`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: User description: "MG-1018 (Round 8 F07-1 + F07-3). Canonical resources tree (tokens, icons, IA
catalogue), its manifest, a CMake embed with digest/schema refusal and the build_record input rule; prompt ids stay
embedded with unknown-id refusal. Acceptance R8F07-AC01, AC03, AC06. Predecessors MG-1003, MG-1006."

Sources: docs/lab/engineering/rounds/round8/round8-plan.md (MG-1018 entry), round8-master-plan.md section R8F07 and
its acceptance references, and the planning note `F07-canonical-resources.md` on `round8/plan-f07-f08` (folded in
here; the note itself is not copied to a permanent document). The fold register has no row naming MG-1018.

Divergence note (MG-1006): MG-1006 (group G2, branch `round8/mg-1005-1010-census`, done at 885fe585c) is a declared
predecessor. Its contract is the dynamic docs-read trace (`mg_repo_check read-trace`). This feature moves files whose
readers are all static (configure-time embeds and fixed test arguments, listed in the planning note §2.1 and found by a
literal search), so it does not use the read-trace contract and does not merge G2. The reader list of this feature is
the literal-path list; MG-1006's dynamic trace remains the census of record and is re-run by the lead after both
groups reach round8/integ.

## Clarifications

### Session 2026-12-09

Autonomous run (lead rule: no blocking questions); each answer is the recommended option, recorded as a reversible
default.

- Q: Which bytes does the manifest SHA-256 cover, given that Windows checkouts convert LF to CRLF? → A: The digest is
  taken over the file bytes with every CRLF pair replaced by LF (equal to the Git blob bytes of these text files); the
  build keeps embedding the working-copy bytes unchanged, so each platform embeds exactly what it embedded before the
  move (Windows outputs byte-identical). No `.gitattributes` rule is added for `resources/` in this feature.
- Q: How is each icon listed: one row per icon or one row for the folder? → A: One row per icon, id
  `design.icon.<file stem>`; the embed keeps the sorted file-name order of the old folder glob.
- Q: What stable id format is allowed? → A: Lower-case dotted words, each `[a-z0-9][a-z0-9-]*`, for example
  `design.tokens`, `design.icon.not-saved`, `ux.ia-catalogue`; any other id is refused.
- Q: Which schema versions are known? → A: `schema_version` 1 for every resource kind in this feature (design tokens,
  icon, IA catalogue); any other value is refused as unknown.
- Q: Where does the manifest validation run so that its refusals can be tested without a product build? → A: In one
  CMake module whose validation step can also run as a script (`cmake -P`) on a given manifest and output folder; the
  product configure and the negative tests call the same code.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Product resources live in one canonical tree (Priority: P1)

The resource engineer finds every product resource that the build embeds (design tokens, the original icons, the
information-architecture catalogue) in one tree `resources/` at the repository root, listed in one manifest, and no
longer in the documentation folders. Removing or editing documentation can no longer change the product.
(R8F07-AC01.)

**Why this priority**: the documentation is being cut to fewer than 40 documents (F43); product bytes must not depend
on it first.

**Independent Test**: after the move the built product embeds exactly the same bytes as before: the digests of the
three resources and of every icon equal hand-entered values recorded before the move, and the palette, icon and shell
catalogue tests still pass.

**Acceptance Scenarios**:

1. **Given** the resources were moved with their bytes unchanged, **When** the product is configured and built,
   **Then** the embedded token, icon and catalogue bytes equal the pre-move bytes (same SHA-256 per file, same icon
   names and order, same generated symbol names).
2. **Given** the manifest, **When** it is read, **Then** it lists every embedded resource once with its stable id,
   relative path, schema version, SHA-256, consumer target and mode.
3. **Given** the documentation folders that used to hold the files, **When** the tree is searched, **Then** no copy of
   the three resources remains there (no hidden prose copy).

---

### User Story 2 - A broken resource stops the build with a clear reason (Priority: P1)

A developer who deletes a resource, edits it without updating the manifest, or writes a malformed manifest row sees the
configure step stop with a message naming the resource id, the manifest row and the path, and nothing is half-embedded.
(R8F07-AC01 negative, R8F07-AC06.)

**Why this priority**: a silent fallback or a partial embed would ship a product with missing or wrong assets.

**Independent Test**: a script test runs the manifest validation on planted manifests in a scratch folder (no product
build): each malformed case is refused with the expected reason and location, and no generated file is written.

**Acceptance Scenarios**:

1. **Given** a manifest row whose file is missing, **When** configure validates the manifest, **Then** it fails with
   `resources: row <n> (<id>): missing file <path>` and writes no generated file.
2. **Given** a file whose bytes differ from the manifest SHA-256, **When** validated, **Then** it fails with the id,
   the path and both digests.
3. **Given** a manifest with the wrong schema string, a row with an unknown schema version, a duplicate stable id, an
   absolute path or a path with a `..` segment, **When** validated, **Then** each is refused with the row index and id,
   and no generated file is written (no partial registration).
4. **Given** a valid manifest, **When** validated, **Then** validation passes and the generated sources are written.

---

### User Story 3 - The evidence build record names the new inputs (Priority: P2)

The evidence build record (`mg_evidence build-record`) classifies a change to an embedded resource as a build-input
change. It recognises the `resources/` paths for new records, while older records and the frozen MG-769 record keep the
paths they recorded.

**Why this priority**: a moved input that the record no longer sees would let a build-input change pass unnoticed.

**Independent Test**: the build-record test plants changes under `resources/` and under the old documentation paths:
both are reported as build-input changes; the frozen record is not touched.

**Acceptance Scenarios**:

1. **Given** a change to `resources/design/tokens.json`, an icon under `resources/design/icons/` or
   `resources/ux/ia-catalogue.json`, **When** the build record compares two revisions, **Then** it reports a changed
   build input with that path.
2. **Given** a change to the old documentation paths (as in revisions before the move), **When** compared, **Then** it
   is still reported as a build input (history stays explainable).
3. **Given** the change set of this feature, **When** inspected, **Then** no file under `.autonomy/evidence` and no
   frozen MG-769 record file is modified.

---

### User Story 4 - Prompt ids stay embedded and unknown ids are refused (Priority: P2)

The orchestration engineer keeps the model prompts as embedded, versioned catalogue entries (they never lived in the
documentation at run time). A lookup of an unknown prompt id or version is refused with `orch.prompt.unknown` and no
fallback text; the structured request sent to a (mock) provider for every approved prompt stays byte-identical.
(R8F07-AC03.)

**Why this priority**: a missing prompt must never be replaced by arbitrary prose.

**Independent Test**: a core test renders each catalogue prompt through the strict lookup and compares the text
digests to the hand-pinned values already in the prompt kit test; an unknown id and an unknown version are refused with
the code and no text; a mock planner request built before and after carries the same system and user bytes, with no
credential in it.

**Acceptance Scenarios**:

1. **Given** a known (id, version), **When** looked up strictly, **Then** the entry is returned and its text digest
   equals the pinned digest.
2. **Given** `nope` or `plan.system` version 9, **When** looked up strictly, **Then** the result is the error
   `orch.prompt.unknown` naming the id and version, and no text is returned.
3. **Given** the mock planner request of a fixed brief, **When** built, **Then** its system and user text equal the
   committed digests, and the request contains no API key or credential field value.

### Edge Cases

- Line endings: a checkout that converts `\n` to `\r\n` in `resources/` still passes the digest check, because the
  digest folds CRLF to LF; the build embeds the working-copy bytes, as before the move (Clarifications, first answer).
- An icon added to the folder but not to the manifest is not embedded silently: configure fails naming the unlisted
  file.
- A manifest row with mode `install` and no installed consumer yet is allowed (validated, not embedded).
- The old documentation paths still appear in historical records (ledger scope text, frozen specs, inventories); those
  are history and are not rewritten.
- Generated documentation views (design-system.md tables, ia-catalogue.md) stay where they are and are generated from
  the moved files.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The repository MUST hold the design tokens at `resources/design/tokens.json`, the 16 original icons at
  `resources/design/icons/*.svg` and the IA catalogue at `resources/ux/ia-catalogue.json`, moved with their bytes
  unchanged, and MUST NOT keep a copy at the old documentation paths.
- **FR-002**: `resources/MANIFEST.json` (schema `mg.resources.manifest/1`) MUST list every product resource once with
  `id` (lower-case dotted words), `path` (relative, forward slashes), `schema_version` (1), `sha256` (over the bytes
  with CRLF folded to LF), `consumer` and `mode` (`embed` or `install`); each icon has its own row.
- **FR-003**: Configure MUST validate the whole manifest before writing any generated source and MUST fail, naming the
  row and id, on: missing file, SHA-256 mismatch, wrong manifest schema, unknown `schema_version`, duplicate id,
  absolute path, `..` segment, unknown mode, unknown kind, an id outside the id format, and a file in an embedded
  folder that no row lists. Each problem line has the form `resources: row <n> (<id>): <reason>` (manifest-level
  problems: `resources: <reason>`); every problem is reported, not only the first.
- **FR-004**: The embedded token, icon and catalogue data MUST keep the same generated symbol names, byte contents,
  icon names and icon order as before the move.
- **FR-005**: Editing a listed resource or the manifest MUST re-run configure (configure dependency), as the old embed
  did.
- **FR-006**: The evidence build record MUST classify changes to the `resources/` embedded paths and to the manifest as
  build-input changes, and MUST keep classifying the old documentation paths the same way for older revisions.
- **FR-007**: Every in-repo consumer of the moved files (repository checks for artwork, design tokens and the IA
  catalogue; test arguments and compile definitions; GUI tests; the CLI parity check) MUST read the `resources/` paths.
- **FR-008**: The prompt catalogue MUST offer a strict lookup that returns `orch.prompt.unknown` (naming id and
  version) for an unknown id or version, and the product's internal prompt renders MUST use it instead of
  dereferencing a missing entry; no fallback text is produced.
- **FR-009**: The structured prompt payload of every existing prompt MUST stay byte-identical (text digests pinned in
  the existing prompt kit test unchanged), and a mock provider request MUST carry no API key or credential value.
- **FR-010**: The change MUST NOT edit the frozen MG-769 record, `.autonomy/evidence`, registration files, the paper
  folder or any gated spec folder.

### Key Entities

- **Resource**: a product data file with a stable id (for example `design.tokens`), a relative path, a schema version,
  a SHA-256, a consumer target and a mode.
- **Resource manifest**: the single list of resources the build, install and tests use.
- **Prompt entry**: an embedded (id, version, text) prompt with a text digest; looked up strictly.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 18 resource files (1 token file, 16 icons, 1 catalogue) have SHA-256 values after the move equal to the 18
  hand-entered values recorded before it; 0 differ.
- **SC-002**: 11 planted malformed manifests (missing file, digest mismatch, wrong manifest schema, unknown schema
  version, duplicate id, bad id, absolute path, traversal path, unknown mode, unknown kind, unlisted icon) are each
  refused with the expected reason; in all 11 the generated-output folder stays empty; the valid manifest passes.
- **SC-003**: 0 tracked files under the three old documentation locations are product resources after the change.
- **SC-004**: every prompt catalogue entry keeps its pinned digest (0 changed); 2 unknown lookups are refused with
  `orch.prompt.unknown` and return no text.
- **SC-005**: the build-record test reports all three planted `resources/` changes and the three old-path changes as
  build-input changes.

## Assumptions

- Prompts stay C++ text (planning note open question 1, default kept): they are already not read from documentation;
  AC03 is a parity proof plus the unknown-id refusal.
- Licence texts (`docs/licenses`) stay where they are in this feature; they are install inputs handled with the install
  test of MG-1020 or by F43 (planning note open question 2 deferred, recorded as a reversible default).
- Generated documentation views keep being written into docs until F43 decides (planning note open question 3).
- Builds and tests run only through the build and test token wrappers; no timing measurement is taken.
