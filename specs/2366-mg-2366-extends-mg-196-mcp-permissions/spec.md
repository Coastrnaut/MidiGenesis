# Feature Specification: MCP resources offered and read only under a read-only grant (MG-2366, extends MG-196)

**Feature Branch**: `feat/r7-g134-roles` (spec directory `2366-mg-2366-extends-mg-196-mcp-permissions`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-2366, a rule-8 addition to the passed MG-196 (MCP permissions; its spec folder is not changed).
Acceptance AC-1: "send only listed resource read only grant @ mcp-tool-reply [extension]. Test backlog.r8_093.ac01
[fail: planted: MG-196 behaviour reverted to its passed state, so this ask fails]".

Reading of AC-1: the MCP server sends a resource's content only when that resource is one it currently lists to the
client, and the only permission any resource ever needs is a read-only grant.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended, reversible default.

- Q: Should a refused read of an existing but unlisted resource keep the `mcp.permission.denied` reason, or look exactly like an unknown address? → A: Keep the reason (MG-196 contract and its tests rely on it; hiding it is a separate, later choice).
- Q: Does the rule apply to every server that uses the shared MCP server code (the command-line server and the workspace server)? → A: Yes, one rule in the shared server; both servers grant both read capabilities by default, so their output is unchanged.
- Q: Should prompts that mention a resource address be hidden or rewritten when `catalog.read` is withdrawn? → A: No; prompts are a separate list gated by nothing in MG-196, and this id changes resources only (out of scope, recorded as such).

## What already exists (MG-196, MG-197, MG-1032)

- The server has four fixed resources (the MGL guide, the MGL schema, the engine catalog and the composer workflow) and
  one resource template (the summary of a project opened in a workspace session, addressed by opaque session and
  project ids).
- Reading a fixed resource needs the `catalog.read` capability and reading a project summary needs `score.read` (also
  inside the session's restriction, when the session has one). Without it the read is refused as "not available" with
  the reason `mcp.permission.denied`.
- The list of resources and the list of templates are always sent in full, whatever is granted. A client whose
  `catalog.read` was withdrawn by the embedding application is offered four resources it cannot read.
- Both read capabilities are default grants, so every ordinary server (the command-line server, the workspace server)
  grants them.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A client is offered only what it may read (Priority: P1)

An embedding application starts the server for a client that should not see the engine catalog or guides (it withdraws
`catalog.read`). The client asks for the resource list and gets an empty list; asking for any guide by its address
gets the same "not available" answer as before. When the application grants `catalog.read` again, the four resources are
listed and readable.

**Why this priority**: it is the whole acceptance: what is sent and what is listed must agree.

**Independent Test**: run the server in-process with `catalog.read` withdrawn, list and read; grant it back, list and
read again.

**Acceptance Scenarios**:

1. **Given** a server whose policy lacks `catalog.read`, **When** the client lists resources, **Then** the list is
   empty, and **When** it reads `midigenesis://guide/mgl/v1`, **Then** it gets the not-available reply with reason
   `mcp.permission.denied` and no content.
2. **Given** the same server after `catalog.read` is granted, **When** the client lists resources, **Then** all four
   fixed resources are listed, and each one listed reads with content.
3. **Given** a server whose policy lacks `score.read`, **When** the client lists resource templates, **Then** the
   project-summary template is not listed, and a read of an opened project's summary is refused with
   `mcp.permission.denied`.

---

### User Story 2 - A session restricted without score.read cannot read summaries (Priority: P2)

A session opened with a restriction that leaves out `score.read` cannot read its project summary even though the server
grants `score.read`. This keeps the MG-196 behaviour and is checked again so the new list rule cannot loosen it.

**Why this priority**: the restriction narrows and never widens; the new rule must not change that.

**Independent Test**: open a session restricted to `workspace.session` only, open a project, read its summary.

**Acceptance Scenarios**:

1. **Given** a restricted session without `score.read`, **When** the client reads that session's project summary,
   **Then** it is refused with `mcp.permission.denied` and no content.

---

### User Story 3 - Every resource needs only a read-only grant (Priority: P2)

A reviewer wants proof that no resource can ever be gated behind, or open, a writing capability.

**Why this priority**: "read only grant" in the acceptance: resources are never a path to mutation or export.

**Independent Test**: walk the resource table and the template: each declares exactly one capability and it is
`catalog.read` or `score.read`.

**Acceptance Scenarios**:

1. **Given** the resource table, **When** the check walks it, **Then** each fixed resource and the template declares
   exactly one capability, that capability is one of the default read grants, and none declares `candidate.write`,
   `export.render` or `project.mutate`.

### Edge Cases

- A URI that names no resource at all gets the unchanged not-found reply (no permission reason), so a client cannot tell
  a refused resource from a mistyped one except through the reason it was already given in MG-196.
- A URI longer than the limit is not found, as before.
- With the default policy (every read capability granted) the list, the template list and every read are byte-identical
  to the MG-196/MG-197 output, so the stdio interop goldens stay as they are.
- Withdrawing and granting a capability between two list calls changes the next list at once; there are no change
  notifications (MG-197 declares none).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The resource list MUST contain only the fixed resources whose declared read capability is granted by the
  server policy.
- **FR-002**: The resource template list MUST contain the project-summary template only when `score.read` is granted by
  the server policy.
- **FR-003**: A resource read MUST return content only for a URI that the current lists offer to this client (a listed
  fixed resource, or a project summary of an opened project in a session whose restriction, if any, includes
  `score.read`); every other existing resource MUST be refused as not available with reason `mcp.permission.denied`, and
  a URI that names nothing MUST get the plain not-found reply.
- **FR-004**: Every fixed resource and the template MUST declare exactly one capability, taken from the default read
  grants (`catalog.read`, `score.read`); the read path MUST use that declared capability, so the list and the read
  cannot disagree.
- **FR-005**: With every default grant in place, the replies to resource list, template list and read MUST be
  byte-identical to the MG-196/MG-197 replies.
- **FR-006**: The server MUST add no tool and no capability; the tool catalogue and the capability set stay unchanged.
- **FR-007**: Test `backlog.r8_093.ac01` MUST check FR-001 to FR-004 in-process (no network, no provider, no files
  outside its scratch folder) and MUST fail when the list is reverted to the unfiltered MG-196 list (planted fault).

### Key Entities

- **Resource entry**: address (URI), name, title, description, media type and the one read capability that gates it.
- **Permission policy**: the server's granted capabilities (MG-196), narrowed per session by an optional restriction.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With `catalog.read` withdrawn, 0 of 4 fixed resources are listed and 0 are readable; with it granted, 4 of 4
  are listed and 4 of 4 read with content.
- **SC-002**: For every policy the test tries, the set of readable resource addresses equals the set of listed addresses
  (0 mismatches).
- **SC-003**: 5 of 5 resource entries (4 fixed plus the template) declare exactly one capability from the read set.
- **SC-004**: The existing stdio resource golden (`mcp.stdio_resources`) and the tool catalogue goldens pass unchanged
  (0 golden files edited).
- **SC-005**: The planted fault (unfiltered list) makes `backlog.r8_093.ac01` fail.

## Assumptions

- The project-summary template is listed per server policy only; a session restriction is not known at list time
  (templates are not per-session), so the restriction is enforced at read time as in MG-196.
- No new public command-line option is needed: withdrawing `catalog.read` is an embedding-application action
  (MG-196: the embedding application may grant and revoke any closed-set capability).
- Out of scope: the prompt list and prompt texts (they may name resource addresses) are unchanged.
- Offline only; no provider, no spend, no shell, file-system, network or code tools.
