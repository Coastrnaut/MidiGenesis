# Research: MG-4716

Citations at main b75329331c. No NEEDS CLARIFICATION was left in the Technical Context; each item below records a design
decision with the code it rests on.

## R1. Where and how the notice is shown

- **Replaced by R7's note and R8 (J4716 B1)**: the doors are `afterSongAttached` and `openProject`, `:2806` is MIDI import, and
  "studio-song" is the empty-id key, not the song-file key. The original decision follows for the record.
- **Decision**: in `MainWindow`, after a song has opened, on both open paths (`openSongWorkspace`, `src/gui/mainwindow.cpp:1872`,
  and the song-file path, `:2806`), as one message box with an OK button; the text comes from a Qt-free function.
- **Rationale**: the API route is built only when a verb is used (`src/gui/ai_connection.cpp:1225-1252`), so it is not opened at
  reopen. The workspace open path recovers the studio's own provider ledger (`src/gui/document.cpp:1625-1634`, MG-833) but never
  reads `claude-api/`. Constitution III: "reopening a project never contacts a provider by itself", so the notice only reads
  files. A Qt-free text (like `consentText`, `api_verb_route.cpp:109-113`) lets the core test compare the exact owner wording.
  A song without a workspace uses the key of "studio-song" (`src/gui/api_verb_transport.cpp:41-44`), so the song-file path
  needs the notice too (spec edge case).
- **Alternatives considered**: a status-bar line only (easy to miss for money); building the route at open (reads keys and
  settings, more than needed); showing it in `StudioDocument::attachWorkspace` (no song-file path, and it runs before the window
  is ready, under the MG-550 progress dialog).

## R2. Readers of studio call records (FR-005)

Search: `calls.jsonl`, `mg.studio_api_call`, `mg.studio_cli_call`, `"arm"`, `"route"` over `src/`.

| Reader (file:line) | What it reads | Pooling? | Decision |
|--------------------|---------------|----------|----------|
| `src/cli/studio/studio_proof_d.cpp:80-110` (`studio proof-d record`) | `provider/claude-cli/calls.jsonl`; counts, table, stop rule | Yes | **Wire** `checkArmsNotPooled` before the loop; today a foreign record is refused only by schema (`:110`, `studio.parse.proofd`) |
| `src/workspace/private_present.cpp:155-180` (MG-4303 earlier sends) | studio audit + Claude Code calls, one labelled line each | No (list) | Not pooling. Finding for the lead: it omits API route calls (MG-4303 follow-up) |
| `src/ai/api_verb_route.cpp:117-138` (`openCalls`) | API calls of all projects | No (list) | Unchanged |
| `api_verb_route.cpp:197-205` (`nextCallNumber`) and the resend check | API calls only | One arm | Unchanged |
| `openCallsOf` and the notice (new) | API calls of one project | No (list) | Not pooling |
| `src/cli/studio/studio_audit.cpp:208-211` | writes an audit export named `calls.jsonl` | Not a reader of call records | Unchanged |
| `src/gui/mainwindow.cpp:159` (`provider-calls.jsonl`, MG-1228) | call identity log, written only | Not a reader | Unchanged |
| `src/qt/cli_studio_route.cpp:842` (Claude Code route) | appends its own `calls.jsonl` record | Not a reader (writer) | Unchanged |
| `src/gui/cli_verb_transport.h:7` | comment naming `calls.jsonl` beside `outcomes.jsonl` | Not code | Unchanged |

T014 re-run (2026-12-25 03:40 EST, branch tip 08dd9d5467 plus the test summary commit): the same search over `src/` finds no
reader beyond this table; the new lines are `openCallsOf` (`api_verb_route.cpp:184`) and the wired check in
`studio_proof_d.cpp:81-84`.

## R3. Per-project journal and the studio-wide limit (FR-006, FR-008, OD-1)

- **Facts**: the journal is opened with wide header caps and the person's cap applies per reservation through
  `potCapMicros` (`api_verb_route.cpp:326-341`); `BudgetJournal` reports `settled`, `held`, `reserved` per pot
  (`budget_journal.h:53-59`, `readOut()` :130); the journal's own check is `kappa(S + H) + R <= cap`.
- **Decision**: book in `projects/<key>/budget-journal.jsonl`; pass `max(0, cap - others)` as `potCapMicros`, where `others` is
  `S + H + R` of the shared journal and every other project journal. Counting the other journals at full `S + H + R` (no
  kappa factor) is the conservative side.
- **Rationale**: keeps today's studio-wide limit (the shared journal made it so), as OD-1's default; a per-project limit could
  multiply possible spend by the number of songs.
- **Alternatives considered**: a per-project limit (OD-1 alternative, raises possible spend; owner decision open); one global
  journal of totals beside the project journals (a second source of truth that can drift).

## R4. Reading the shared journal without writing (FR-007, FR-003)

- **Facts**: `BudgetJournal::open` replays the file and copies corrupt lines to `<path>.quarantine`
  (`src/ai/budget_journal.cpp:345-347`), and takes the journal's named process lock (`:110-129`).
- **Decision**: add `readTotalsNoWrite(path)`, the same replay with the quarantine copy and file creation left out; a corrupt
  line's readable worst case still counts as held, as in `open`. It is used for the shared journal and the other projects'
  journals inside the limit lock.
- **Alternatives considered**: `BudgetJournal::open` (writes a quarantine copy of the shared journal, against "never copied");
  caching totals in a side file (a new write and a drift risk).

## R5. Locking the limit across journals

- **Decision**: one `platform::NamedProcessLock` (`include/midigenesis/core/platform.h:356-366`) named from a hash of the
  `claude-api` folder path, held from the sum to the written reservation; on timeout the send is refused
  (`journal.lock_timeout`), nothing sent.
- **Rationale**: the journal code already uses this lock (`budget_journal.cpp:110-129`); it leaves no file in the folder, so an
  unused folder stays untouched, and it has platform seams for Linux and macOS.
- **Alternatives considered**: a `limit.lock` file in `claude-api/` (a new file and a stale-lock case after a crash).

## R6. Which journal holds an open call's reservation

- **Decision**: the open line gains `"journal": "project"`; a line without it (written before MG-4716) has its reservation in
  the shared journal. `journalPathFor(folder, openLine)` returns that path for MG-4666's settling door.
- **Rationale**: FR-007 requires that a held shared reservation is settled in the shared journal; the reservation id alone does
  not say which file holds it. The schema id `mg.studio_api_call/1` stays: the field is optional and old readers ignore it.
- **Alternatives considered**: searching every journal for the reservation id (slower, and two files could hold the same id).

## R7. Overlaps

- MG-4666: Retry/Abandon door, "N requests with no known outcome, not resent" indicator, single-send receipts; this feature
  exposes the count and `journalPathFor` and settles nothing.
- MG-4667: lost-save and receipt landing at reopen; the notice is shown after the song opens, after MG-4667's messages, one
  box at a time.
- MG-4710: per-role call budgets (`role_configuration.cpp`); independent.
- MG-3655: its spec folder is not edited (cycle-time rule 8); this id closes its FR-009, FR-010 and FR-012.
- Divergence check (T001, 2026-12-25 01:45 EST): the group branch `feat/mg-4716-open-calls` holds current main (0 commits
  behind origin/main). No MG-4666 or MG-4667 branch exists locally or on origin, so no edit of `src/gui/mainwindow.cpp`,
  `src/gui/ai_connection.cpp` or `src/ai/api_verb_route.cpp` is pending there. `feat/mg-4717-no-raw-names` (MG-4717, another
  slot) is a separate feature; it is not touched here.
- Implementation note (analyze F1/F2, lead decision, reversible): the song-file path cited as `mainwindow.cpp:2806` is inside
  `importMidiFile`; the plain song-file open is `MainWindow::openProject` (`:1688`), where the notice uses the "studio-song" key
  when no workspace is attached. The workspace path calls the notice from `MainWindow::afterSongAttached()`, the step every
  door takes since MG-4350 (`openSongWorkspace`, `--workspace` at start, the New Song ways), after MG-4370's kept edits.

## R8. Revision after the outside judge J4716 (2026-12-25)

Research's judge (`C:/GIT/MidiGenesis-tmp/research-r/J4716/report.md`) found the plan not ready at b2732d09d5. Re-checks made
for this revision, with `repo-search.sh`:

- **Route callers** (decision 201): `ApiVerbRoute`, `apiroute::` and `api_verb_route.h` occur in `src/ai`, `src/gui`
  (ai_connection, api_verb_transport, mainwindow) and `src/cli/studio/studio_proof_d.cpp` only; `tools/` and `include/` hold no
  other caller. No factory batch uses this route, so an approved factory plan's caps (decision 201) are unaffected. Decision:
  name it in the spec; a later factory caller shares the studio-wide limit.
- **Readers of `calls.jsonl` in `tools/`** (CHK007, H6): none; `tools/` mentions `claude-api` only as a key-file name
  (`tools/evidence/hash_commands.cpp:409`, `tools/repo_check/checks/distribution.cpp:1235`, `repo_search.cpp:36`). Decision:
  FR-005 names Proof D as the one reader; its check is a guard.
- **Settle before close** (B3): `send` settles before writing the close line and ignores a failed close. Decision: Design 7
  (states from the journal and resend lines). Alternative rejected: closing the record in a recovery step at reopen, because
  that would be a write at reopen (FR-003) and a settle/close path (FR-009).
- **Doors and key** (B1): Design 2. Alternative rejected: hooking `importMidiFile`, which imports into the open song.
- **No-question windows** (H4): the `:1960` rule. Alternative rejected: a non-modal box, because a window that asks no questions
  may be offscreen or unattended.
- **Missing amount** (H7): -1, never 0, everywhere (plan Design 1 corrected).
- **Mock wording** (H8): "mock, never charged"; the charge sentence only for real held calls.
- **Closed unknown outcomes** (H10): cancelled and HTTP 500 calls are closed with the reservation held; MG-4666's indicator
  lists them. Out of scope here.

## R9. Second revision after research's re-check J4716b (2026-12-25)

- **N1**: decision: per-reservation state from `journalRequestDetails`, four groups. Rationale: an uncertain settle keeps the
  money held (`budget_journal.h:124`), and `readTotalsNoWrite`'s `requests` is keyed by the caller's name with no state.
  Alternative rejected: a "has a settle line" flag (plant P1 shows it calls a held amount free).
- **N2**: decision: release the limit lock after the reservation. Rationale: the plan always said so; holding it across the send
  made another window's send wait for the whole send and then fail with `journal.lock_timeout`. Alternative rejected: keep it
  (safe for money but blocks other windows; the reservation already bounds the money).
- **N3**: the count is Held + NoKnownOutcome; the status line appends, never replaces.
- **H4, H5, N4, N5**: as in the spec's second-revision clarifications.

