# Feature Specification: Simple public docs layout (RP-186)

**Feature Directory**: `specs/rp-186-doc-layout`
**Created**: 2026-12-05
**Status**: Draft
**Input**: Owner direction (2026-12-05): simplify the repo layout by moving every markdown page that is not standard
GitHub-project documentation into `docs/lab`, and trim the kept public pages in place. The public repo keeps
`README.md`, `LICENSE`, `CONTRIBUTING.md` and a brief `docs/` (about 14 hand-written pages plus the generated
`docs/mcp/tool-catalog.md`). Moved pages go to `docs/lab/reference/<current path under docs/>`; the Spec Kit process
page goes to `docs/lab/process/`. The studio command catalog, the MGL model reference and the campaigns guide move to
the lab. No `SECURITY.md`. Detail cut from a public page is kept in a lab copy, never deleted.

Approved plan (read-only inputs, gitignored): `out/rp186/summary-v2.md` (public tree, trim plan per page, check
strings), `out/rp186/classification-v2.csv` (decision per file, 128 files), `out/rp186/references-v2.md` (123
non-markdown references, fixed by engineering, not here).

## Context

`docs/` outside `docs/lab` and `docs/licenses` holds 62 markdown pages (about 9,900 lines) plus 245 lines of root
README/CONTRIBUTING. Most of them are engineering records, generated internals tables, evidence logs and owner
procedures, mixed with the handful of pages a user of the studio, the CLI or the MCP server needs. A first-time reader
cannot tell which page to read. The research layout review (RP-186 v1/v2) classified every markdown file and the owner
approved the v2 layout.

The research session may not change product code, tests, CMake or checks. Many checks and tools read the moved pages
by path or look for exact strings in them; those readers are listed for engineering in a follow-up file and fixed in
engineering's own change. Until that lands, some `docs.*`/`governance.*` checks are expected to fail on this branch.

## Clarifications

### Session 2026-12-05

Autonomous run: every question resolved with the recommended default (reversible research-lead decision).

- Q: How is the full original of a merged page kept, and how of a trimmed kept page? → A: A merged page is renamed
  (history follows) to `docs/lab/reference/<path>` unchanged except links; a trimmed kept page stays in place (its
  history stays with the public page) and a full copy of its pre-trim text is added at `docs/lab/reference/<path>`;
  root files go to `docs/lab/reference/root/`.
- Q: Which `docs/lab` pages get their links rewritten? → A: Every markdown file under `docs/lab` whose relative link
  resolved before the change and would break because its target moved; only the link target changes. Paths quoted as
  plain text (not links) in lab records, `specs/**` and `.autonomy/**` stay as historical text.
- Q: Is `scripts/README.md` trimmed? → A: No. It is a folder readme required by a repo check and lives under
  `scripts/`; it stays unchanged in this feature (a later cleanup may trim it). Its links to moved pages are fixed.
- Q: Where must a plan check string live when the plan says "keep or retarget"? → A: On the public page when it states
  real product behaviour (recorded fields, online-offer statements, exit table, supported revisions, release-hold and
  research-preview wording, counts markers, verify sessions); otherwise in the full lab copy, which always contains
  the original text. The follow-up names the location of each.
- Q: What counts as a broken link for SC-003? → A: A relative markdown link (inline `[text](path)` form, anchors
  ignored, external URLs ignored) whose path does not exist on disk; links inside code fences are ignored.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A newcomer finds the right page (Priority: P1)

A person who has just opened the repository wants to install, build and use the studio, the CLI or the MCP server.

**Why this priority**: This is the reason for the change; every other story protects what already exists.

**Independent Test**: Open `README.md` and `docs/README.md`; every listed page exists, is short and user-facing, and
together they cover getting started, build, studio, AI providers, engines, privacy, troubleshooting, CLI, MCP, MGL,
architecture and samples.

**Acceptance Scenarios**:

1. **Given** the repository root, **When** a reader lists `docs/` outside `docs/lab` and `docs/licenses`, **Then**
   it holds only the public pages of the approved tree (about 14 hand-written pages, the generated MCP tool catalog,
   folder readmes and data files).
2. **Given** `docs/README.md`, **When** a reader follows each entry, **Then** each link resolves and the page reads
   as user documentation (no feature ids, round names or agent/process talk).
3. **Given** `README.md`, **When** a reader looks for build, quick start and the docs list, **Then** they are present
   and the page is about 80 lines or fewer than before.

---

### User Story 2 - Nothing written is lost (Priority: P1)

A maintainer or researcher needs the detail that left the public pages (evidence tables, per-feature notes, owner
procedures, generated internals tables).

**Why this priority**: The owner rule is "move, never delete".

**Independent Test**: For every moved, merged or trimmed page, a full copy of the original exists under
`docs/lab/reference/` (or `docs/lab/process/`) and `git log --follow` on a moved page shows its earlier history.

**Acceptance Scenarios**:

1. **Given** a page classified `move`, **When** the change lands, **Then** it exists at its target with identical
   content apart from fixed relative links, and git records it as a rename.
2. **Given** a page classified `merge-into` or a kept page that is trimmed, **When** the change lands, **Then** the
   full original text is at `docs/lab/reference/<original path>` and the public page holds the trimmed or merged text.

---

### User Story 3 - Links keep working (Priority: P1)

A reader clicking any relative markdown link in a public page, a moved page or a live lab page reaches an existing
file.

**Independent Test**: A throwaway link checker (standard library only, outside the tracked tree) reports zero broken
relative links in the public pages and the moved pages, and no link that pointed at a moved page and worked before is
broken afterwards anywhere in `docs/`, `README.md` and `CONTRIBUTING.md`.

**Acceptance Scenarios**:

1. **Given** a link that resolved before the change, **When** its target moved, **Then** the link is rewritten in the
   same commit as the move.
2. **Given** historical records (`specs/**`, `.autonomy/**`), **When** they mention old paths, **Then** they are left
   unchanged as records.

---

### User Story 4 - Engineering can finish the switch (Priority: P2)

The engineering session must repoint code, tests, tools and checks that read the old paths or strings.

**Independent Test**: `docs/lab/process/rp186-engineering-followup.md` lists every non-markdown reference as
`file:line → new path`, line numbers against this branch's base, grouped by owning file and by engineering slot, plus
where each required check string now lives.

**Acceptance Scenarios**:

1. **Given** the follow-up file, **When** engineering applies it, **Then** no reference to an old path remains outside
   historical records.
2. **Given** a check string named in the plan, **When** engineering looks it up in the follow-up, **Then** it finds
   the file that now holds it.

### Edge Cases

- A kept page links to a page that moves: the link is rewritten to the lab copy, or to the public page that absorbed
  the content.
- A moved page links back to a kept page or a data file that stays (`../guides/x.md` from
  `docs/lab/reference/guides/`): the link is rewritten to the real relative path.
- A merged page was linked: links from public pages go to the public page that absorbed it; links from lab pages and
  moved pages go to the full lab copy (so their section anchors keep working).
- A link carries a section anchor that the trimmed public page no longer has: the link goes to the full lab copy,
  which keeps the section.
- A page under `docs/lab` links into `docs/` (for example the owner walkthrough): its link to a moved page is rewritten.
- Image links (`docs/guides/images/`) used only by the quickstart stay valid.
- A check string required by a test sits in a section that the trim removes: it stays either on the public page (if it
  states real product behaviour) or in the lab copy, as the plan says, and the follow-up names the location.
- The plan was written against an earlier main: any page that changed since is re-read before it is moved or trimmed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every markdown file classified `move` in the approved classification is moved with history-preserving
  renames to `docs/lab/reference/<path under docs/>`, except `docs/process/speckit.md`, which goes to
  `docs/lab/process/speckit.md`.
- **FR-002**: Every file classified `merge-into` is moved with a history-preserving rename to
  `docs/lab/reference/<path under docs/>` (full original kept), and its user-facing content is folded into the named
  public page in a shorter form.
- **FR-003**: Every kept public page that the plan trims keeps its full pre-trim text at
  `docs/lab/reference/<path under docs/>` (root files at `docs/lab/reference/root/<name>`), and the public page holds
  the trimmed text described in the plan's trim table.
- **FR-004**: New public pages `docs/cli/README.md`, `docs/mcp/README.md` and `docs/architecture/README.md` are written
  from the merged sources; `docs/README.md` becomes an index of the public pages.
- **FR-005**: Public pages are brief, plain and user-facing: no MG/RP ids, round names, ledger or agent/process talk.
  One exception: the `## Status` section of `README.md` keeps the round and record markers and the per-round record
  breakdown that an existing passing check requires (at most five lines).
- **FR-006**: Every relative markdown link in public pages, moved pages, merged copies and every `docs/lab` page that
  pointed to a moved file resolves after the change; links are fixed in the same commit as the move that broke them.
- **FR-007**: The `Supported revisions:` line of the MCP protocol page appears byte-identical in `docs/mcp/README.md`
  (and stays in the moved protocol page).
- **FR-008**: Every check string listed in the plan's trim table stays present in the location the plan names (public
  page or lab copy), and the follow-up file lists where each one now lives.
- **FR-009**: `docs/lab/process/rp186-engineering-followup.md` lists every non-markdown reference to a moved, merged or
  trimmed path as `file:line → new path`, with line numbers re-checked against this branch's base, grouped by owning
  file and by the two engineering slots (A: generators, data paths, product strings and comments; B: prose checks and
  docs link-check scope additions for `docs/cli` and `docs/architecture`), including the agreed product-string targets
  (`production_midi.cpp:476` → `docs/guides/professional.md#export`; `adherence_cli.cpp` → `docs/cli/README.md`).
- **FR-010**: Nothing outside the allowed set is edited: no product source, CMake, presets, tests, tool code, `.claude`,
  `.specify`, `CLAUDE.md`, `.github`, script code, or other features' spec directories. Test fixtures, licenses, guide
  images, JSON data under `docs/` and existing `docs/lab` organisation stay where they are.
- **FR-011**: No `SECURITY.md` is added. No tracked Python is added; any helper lives in the gitignored `out/` folder.
- **FR-012**: The change is delivered on its own branch in scoped commits (one per Spec Kit step and per move group),
  pushed, not merged into main. Committed text carries no personal paths and no co-author or AI attribution.
- **FR-013**: The state of the existing doc-related checks is measured on the branch base and on the final branch;
  every check that passes on the base and fails on the branch is listed with its reason in `status.md` and in the
  follow-up file.

### Key Entities

- **Public page**: a markdown page outside `docs/lab` that a user of the product reads.
- **Lab copy**: the full original of a moved, merged or trimmed page under `docs/lab/reference/` or `docs/lab/process/`.
- **Check string**: exact text that an existing test or check looks for in a page.
- **Non-markdown reference**: a path or page name in code, CMake, tests, tools or JSON that names a moved page.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Markdown pages in `docs/` outside `docs/lab` and `docs/licenses` drop from 62 to at most 20 (public
  pages, generated tool catalog and folder readmes), and their total lines plus root README/CONTRIBUTING drop from
  about 10,100 to at most 3,000.
- **SC-002**: 100% of files classified move or merge-into exist under `docs/lab/reference/` or `docs/lab/process/`,
  and 100% of moves are recorded by git as renames.
- **SC-003**: Zero broken relative links in public pages and moved pages, and zero newly broken links anywhere in
  `docs/`, `README.md` and `CONTRIBUTING.md` compared with the branch base.
- **SC-004**: 100% of the plan's check strings are present at the stated location; the `Supported revisions:` line is
  byte-identical in the public MCP page.
- **SC-005**: The follow-up file covers 100% of the non-markdown references found by a fresh search on the branch base.
- **SC-006**: Zero files changed outside the allowed set (FR-010), verified on the final branch diff.

## Assumptions

- The approved v2 plan is the source of truth; departures are recorded with reasons in `status.md` and the hand-off.
- Root files trimmed in place keep their full originals at `docs/lab/reference/root/README.md` and
  `docs/lab/reference/root/CONTRIBUTING.md` (a mirror of `docs/` paths cannot hold root files).
- `scripts/README.md` and `scripts/experiments/README.md` are folder readmes that stay unchanged apart from link
  fixes (see Clarifications); `examples/README.md` likewise.
- Checks that read moved paths will fail on this branch until engineering's follow-up lands; this is expected and
  reported, not fixed here.
- `docs/lab/**` is not link-checked by the product checks; the throwaway checker covers it for this change.
