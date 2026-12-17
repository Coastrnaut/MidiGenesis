# Feature Specification: Song factory per-song record with an append-only event log (MG-3659)

**Feature Branch**: `feat/mg-3653-factory-core`

**Created**: 2026-12-17

**Status**: Draft

**Input**: Owner decisions 195 ("make create fully implement the song factory", factory item 8) and 200 (parity with the harness). The lead safety review (eng-r8-p2 §4) adds the event log, the pre-send record, the purpose label and the checker rules.

## Background

The harness kept per-song provenance as loose files: a run.txt with the start time, the CLI version, the flag line, rc and seconds, plus the stream, the reply and stderr. Changes made after the reply were not recorded:
- joins;
- repairs;
- hand edits;
- the fix_bends rebuilds;
- likeness exemptions.

A change like the one in decision 102 was visible only by luck, through a leftover reply-original.txt. The MG-3588 call record is written only after the reply, so a crash during a send leaves no record. Smoke calls (decision 198) carry no label that keeps them out of study samples.

This feature gives every factory song one record, made of two parts:
- a **header**, written once before the send;
- an **append-only, hash-chained event log**. Every send, result and later change appends an event to it.

A checker proves that the files on disk are exactly the ones the log describes.

## Clarifications

### Session 2026-12-17

These are reversible lead decisions, taken during an autonomous run.

- Q: Which files does the check for unrecorded files look at? → A: Every regular file under the song folder, at any depth, except record.json and events.jsonl. Folders themselves are not checked.
- Q: Where does an event's before-hash come from? → A: From the last after-hash recorded for that path, or `absent` when the path has never been recorded. A change made without an event is caught by the check (`factory.record_mismatch`), not at append time. The post-step and the runner run the check before each recorded step (MG-3657), so a later event cannot hide an earlier unrecorded edit.
- Q: Which header fields are required? → A: Always required:
  - `schema`, `run_id`, `cell`, `purpose`, `mock`;
  - `build` {version, commit};
  - `brief` {sha256, seed};
  - `prompt` (the MG-3654 manifest);
  - `arm` {label, route, model, effort, tools};
  - `consent`;
  - `created` {utc, est}.

  When the route is `cli`, `cli` {version, flags, argv_sha256, auth_mode} is also required. When the route is `api`, `api` {model_id, key_label} is required instead. `route` is `cli` or `api`, and `tools` is `none`.
- Q: What is the time format? → A: UTC as `YYYY-MM-DDTHH:MM:SSZ`, and EST as the same instant in UTC−5, written `YYYY-MM-DDTHH:MM:SS-05:00`.
- Q: What exactly counts as a secret? → A: Any string containing `sk-ant-`. Also any string where `key`, `token` or `secret` (any case) is followed, after at most 3 characters of `=`, `:`, `"` or space, by a run of 40 or more characters from [A-Za-z0-9_-]. A sha256 hex value (64 hex characters) under a field named `sha256` or ending in `_sha256` is not a secret.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A song's record exists before its send and survives a crash (Priority: P1)

The batch runner (MG-3656) or the studio does the following for one song:
1. It writes the header: the prompt manifest, the brief, the arm, the consent entry and the purpose.
2. It appends a `send` event and flushes it.
3. It makes the call.
4. It appends a `result` event.

If the process dies between steps 2 and 4, the record shows the song as `uncertain`. It is never resent automatically.

**Why this priority**: Without a pre-send record, a counted call can vanish (safety review gap 1), and the no-resend rule cannot be enforced.

**Independent Test**: Write a header and a send event, then stop. The derived state is `uncertain`, and the checker passes.

**Acceptance Scenarios**:

1. **Given** a song folder with no record, **When** the header is written, **Then** record.json holds `mg.factory.song/1`, and a second write is refused with `factory.record_exists`.
2. **Given** a header, **When** a `send` event is appended and no `result` follows, **Then** the state is `uncertain`, and the check passes.
3. **Given** a send followed by a result with outcome `ok`, **When** the state is derived, **Then** it is `replied`. The result carries usage, cost, tokens in and out, turns, stop reason, rc, duration and the reply sha256.
4. **Given** a result with outcome `refused`, `failed` or `timeout`, **When** it is read, **Then** it carries a failure digest: the code and the sha256 of the stream, of the partial reply and of stderr. The state is `failed`.

---

### User Story 2 - Every later change is an event, and an unrecorded change is caught (Priority: P1)

Any of these changes appends an event:
- a join;
- a repair or revise attempt;
- a hand edit;
- a rebuild;
- an override;
- a re-render;
- a run decision.

Each event names its author, its reason, the before and after hash of every file it touched, its time and the previous event's hash. The checker refuses a song whose files differ from what the log says, and a log that was edited, cut or reordered.

**Why this priority**: AC-3 and safety-review AC-5: no change without an event.

**Independent Test**: Edit a recorded file by hand without an event; the check fails with `factory.record_mismatch`. Delete, reorder or edit an event; the check fails with `factory.record_chain`.

**Acceptance Scenarios**:

1. **Given** a `repair` event that names chart.txt with its before and after hashes, **When** chart.txt is unchanged afterwards, **Then** the check passes.
2. **Given** chart.txt is changed after its last event, **When** the record is checked, **Then** the checker reports `factory.record_mismatch` and names the file.
3. **Given** a file in the song folder that no event names, **When** the record is checked, **Then** the checker reports `factory.record_unrecorded`.
4. **Given** an event line that was deleted, moved or edited, **When** the record is checked, **Then** the checker reports `factory.record_chain` at that event.
5. **Given** an `override` event, **When** it is written, **Then** it must name the rule it waives. Without one it is refused with `factory.record_schema`.

---

### User Story 3 - Study readers refuse smoke, pilot, dev and mock records (Priority: P1)

Evidence tooling checks a record with the study rule. Only records with `purpose: study` and `mock: false` pass.

**Why this priority**: Decision 198 smoke calls and mock runs must never enter a study sample (safety-review AC-8).

**Independent Test**: A smoke record passes the plain check and fails the study check with `factory.record_not_study`.

**Acceptance Scenarios**:

1. **Given** `purpose: smoke`, **When** the record is checked with `--study`, **Then** it is refused with `factory.record_not_study`.
2. **Given** `mock: true` and `purpose: study`, **When** the record is checked with `--study`, **Then** it is refused with the same code.

---

### User Story 4 - No secret in any record (Priority: P1)

**Why this priority**: CLAUDE.md: credentials are never read, copied or logged.

**Independent Test**: A header or event data holding text that looks like a key is refused with `factory.record_secret`.

**Acceptance Scenarios**:

1. **Given** a header whose key label is `key-3`, **When** it is written, **Then** it is accepted.
2. **Given** any string value containing `sk-ant-` or a run of 40 or more base64-like characters after `key`, `token` or `secret`, **When** it is written, **Then** it is refused with `factory.record_secret`, and nothing is written.

### Edge Cases

- A header that is missing a required field, or has a wrong type: refused with `factory.record_schema`, and nothing is written.
- An event that names a path with `..`, an absolute path, or a path to record.json or events.jsonl: refused with `factory.record_schema`.
- An event for a file that does not exist after the change (a deletion): its after-hash is `absent`.
- Two `send` events with no result between them: the first counts as `uncertain`, and the checker reports `factory.record_chain` (a send while a send is open).
- events.jsonl whose last line is cut off by a crash: the checker reports `factory.record_chain` at that line.
- An attempt that is not the first (`revise-n`, `repair-n`, `join`, `hand`): it must name its parent attempt's hash. A `revise-n` attempt must also name the critic text hash.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A song record is a folder holding record.json (the header, written once) and events.jsonl (the event log, append only), plus the song's files.
- **FR-002**: The header `mg.factory.song/1` holds the following:
  - the run id and cell number;
  - the purpose (`study`, `pilot`, `smoke` or `dev`) and the mock flag;
  - the build identity: the product version and the build commit or binary sha256;
  - the brief sha256 and seed;
  - the prompt manifest (MG-3654), copied whole: the sheet id, version and part hashes, the generated-part hashes, the system and user sha256, and the placement;
  - the arm label (`cli` or `api` × sheet id@version) and the arm: route, model, effort and tools (`none`);
  - for the CLI: the CLI version, the flag list, the argv sha256 and the auth mode. For the API: the model id and the key label (never the key);
  - the consent entry;
  - the creation time in UTC and EST;
  - its own sha256.

  It is written before the first send and never changed. A second write is refused with `factory.record_exists`.
- **FR-003**: Each event is one JSON line of `mg.factory.event/1`. It holds:
  - `seq`, counted from 1;
  - `kind`;
  - the author: a kind (`person`, `tool` or `agent`), a name, and a version (tool) or session id (agent);
  - a `reason`;
  - the time in UTC and EST;
  - `files`: a list of {path, before, after}, where each hash is a sha256 or `absent`;
  - `data`: kind-specific fields;
  - `prev`: the previous event's sha256, or the header sha256 for event 1;
  - its own `sha256` over everything else.

  The line is appended and flushed before the call that writes it returns.
- **FR-004**: The event kinds are:
  - `send`: the attempt kind, the parent hash and the outbound user and system sha256. It is written before the call.
  - `result`: it closes the open send. It holds the outcome (`ok`, `refused`, `failed`, `timeout` or `uncertain`), usage, cost, tokens in and out, turns, stop reason, rc, seconds, the reply sha256, the rate-limit information and the model list. Any outcome other than `ok` adds a failure digest: code, stream, partial reply and stderr sha256.
  - `join`, `repair`, `revise`, `hand_edit`, `rebuild`, `rerender`: each names the files it changed.
  - `step`: a post-step output. It has a `name` (`chart`, `midi`, `scores`, `trace` or `binding`) and names the sha256 of the input it consumed and of its output. The MG-3649 directive trace hash is the `trace` step's output.
  - `override`: it must name `rule`.
  - `decision`: a run decision, with `rule` and `value`.
  - `state`: delivered or held, with reasons. It is written before the song is shown.
- **FR-005**: The attempt kinds are `first`, `revise-n`, `repair-n`, `join` and `hand`. Every kind except `first` names `parent` (the sha256 of the attempt it follows). `revise-n` also names `critic_sha256`. Reports keep scores per attempt kind, so a repaired song is never reported as a first-pass result.
- **FR-006**: The state is derived from the log:
  - `planned`: header only;
  - `uncertain`: an open send;
  - `replied`: the last result is ok;
  - `failed`: the last result is not ok;
  - `delivered` or `held`: from the last state event.
  - The record never resends on its own. An `uncertain` or `failed` song is sent again only by an explicit rerun, which appends a new `send` event with the next attempt kind; earlier attempts stay.
- **FR-007**: The check reports every problem with its code:
  - `factory.record_schema`: header or event fields;
  - `factory.record_chain`: seq, prev or own hash wrong, a cut line, or a send while another is open;
  - `factory.record_mismatch`: a file on disk differs from its last recorded after-hash, or is missing although recorded as present;
  - `factory.record_unrecorded`: a file in the folder that no event names;
  - `factory.record_secret`;
  - with the study rule, `factory.record_not_study`.

  A clean record has no problems.
- **FR-008**: No record holds a secret. A string with `sk-ant-`, or `key`, `token` or `secret` followed by 40 or more characters of [A-Za-z0-9_-], is refused when written and reported when checked.
- **FR-009**: Every path in a record is relative to the song folder. Absolute paths, `..`, record.json and events.jsonl are refused.
- **FR-010**: The CLI:
  - `midigenesis factory record init DIR --header FILE.json`;
  - `factory record event DIR --kind K --author-kind KIND --author NAME [--author-version V] [--reason TEXT] [--file REL]... [--data FILE.json]`. Before-hashes come from the last recorded after-hash, and after-hashes from the disk;
  - `factory record check DIR [--study]`;
  - `factory record show DIR`: prints the state, the events and the head hash.

  Exit codes: 0 ok, 2 usage, 3 I/O, 4 parse, 5 validation or check problems.
- **FR-011**: The core part is Qt-free, makes no network connection and calls no model.

### Key Entities

- **Song header** (`mg.factory.song/1`): the fixed facts of one song, written before its send.
- **Event** (`mg.factory.event/1`): one change or step, chained to the one before it.
- **State**: derived from the log (FR-006), never stored separately.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Each of these planted faults is caught by the checker with its named code:
  - an unrecorded hand edit;
  - a deleted event;
  - a reordered event;
  - an edited event;
  - an unnamed file;
  - a secret;
  - a cut last line.
- **SC-002**: A record stopped after its send event reads as `uncertain` in 100% of runs.
- **SC-003**: A second header write is refused, and the first header's bytes are unchanged.
- **SC-004**: With the study rule, smoke, pilot, dev and mock records are refused, and study records pass.

## Assumptions

- The batch runner (MG-3656), the routes (MG-3588, MG-3655) and the post-step (MG-3657) call this module. This feature provides the record and the checker only; wiring the senders is their work.
- Raw streams and replies stay in the song folder. Only hashes are copied elsewhere, and the portable archive leaves raw text out (Round 3 rule).
- EST is fixed UTC−5, as in the other records.
