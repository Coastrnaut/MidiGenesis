# Research: MG-4716

Citations at main b75329331c.

## R1. Where the notice is shown

- Decision: in the studio's song-open path, after the song is open, as one message box; reads only.
- Rationale: the route is built lazily when a verb is used (`src/gui/ai_connection.cpp:1225-1252`), so it can't be the place;
  the song-open path already recovers the studio's own provider ledger (`src/gui/document.cpp:1625-1634`, MG-833) but not
  `claude-api/`. Constitution III: reopening never contacts a provider by itself.
- Alternatives: a status-bar line only (rejected: easy to miss for money); building the route at open (rejected: it reads keys
  and settings, more than needed).

## R2. Readers of studio call records (FR-005)

| Reader (file:line) | What it reads | Pooling? | Decision |
|--------------------|---------------|----------|----------|
| `src/cli/studio/studio_proof_d.cpp:80-110` (`studio proof-d record`) | `provider/claude-cli/calls.jsonl`, counts and reports | Yes (counts, table, stop rule) | **Wire** `checkArmsNotPooled` first; today it refuses only by schema (`:110`, `studio.parse.proofd`) |
| `src/workspace/private_present.cpp:155-180` (MG-4303 earlier sends) | studio audit + Claude Code calls, one line each | No (list with labels) | Not pooling; finding: it omits API route calls -> lead, MG-4303 follow-up |
| `src/ai/api_verb_route.cpp:117-138` (`openCalls`) | API calls of all projects | No (list) | Unchanged |
| `api_verb_route.cpp` `nextCallNumber` (:199-204 of the class block) and resend check (:259-280) | API calls | Route-internal, one arm | Unchanged |
| New notice (this feature) | API calls of one project | No (list) | Not pooling |

Search used: `calls.jsonl`, `mg.studio_api_call`, `mg.studio_cli_call`, `"arm"`, `"route"` over `src/`.

## R3. Journal per project and the limit (FR-006..FR-008)

- Facts: the shared journal is opened with wide header caps and the person's limit is applied per reservation through
  `potCapMicros` (`api_verb_route.cpp:326-340`); `BudgetJournal` exposes totals (`budget_journal.h:54-70`).
- Decision: book per project; limit = person's cap minus all other journals' settled + held + reserved, under a folder lock.
  The shared journal is never split (its lines do not all carry a project) and is read only, except settling its own held
  reservations.
- Open owner decision OD-1: per-project limit instead (would raise possible spend; not the default).

## R4. Overlaps

- MG-4666: Retry/Abandon door, status indicator, single-send receipts; this feature exposes the count and leaves settling to it.
- MG-4667: lost-save and receipt landing at reopen; the notice is shown after the song opens and must not cover MG-4667's
  messages (shown one after the other).
- MG-4710: per-role call budgets; independent (different files: `role_configuration.cpp`).
- MG-3655: its spec folder is not edited (cycle-time rule 8); this is a new id closing FR-009, FR-010, FR-012.
