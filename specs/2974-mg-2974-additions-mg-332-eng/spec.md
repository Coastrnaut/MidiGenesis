# Feature Specification: The workspace command line works end to end offline, with JSON answers (MG-2974, additions to MG-332)

**Feature Branch**: `feat/r7-g090-export` (spec folder `specs/2974-mg-2974-additions-mg-332-eng`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger row MG-2974, rule-8 additions to the passed MG-332 (CLI bridge) from the full review (r8_covered
R-IDEA-6331, partial): "create/info/history/validate/export/command with --json" and AC-1 "offline compose, merge and
promote verbs; MIDI export report". Started under owner decisions 311 and 323, group R7-G090.

## Clarifications

### Session 2026-12-22

Autonomous run; each answer is a reversible lead decision with the conservative option.

- Q: Should compose in the chain use the default reference song or a small form to keep the test short? → A: A small form (`--form intro:2,verse:4`, fixed `--seed`, `--rounds 0`) so the chain stays well under the 600-second test limit; the verb is the same.
- Q: Does the chain also apply the promotion, or only preview it? → A: Preview only. The merge apply already proves an explicit write against a reviewed token; a promote apply would change main a second time and is covered by cli.r6_ws_promote_merge.
- Q: What if the chain finds a defect? → A: Found on 2026-12-22: the top-level merge could not apply a merge that has MG-745 semantic findings, because only the studio family's branch merge took the explicit approval. Named fix: the top-level merge takes `--accept-semantic` (merge only, never defaulted); without it such an apply is still refused with `ws.merge.semantic` (exit 7) and writes nothing. The promote preview runs before the merge apply, since afterwards the candidate is already part of main (`ws.merge.nothing`). The stale-token misuse uses a second offline proposal whose token was taken before main moved (`ws.service.stale`).
- Q: Does the test belong with the studio command family tests? → A: No. It drives the top-level workspace verbs only and is registered next to the other `midigenesis_ws` tests as `cli.ws.mg2974_offline_chain`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A script takes a new song from nothing to an exported MIDI file, offline (Priority: P1)

A person or a script uses the workspace command line only. It creates a song workspace, reads its information, composes
a full song offline (no model is contacted), reads the history, previews and then applies a merge of the composed draft
into main against the reviewed target, previews a promotion of the composed candidate, exports the main song as MIDI
with its export report, validates the workspace and runs a shared workspace command. Every step answers in JSON that a
script can read, and exits with 0.

**Why this priority**: it is the whole residual of AC-1: the verbs exist separately, but nothing proves the offline
chain works on the real program with machine-readable answers.

**Independent Test**: run the chain on a fresh folder with the real program; every step exits 0 and prints one JSON
object holding its required fields.

**Acceptance Scenarios**:

1. **Given** an empty folder, **When** `create --json` runs, **Then** it prints JSON with the workspace id and exits 0.
2. **Given** the new workspace, **When** `compose --json` runs with a small form, **Then** it prints `ok: true`,
   `provider_calls: 0`, `main_unchanged: true` and a proposal branch and hash.
3. **Given** the composed draft, **When** `merge --from <draft> --into main --json` runs without `--apply`, **Then** main
   is unchanged and the answer names the target token; **When** it runs again with `--apply --base <token>`, **Then**
   main has a new head.
4. **Given** the composed candidate, **When** `promote --json` runs without `--apply`, **Then** it previews and changes
   nothing.
5. **Given** main after the merge, **When** `export --format mid --json` runs twice into two files, **Then** both answers
   hold an `export_report` and the two files are byte-identical.
6. **Given** the workspace, **When** `info`, `history`, `validate` and `command` (workspace.info request) run with JSON
   output, **Then** each exits 0 with a JSON object.

---

### User Story 2 - Wrong use is refused and changes nothing (Priority: P2)

**Why this priority**: a script needs clear refusals: a typo must not write anything, and a merge against an old view of
main must not overwrite newer work.

**Independent Test**: an unknown option exits 2 with nothing written; a merge apply with the token from before the first
merge exits 7 and main stays as it is.

**Acceptance Scenarios**:

1. **Given** a folder, **When** `create` runs with an unknown option, **Then** it exits 2 and the folder stays empty.
2. **Given** main moved on after a preview, **When** `merge --apply` runs with the old token, **Then** it exits 7 and the
   main head is unchanged.

### Edge Cases

- A step prints text that is not one JSON object: the chain fails naming the step.
- Compose would contact a provider: it cannot (the command line route is offline only); `provider_calls` must be 0.
- A step changes main before the explicit merge apply: the chain fails (main head compared before and after each step).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The chain MUST run on the real workspace program, on a fresh folder, with no provider, network or
  person, using `create`, `info`, `compose`, `history`, `merge` (preview and apply), `promote` (preview), `export`
  (`--format mid`), `validate` and `command`, each with JSON output.
- **FR-002**: Each step MUST exit 0 and print JSON holding its required fields (named in the contract).
- **FR-003**: Main's head MUST stay the same from creation until the explicit merge apply, and change at the apply.
- **FR-004**: `compose` MUST report 0 provider calls.
- **FR-005**: Two exports of the same revision MUST give byte-identical MIDI files, each with an export report.
- **FR-006**: An unknown option MUST be refused with exit 2 and nothing written; a stale-token merge apply MUST be
  refused with exit 7 and main unchanged.
- **FR-007**: No verb, option or output field is added or changed by this item; a defect found by the chain is fixed
  under its own named change.

### Key Entities

- **Chain step**: verb, arguments, expected exit code, required JSON fields.
- **Main head**: the revision id of branch main, compared between steps.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 11 of 11 chain steps exit 0 with readable JSON answers.
- **SC-002**: 0 provider calls in the whole chain.
- **SC-003**: 2 of 2 planted misuses refused with the stated exit codes and no change.
- **SC-004**: The two MIDI exports have 0 differing bytes.

## Assumptions

- The verbs already exist (compose MG-1631/MG-834, merge and promote MG-654, export report MG-830); this item proves the
  chain end to end and fixes only what the chain finds.
- "command" is checked with the read command workspace.info of mg.workspace.command/1.
- The studio command family (`midigenesis_ws studio ...`) and its batch mode are outside this item (another group).
