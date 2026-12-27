# Feature Specification: Documentation count and link checks

**Feature Branch**: `round8/mg-1054-1058-findings` (MG-1053 taken on this branch by the lead's instruction)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1053 F44 Documentation count and link checks (Round 8 G12, Wave 2, start PRE). A repository check
that counts the project's documents and validates their links, proven on planted roots only. The real count applies
after F43 (MG-1087 final documentation pruning); the check is not run as a gate on the live tree in this feature.
Acceptance R8F44-AC01..AC06 (round8-master-plan.md section 6). Predecessor MG-1006 (read trace, merged).

## Clarifications

### Session 2026-12-10

- Q: Is the check registered as a CTest run on the live tree in this feature? → A: No. Only the self-test on planted
  roots and the disposable-repository test are registered; the live-tree count is wired by F43 (MG-1087).
- Q: Do text files used as test data (for example `.txt` fixtures) count as documents? → A: Yes, unless a `data` rule
  in the rules file names them with a reason; there is no folder exemption.
- Q: Do generated documents count differently from hand-written ones? → A: No; a generated document in the tree is a
  document like any other.
- Q: How are product readers named for the native-independence part? → A: By a repeatable `--product-reader NAME`
  option matching the reader column of the reads file; a reads file given without any product reader is an input
  error (exit 2).
- Q: What is the subcommand name and output? → A: `mg_repo_check docs-count`; stdout lists counted, exempt, unknown
  and defect lines and a summary `docs-count: <n> of max <m>`; with `--out DIR` it also writes `DIR/counted.txt`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The documentation count is exact and has no loophole (Priority: P1)

A reviewer preparing the final documentation set (owner goal: at most 39 documents) runs the count on a candidate
tree and gets the exact list of counted documents and a pass or fail against the limit. Documents count wherever
they live: the docs tree, the repository root and any other folder.

**Why this priority**: the owner's limit is the acceptance of F43; the count must not be gamed by placement.

**Independent Test**: planted trees with 39 and 40 ordinary documents spread over the docs tree, the root and other
folders.

**Acceptance Scenarios** (R8F44-AC01):

1. **Given** a planted tree with 39 eligible documents (some in the docs tree, some at the root, some elsewhere),
   **When** the count runs with limit 39, **Then** it passes and prints the exact sorted list of the 39 paths.
2. **Given** the same tree plus a 40th document, **When** the count runs, **Then** it fails, naming the count 40, the
   limit 39 and the full list.
3. **Given** 39 documents in the docs tree and a 40th at the root (or 20 + 20 split differently), **Then** the result
   is the same fail: the docs tree and the root are one union (no loophole).

---

### User Story 2 - Moved prose still counts (Priority: P1)

A guide renamed or moved into a data folder still counts, or is reported as unknown and fails; there is no hidden
exemption by folder.

**Why this priority**: a move into another folder must not take a guide out of the owner's limit.

**Independent Test**: planted tree with an ordinary guide moved into a test data folder and a prose file given a
non-document extension.

**Acceptance Scenarios** (R8F44-AC02):

1. **Given** an ordinary guide moved from the docs tree into a data folder with its document extension, **Then** it
   is still counted.
2. **Given** a prose file with a non-document extension (a Markdown heading on its first non-blank line), not
   declared as data, **Then** it is reported `unknown` and the check fails.
3. **Given** a data folder, **Then** no folder-level exemption exists: only exact rules listed in the rules file
   exempt a path.

---

### User Story 3 - Only approved tool configuration is exempt (Priority: P1)

Spec Kit and Claude tool configuration (for example `.specify/` templates and `.claude/` skill files) are exempt
only when listed in the approved rules; a guide disguised as tool configuration is caught.

**Why this priority**: tool configuration is the one exemption, so it must not become a hiding place.

**Independent Test**: planted tree with real-looking `.specify`/`.claude` configuration listed in the rules and a
guide placed under `.claude/` that is not listed.

**Acceptance Scenarios** (R8F44-AC03):

1. **Given** tool configuration files that match an approved exemption rule (exact path or a rule pattern with a
   reason), **Then** they are listed as exempt with the rule and not counted.
2. **Given** a guide placed in a tool configuration folder that no rule names, **Then** it is counted (and the
   output names it as counted, not exempt).
3. **Given** a rule without a reason, or a rule that exempts a whole top-level folder (`docs/**`, `**`, `*`),
   **Then** the rules file is refused as an input error.

---

### User Story 4 - Links are checked offline (Priority: P2)

Every counted document's local links are checked: target file present and anchor present; source-commit links name
a full commit id. No network fetch happens; external links are listed as not checked.

**Why this priority**: a broken link misleads a reader, but it does not break the limit itself.

**Independent Test**: planted documents with a broken local anchor, a missing local file, a short or malformed
commit id in a source link, a valid one and an external link.

**Acceptance Scenarios** (R8F44-AC04):

1. **Given** a link to `guide.md#missing-heading`, **Then** the report names the file, line and the unresolved anchor.
2. **Given** a source link `.../blob/<commit>/path` whose commit is not a full 40-hex id, or not in the supplied list
   of known commits when one is given, **Then** the report names it as an unresolved source commit.
3. **Given** an `https://` link to another site, **Then** it is listed as `external (not checked)`; the check opens
   no network connection.

---

### User Story 5 - Active specs are absent and their history is cited (Priority: P2)

On a merge candidate after retirement, no active `specs/` folder remains, and every cited spec path names the commit
where it can still be read.

**Why this priority**: retired specs must stay readable through their commit, without a copy in the tree.

**Independent Test**: planted tree with and without a `specs/` folder, and a citations file with full and malformed
commit ids; a disposable git repository proves the cited commit is reachable.

**Acceptance Scenarios** (R8F44-AC05, shared execution with R8F02-AC04, distinct assertion kept):

1. **Given** spec absence is required and a `specs/` file is present, **Then** the check fails naming it.
2. **Given** no `specs/` files and a citation for each retired spec path with a full commit id, **Then** it passes.
3. **Given** a citation with a malformed id, or a cited path still present, or (in the disposable repository) a
   commit that is not reachable, **Then** it fails naming the citation.

---

### User Story 6 - Native paths do not read the documents (Priority: P2)

The documents are never product inputs: a read trace of native product programs shows no read of a counted
document.

**Why this priority**: documentation is never a product input; a read would make a document part of the product.

**Independent Test**: planted read traces (the MG-1006 `reads.tsv` format) with and without a product read of a
counted document.

**Acceptance Scenarios** (R8F44-AC06, shared execution with R8F42-AC02, distinct assertion kept):

1. **Given** a reads file where no product reader read a counted document, **Then** this part passes.
2. **Given** a planted product read of a counted document, **Then** it fails naming the reader and the path.
3. **Given** the check runs, **Then** it changes no file outside its output folder (no change to product inputs).

### Edge Cases

- Empty tree: count 0, passes.
- Paths with spaces or non-ASCII names count once, printed in UTF-8.
- A document reachable by two links counts once.
- Licence and legal files at the root (LICENSE, NOTICE) count as documents unless a rule exempts them with a reason.
- Files below `out/`, `build/`, `.git/`, `.claude/worktrees/` and any `r6-holdout*` folder are never read; the rest of
  `.claude/` and `.specify/` is classified like any other folder (tool configuration is exempt only by rule).
- A rules file or reads file that cannot be read is an input error (exit 2), never a pass.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The check MUST list every repository file (git file list when given, else a walk with the existing
  pruning) and classify each as `document`, `exempt` (with its rule), `unknown` or `other`.
- **FR-002**: A file is a `document` when its extension is one of `.md`, `.markdown`, `.rst`, `.adoc`, `.txt`,
  `.html`, `.htm`, `.org`, `.tex`, or its file name without extension is `README`, `LICENSE`, `NOTICE`, `CHANGELOG`,
  `CONTRIBUTING`, `SECURITY`, `CODE_OF_CONDUCT` (any extension or none, in any folder), wherever it lives, unless an exemption rule
  matches it.
- **FR-003**: A file is `unknown` when it is not a document by FR-002, is valid UTF-8 text, and its first non-blank
  line starts with `# ` followed by text (Markdown heading) and no rule declares it data; `unknown` files fail the
  check.
- **FR-004**: Exemption rules come from a TSV rules file (`<pattern>\t<kind>\t<reason>`, kind `tool-config` or
  `data`); a pattern is an exact path or a glob with `*` and `**`; a missing reason, an unknown kind, or a pattern
  that matches every path or a whole top-level folder is an input error. There is no built-in folder exemption.
- **FR-005**: The count MUST be the number of `document` files; it passes when count <= the limit (default 39,
  option `--max`), and always prints the sorted list of counted paths, the exempt paths with their rule, and the
  unknown paths.
- **FR-006**: For each counted Markdown document the check MUST report broken local links (missing target, missing
  anchor) with file and line, source-commit links (an `https://github.com/<owner>/<repo>/` link followed by
  `blob/<id>/`, `tree/<id>/` or `commit/<id>`) whose commit is not a 40-hex id or not in the optional known-commit
  list, and list external links as `external (not checked)`; it opens no network connection.
- **FR-007**: With `--require-no-specs` the check MUST fail for every file under `specs/`, and with a citations file
  (`<path>\t<commit>`) MUST fail for each citation whose commit is not 40 hex or whose path is still present.
  Reachability of the cited commit is proven by the disposable-repository test.
- **FR-008**: With a reads file (MG-1006 `reads.tsv`: reader, path, status, dynamic) and one or more
  `--product-reader NAME` options (a reads file without any is an input error), the check MUST fail for each read by a product reader of a counted document, and for each product reader the reads file marks `not traced` (no evidence is not "no reads").
- **FR-009**: The check is the subcommand `mg_repo_check docs-count`; it prints the counted, exempt and unknown paths,
  the defects and `docs-count: <n> of max <m>`, and with `--out DIR` writes `DIR/counted.txt`. It is read-only except for its optional output folder, offline, starts no process, and exits
  0 (pass), 1 (defects) or 2 (input error) per the repo_check exit table.
- **FR-010**: Every behaviour is proven on planted roots in a self-test and one disposable-repository test; no test
  runs the count on the live tree.

### Key Entities

- **Classification**: path, class (document, exempt, unknown, other), rule when exempt.
- **Exemption rule**: pattern, kind, reason.
- **Link defect**: file, line, target, reason (missing file, missing anchor, bad commit).
- **Citation**: retired path, commit id.
- **Product read**: reader, path.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted trees, 39 documents pass and 40 fail in 100% of placements (docs tree only, root only,
  split, other folders).
- **SC-002**: The moved guide is counted and the disguised prose is reported (2 of 2); only rule-listed tool config is
  exempt (planted disguised guide caught, 1 of 1).
- **SC-003**: All planted broken links (missing anchor, missing file, bad commit) are reported with file and line
  (3 of 3) and 0 network connections are opened.
- **SC-004**: Spec presence, malformed citation, present cited path and unreachable commit each fail; the clean case
  passes (5 of 5).
- **SC-005**: A planted product read of a document fails, a clean trace passes (2 of 2), and no file outside the
  output folder changes.
- **SC-006 (evidence)**: SC-001..SC-005 are shown by the planted cases inside `governance.r6_repo_check_helpers`,
  `governance.repo_check_helpers_shard2` and `governance.repo_check_helpers_shard3`. The disposable repository with an unreachable
  commit (SC-004) runs nowhere today; it belongs to MG-1099.

## Assumptions

- The real count on the live tree waits for F43 (MG-1087); until then the check is only exercised on planted roots and
  is not registered as a gate on the live tree.
- The approved rules file for the live tree is written by F43; this feature ships the format and planted rules only.
- Reachability of cited commits needs git, so it is proven in a disposable repository by a CMake test script; the
  check itself starts no process.
- R8F02-AC04 and R8F42-AC02 own their full executions; this feature keeps only its distinct assertions.
