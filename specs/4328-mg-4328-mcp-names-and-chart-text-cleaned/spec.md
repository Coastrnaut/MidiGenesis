# Feature Specification: MCP tools give names and chart text only cleaned and with the right to read (MG-4328)

**Feature Branch**: `spec/next-consent`

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4328 (privacy). A connected assistant gets some names and the chart text of a song as they are, and the chart text even without the
right to read songs. Acceptance as in the ledger, AC-1 to AC-3.

**The gap today** (read in this version, not reproduced):

1. `chart.from_score` and `chart.format_preview` need only `mgl.read` (`src/mcp/tools/mgl_tools.cpp:848`, `:1172`). With a `project_id` they read the
   stored chart of the song. Every other tool that reads a stored song needs `score.read`.
2. `chart.from_score` gives the stored chart text as it is, with title and comments (`:621-637`). `chart.format_preview` gives lines of it
   (`:573-592`). The program's own AI roles get the same text cleaned (`src/mcp/tools/role_tools.cpp:205-225`, `:528`); an outside assistant doesn't.
3. These answers give names as they are: `workspace.list_projects` (`src/mcp/tools/workspace_tools.cpp:141`), `workspace.open_project` (name `:168`,
   title of a plan `:170`), `candidate.create` (changed tracks and sections), `edit.preview`, `edit.apply` and `edit.compare`
   (`src/mcp/tools/edit_tools.cpp:64-65`), `score.motifs` (themes, `src/mcp/tools/inspection_tools.cpp:384`), `song.info` (title and branch names) and
   `song.history` (author, reason, scope) (`src/mcp/tools/song_workspace_tools.cpp:81-142`, from `src/workspace/commands.cpp:255-290`).
4. The summary of the same project as a resource cleans name and title (`src/mcp/resources.cpp:139-141`). So one song gives two different answers. The
   public page lists the gap under "Texts that are given as they are" (`docs/mcp/README.md`).

## Clarifications

### Session 2026-12-23

No person was asked by this session. Each answer is the careful and reversible default.

- Q: What does "cleaned" mean? → A: The rule of today for the names of tracks and sections (MG-3551): one line, limited length, file paths, e-mail
  addresses and keys replaced. A plain name stays as it is (FR-003).
- Q: Do comments of a chart stay in the answer for an outside assistant? → A: Yes, cleaned line by line. An assistant that changes a block with
  `chart.patch` hands back the whole block; without the comments it would delete them from the song (FR-005).
- Q: Does `chart.format_preview` need the right to read songs also for text that the assistant sends itself? → A: No. Only a call that names a stored
  song needs it (FR-001).
- Q: How does the assistant address a branch whose name was cleaned? → A: By the branch's id, which `song.info` gives already and all tools take
  (FR-007).
- Q: What about the names of root folders? → A: They are hidden (the lead, 2026-12-23). A root folder's name is often the user's name. Every root is
  called "Projects folder"; its id (`r1`, `r2` …) stays, so everything that addresses a project works as before (FR-013).
- Q: And the names of project files and of folders below a root? → A: They are cleaned by the same rule. A plain name stays, and the public page goes
  on saying so (FR-009).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No chart text without the right to read (Priority: P1)

A person connects an assistant that may work with plan text but may not read songs. It asks for the chart of the stored song and is refused.

**Why this priority**: a right that doesn't hold is worse than none; people rely on it.

**Independent Test**: a server with only `mgl.read`; both chart tools for the stored song.

**Acceptance Scenarios**:

1. **Given** a server without `score.read`, **When** the assistant calls `chart.from_score` or `chart.format_preview` with the song, **Then** it is
   refused, the refusal names `score.read`, and nothing of the song is in it.
2. **Given** the same server, **When** it calls `chart.format_preview` with its own text, **Then** it works as today.
3. **Given** the usual rights, **When** it calls both with the song, **Then** both work.
4. **Given** the person looks at the list of tools or asks for the rights, **Then** both tools show that a stored song needs `score.read`.

---

### User Story 2 - Paths and addresses stay on the computer (Priority: P1)

A song holds a file path and an e-mail address in its title, a comment, the name of a branch, of a part, a section or a theme, or in the reason of a
version. The assistant works with the song and gets none of them.

**Why this priority**: names come from other people's files and from the program itself, and the person can't see what an assistant receives.

**Independent Test**: one song with a planted value in each place; every tool of both servers; search all answers.

**Acceptance Scenarios**:

1. **Given** such a song, **When** any tool of `midigenesis_mcp` or `midigenesis_ws_mcp` answers, **Then** no planted path and no planted address is
   in the answer, in an error text neither.
2. **Given** a line break in one of these names, **Then** the name comes as one line.
3. **Given** such a chart, **When** the assistant reads it, **Then** the notes, lanes and sections are all there, and the answer says that something
   was replaced.
4. **Given** a song with plain names and a chart without such texts, **When** the tools answer, **Then** the answers are byte for byte those of today,
   apart from the name of a root folder.
5. **Given** a root folder that has a person's name, **When** the assistant opens a session, lists the projects and opens one, **Then** the folder is
   called "Projects folder", its name is in no answer, and the project opens by the same id as before.

---

### User Story 3 - The song is not damaged by it (Priority: P1)

The assistant proposes changes on the basis of cleaned text. No placeholder ends up in the song.

**Why this priority**: a hidden value that comes back as `[email]` would destroy the person's own text.

**Independent Test**: read, change and propose with the song of story 2; compare all places the assistant didn't mean to change.

**Acceptance Scenarios**:

1. **Given** a cleaned name, **When** the assistant uses it to address a track, section, theme or branch, **Then** the right one is found, or the call
   is refused with the way to do it (id).
2. **Given** a block of the chart in which something was replaced, **When** the assistant sends it back with `chart.patch`, **Then** it is refused as
   a block that isn't the stored one, and nothing is kept.
3. **Given** a block without a replaced text, **Then** `chart.patch` works as today, comments included.

### Edge Cases

- Two branches or sections get the same name after cleaning: both are listed; their ids or places tell them apart.
- Several root folders: all are called "Projects folder"; the id tells them apart. The person sees the order in their own configuration.
- A song or a folder below the root has the same name as the root: that name stays, as a plain name.
- A name consists only of a path: the placeholder stands alone; for tracks the number is added, as today.
- An error text that quotes a stored name: cleaned as the name itself.
- A chart text too long to be searched: refused with the reason; no part is given.
- `song.read` with the whole score, `song.export` and the exports: whole contents; not covered here (Assumptions).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A call of `chart.from_score` or `chart.format_preview` that names a stored song MUST need `score.read` in addition to today's right.
  Without it nothing MUST run, and the refusal MUST name the missing right.
- **FR-002**: The list of tools, the rights answer and the tool catalog MUST show this need.
- **FR-003**: Title, branch name, author, reason and scope of a version, and the names of parts, sections, themes and projects MUST be cleaned in
  every answer by the one rule that exists for track names. A plain name MUST stay unchanged.
- **FR-004**: In chart text of a stored song, and in lines of it (text, diff, changes, findings), file paths, e-mail addresses and keys MUST be
  replaced, line by line. Every line MUST stay in its place.
- **FR-005**: Comments MUST stay in the chart text, cleaned. Chart text in which nothing is replaced MUST come byte for byte as stored.
- **FR-006**: When something was replaced in chart text, the answer MUST say so and name the lines.
- **FR-007**: A cleaned name MUST either lead back to exactly the thing it stands for, or be refused with a word about the id. It MUST NOT lead to
  another thing.
- **FR-008**: No placeholder MUST get into the song: a patch of a block in which something was replaced MUST be refused, with nothing kept.
- **FR-009**: The public MCP page and the descriptions of the tools MUST say what is cleaned and what is still given as it is.
- **FR-010**: What the program's own AI roles are sent MUST stay as it is, except for names that aren't plain.
- **FR-011**: The answers of the command line, which the person reads, MUST stay as they are.
- **FR-012**: The tests MUST go through the real servers and contact no provider.
- **FR-013**: No answer and no error text MUST give the name of a root folder. `workspace.open_session` MUST call every root "Projects folder". The
  ids of roots and projects, and the names of projects relative to their root, MUST stay as they are.

### Key Entities

- **Assistant**: a program outside MidiGenesis that is connected over MCP.
- **Plain name**: one line, within the length limit, without path, address or key.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On a server with only `mgl.read`, 2 of 2 chart tools refuse the stored song, and 1 of 1 call with own text works.
- **SC-002**: 0 of 27 planted values (path, address and line break in each of title, branch, reason, author, scope, part, section, theme and chart
  comment) are in the answers of all tools of both servers, apart from the named whole contents.
- **SC-003**: 100 % of the answers for a song with plain names are the same bytes as before, apart from the name of the root folder in
  `workspace.open_session`.
- **SC-004**: 0 placeholders are in the song after reading, patching and proposing with each tool that writes.
- **SC-005**: With a root folder that has a person's name, that name is in 0 answers of all tools of both servers, and 2 of 2 projects in 2 roots open
  by their ids.

## Assumptions

- Not covered: the whole score of `song.read` (MG-4322; hiding there would damage the song when it comes back), `song.export` and the exports. The
  test names these as its only exceptions; a new tool without an entry turns it red.
- `credential` fields inside texts are covered by MG-4297, which changes the same search and should come first.
- MG-4315 takes comments out of what the AI verbs send. That is another way out with another need: there the answer goes back in as a whole only for
  Global change. Both features use the one cleaning of chart text, with and without comments.
- MG-4339 (private marks) runs before all of this and stays first.
- **Answered by the lead on 2026-12-23**: the name of a root folder is hidden too, behind the neutral name "Projects folder"; the id stays. The price:
  a person with several roots names them to the assistant by their order or by a song in them.
- Which public page names this behaviour: `docs/mcp/README.md`, sections "Review a chart section" (table of rights) and "Texts that are given as they
  are". Both change (FR-009). `docs/guides/privacy-security.md` says "in names, and not in every tool" about MCP; that sentence changes as well.
