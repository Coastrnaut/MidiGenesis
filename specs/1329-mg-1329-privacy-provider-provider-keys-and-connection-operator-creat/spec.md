# Feature Specification: MG-1329 Key-ring connect held to the pinned model, and one counted, holdout-safe secret sweep

**Feature Branch**: `feat/spec-ahead-3` (spec directory `1329-mg-1329-privacy-provider-provider-keys-and-connection-operator-creat`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-1329 (CAP-0043, operator, provider keys and connection). AC-1 key-ring connect without a
key file and served model equals pinned model (test backlog.cap_0043.ac01_apply_key_ring_connect; fail: reads a plaintext
key file or accepts a different served model). AC-2 studio CLI with real Claude or loopback Qwen (test
backlog.cap_0043.ac02_apply_real_provider_studio_cli; fail: provider called without recorded consent) - already met on
main for loopback Qwen by MG-1459. AC-3 final secret sweep scanned-file count equals an independent name-filtered count
(test ac03; fail: silently skipping binary-named files). AC-4 one command lists files through a holdout-safe hash listing
(test ac04; fail: sweep walks excluded folders)."

**Context**: The operator connects to Claude with keys kept in the key ring (secure store, addressed by label) and pins a
model. Two gaps remain: a connect can still take its key from the plain-text key file when one exists, and nothing checks
that the model which actually answers is the pinned one. Before a release the operator also runs a final secret sweep over
the repository; today the sweep is part of a test, silently skips some files, and its file count cannot be checked
against an independent listing. Paths that hold the sealed holdout must never be listed, opened or walked.

**Already on main**: AC-2's loopback-Qwen route exists: `studio critique run --provider local:qwen` and `studio critique
s5a` through the released host (MG-1459, MG-1196), refused with exit 8 `studio.consent.required` and zero connections
when no consent is recorded (tests `cli.studio_critique.local_qwen`, `cli.studio_critique_s5a_loopback`). This feature
adds no new route for AC-2; it binds the acceptance test name to that behaviour.

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: documented reversible defaults under the owner's standing authorization (decisions 311 and 323), not owner approvals.

- Q: How is the served model compared with the pin? → A: Exact match of the model id the reply reports against the
  pinned id; the pin is always a listed id (the connect already refuses an unlisted pin), so no alias or prefix matching.
  A reply with an empty model id is refused with the code of its own (FR-003).
- Q: One refusal code or two? → A: Two (lead, 2026-12-22, from MG-1331): `connect.served_model_mismatch` when the answer names another model and `connect.served_model_not_reported` when it names none. Both stop the later sends. This replaces the single code wherever this folder says "mismatch" for a missing name.
- Q: Which runs are pinned? → A: Every studio request to the Claude API whose model is the pinned model of the settings (`claudeConfigFrom` hands the pin to the provider chain). Until now no product route told the call record that a run was pinned, so the check existed only in tests. A request the person sends to another model on purpose is not a pinned run.
- Q: How far does the stop reach? → A: All chains of one studio window for that pin, not only the chain that got the answer: the studio builds a new chain for most actions. A successful Connect ends it; another pin, or none, is not stopped.
- Q: Does the refusal also hold for a batch of requests and for Claude Code? → A: No (lead, 2026-12-22): there the paid
  answer is kept, the mismatch is shown and recorded, nothing is discarded and nothing is sent again by itself (FR-012).
  A batch and a Claude Code run are paid for before the first word of the answer can be read, so a refusal would only
  lose the answer. The Claude API route keeps FR-003 and FR-004.
- Q: Which model counts as "the pinned one" there? → A: The exact model the person sent the request to: the model of the
  accepted batch offer, and the Claude Code model id of the settings that the preview showed.
- Q: Does the song factory follow FR-012? → A: Not in this feature. Its attempt records and what happens after a model
  swap belong to MG-4119 and MG-3909, whose acceptance keeps `cli.model_swap`. The raw answer stays in the attempt folder.
- Q: What are the exit codes of the sweep? → A: The tool's own table: 0 clean, 5 found, 3 incomplete (a file could not be scanned). 1 means an internal error there and 4 a parse error, so the numbers of the first draft were wrong.
- Q: What does "until the operator acts" mean after a served-model refusal? → A: The session stays stopped with the code
  of the refusal until the operator connects again (a fresh validation against the list) or changes the
  pin; nothing is resent automatically and no other model or provider is tried (FR-004).
- Q: Is an "incomplete" sweep a failing result? → A: Yes. The sweep has three results with distinct exit codes: clean (0),
  found (a secret was found) and incomplete (something was skipped); found and incomplete both fail the release check,
  and found wins when both apply (FR-009).
- Q: How is a binary-named file scanned? → A: Byte for byte with the same key rules as a text file (no decoding, no
  skipping by extension or by a NUL byte); a hit is reported by path and byte offset (FR-009, FR-010).
- Q: Which surfaces get the key-ring connect in this feature? → A: The connect core and the provider chain of the Qt support
  library (the studio CLI refuses Claude by design, `studio.provider.unavailable_in_cli`; corrected at the plan step); the
  studio window's start-up and settings are a studio-window split (MG-1329-gui) that reuses the same core path.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Connect from the key ring, held to the pinned model (Priority: P1)

The operator has a key in the key ring and a pinned model. They connect; the key comes only from the key ring, even when
a plain-text key file is present, and a reply whose served model differs from the pin is refused.

**Why this priority**: A key read from a plain-text file, or a run that silently answers with another model, breaks the
key-handling rule and the model record of every song made in that session.

**Independent Test**: With a planted key-ring vault (a test key planted at run time) and a planted key file holding a
different test key, connect through a mock models transport: the key the transport receives is the vault's, the key file
is never opened. Then a mock reply naming another model is refused and recorded; a reply naming the pin is accepted.

**Acceptance Scenarios**:

1. **Given** a key-ring label with a key and a pinned model listed by the provider, **When** the operator connects from
   the key ring, **Then** the connect succeeds using that key only, and the record names the key-ring label (never the key)
   and the pinned model.
2. **Given** a plain-text key file is also present, **When** the operator connects from the key ring, **Then** the key
   file is not opened or read, and the connect still uses the key-ring key.
3. **Given** a connected session with a pin, **When** a reply reports a served model that differs from the pin, **Then**
   the reply is refused with a typed reason naming both model ids, nothing from it is kept as a result, and no further
   request is sent in that session until the operator acts.
4. **Given** a connected session with a pin, **When** a reply reports no served model at all, **Then** it is refused the
   same way (the pin cannot be confirmed), never accepted as the pin.
5. **Given** no key under the chosen label, **When** the operator connects, **Then** the connect is refused before any
   request, and it does not fall back to the key file or to another label.

---

### User Story 2 - Studio CLI with a real local model only after consent (Priority: P2)

The operator runs a studio CLI command against the loopback local model. With no recorded consent nothing is sent; with
consent exactly one request goes to the loopback address.

**Why this priority**: Already met on main; it only needs its acceptance test name.

**Independent Test**: The existing planted loopback stand-in server and scratch consent store (no real model, 0 USD).

**Acceptance Scenarios**:

1. **Given** no consent recorded for the local scope, **When** the command runs, **Then** it exits 8 with
   `studio.consent.required` and the stand-in sees zero connections.
2. **Given** consent recorded, **When** the command runs, **Then** the stand-in sees exactly one request.

---

### User Story 3 - One command for the final secret sweep (Priority: P1)

The operator runs one command that lists the repository's tracked files through a holdout-safe listing (path and content
hash per file), scans each listed file for secrets, and reports how many files it listed, scanned and skipped, each skip
with its reason. The scanned plus skipped count equals an independent count of the same names, and no excluded folder is
entered.

**Why this priority**: The final sweep is the last guard against a committed key; a sweep that silently skips files or
walks the holdout is worse than none.

**Independent Test**: A planted scratch repository with ordinary text files, binary-named files (.mid, .wav, .png, .zip,
.exe), one planted fake key in a binary-named file, and a folder whose name contains "holdout" in mixed case whose file
would fail the sweep if read.

**Acceptance Scenarios**:

1. **Given** the planted repository, **When** the sweep runs, **Then** its listed count equals an independent count of
   tracked names after dropping every path containing "holdout" in any letter case, and listed = scanned + skipped.
2. **Given** a binary-named file holding a planted key, **When** the sweep runs, **Then** the file is scanned (not skipped
   by its name) and the key is reported by path and line or offset, never by value.
3. **Given** a file the sweep cannot scan (over the size limit or unreadable), **When** the sweep runs, **Then** it is
   counted as skipped with its reason, and the sweep result is "incomplete" rather than "clean".
4. **Given** a holdout-named folder with a planted file, **When** the sweep runs, **Then** no path inside it appears in
   the listing, the file is never opened, and the folder is never entered.
5. **Given** the sweep finds nothing and skips nothing, **When** it ends, **Then** it reports "clean" with the three counts.

---

### User Story 4 - A paid answer from another model is kept and named (Priority: P1)

The operator collects a batch, or asks Claude Code for something in the studio, and another model answers than the one
they chose. The answer was already paid for. They get it, and they are told which model wrote it.

**Why this priority**: Throwing a paid answer away loses money and work; showing it without the model name hides who
wrote the song.

**Independent Test**: A scripted batch transport, and the fake Claude Code program with a planted stream (no real model),
answer with another model id. The test goes the person's way: the batch buttons of the provider studio, and the verb
panel with Claude Code chosen.

**Acceptance Scenarios**:

1. **Given** a sent batch, **When** its result names another model and the person collects it, **Then** the answer is shown,
   the text names the model that answered and the model that was asked for, and the batch record keeps the served model.
2. **Given** a sent batch, **When** the person stops it and a request was already answered by another model, **Then** the
   text and the record name that model in the same way.
3. **Given** Claude Code is the chosen AI, **When** the run reports another model than the one in the preview, **Then** the
   answer goes on as any other answer (read, checked, kept as a candidate), the panel names both models, and the call
   record and the candidate keep both.
4. **Given** either route, **When** the answer names no model, **Then** it is kept and the text says that the model was not
   reported; the model that was asked for is never given as the one that answered.
5. **Given** either route and an answer from another model, **When** it has been shown, **Then** exactly one request was
   sent, no later request is stopped because of it, and no other model or provider was tried.
6. **Given** either route, **When** the answer names the model that was asked for, **Then** text and records are the same as
   before this feature.

### Edge Cases

- A batch answer from another model costs what that model costs: the budget books the higher of the two prices, so a limit
  is never passed unseen. With no price for the model that answered, the price of the model asked for is booked and the
  booking says so.
- Claude Code starts with the chosen model and changes to another one during the answer: the other model is named.
- Claude Code's own message to the person (its model name is not a model id, for example `<synthetic>`) is not a model
  that answered.
- A failed Claude Code run, a run that is not isolated, or an unreadable answer: refused as before; a model name never
  makes a bad run good.

- A pin set but not listed by the provider: the existing refusal `connect.pinned_unavailable` holds; no fallback.
- A stored label that is malformed (for example a pasted key): refused `connect.ring_label_invalid`, no fallback.
- A key ring with several labels: the connect uses only the chosen label; no rollover during connect.
- A served-model mismatch on the first reply of a run: refused before any part of the reply is kept or shown as a result.
- "holdout" in a file name rather than a folder name: dropped too (any path containing the word).
- A symbolic link or junction among tracked paths: listed as itself and never followed.
- An empty repository or no tracked files: counts 0/0/0, result "clean" with a note "no files".
- A file whose name changes letter case only: counted once, by its tracked name.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A connect from the key ring MUST take its key only from the key-ring vault by label; it MUST NOT open or
  read the plain-text key file, even when one exists.
- **FR-002**: A missing key under the chosen label MUST refuse the connect before any request, with no fallback to the
  key file, another label or another provider.
  A stored label that breaks the label rule (1..32 of A-Z a-z 0-9 . _ -, not starting with "sk-") MUST be refused the
  same way with `connect.ring_label_invalid`, never repaired or echoed beyond its length.
- **FR-003**: With a pin set, every reply MUST carry a served model exactly equal to the pinned id (no alias or prefix match); a different or missing served model
  MUST be refused, with `connect.served_model_mismatch` naming the pin and the served id, or with
  `connect.served_model_not_reported` when the reply names none, and nothing from the reply is kept as a result. The rule
  holds for every studio chain that sends to the pinned model.
- **FR-004**: After such a refusal the session MUST send no further request until the operator connects again or changes
  the pin (no automatic resend, no switch to another model or provider).
- **FR-005**: The connect and refusal records MUST name the key-ring label and model ids only; key text never appears in
  any record, message or log.
- **FR-006**: The AC-2 acceptance test MUST bind to the existing loopback local-model route: no consent means exit 8 and
  zero connections; consent means exactly one loopback request.
- **FR-007**: One command MUST run the final secret sweep: list tracked files with a path and content hash each, scan each
  listed file, and report listed, scanned and skipped counts plus each skip's reason.
- **FR-008**: The listing MUST drop every path containing "holdout" in any letter case before any file is opened, and MUST
  never enter an excluded folder or follow a link.
- **FR-009**: Files MUST NOT be skipped by name or extension; only unscannable files (size limit, unreadable) are skipped,
  each counted and named; any skip makes the result "incomplete". Every file, binary-named or not, is scanned byte for
  byte with the same key rules. Results: clean (exit 0), found (5), incomplete (3); found wins.
- **FR-010**: A found secret MUST be reported by path and position only, never by its value. Test keys are generated at
  run time and never committed: keys of the connect tests are marked FAKE; the sweep's planted key is assembled at run
  time inside a scratch repository and is not marked fake, so that the sweep must find it.
- **FR-012**: On the batch route and on the studio's Claude Code route an answer whose served model differs from the model
  asked for, or that names none, MUST be kept and used like any other answer. The mismatch MUST be shown where the answer
  is shown, with both model names (or "not reported"), and MUST be recorded: in the batch record, in the Claude Code call
  record and in the details of the candidate made from it. It MUST NOT be discarded, MUST NOT lead to another send, and
  MUST NOT stop later sends. Records of an answer from the model asked for keep their bytes.
- **FR-013**: The budget MUST book a batch answer from another model at the higher of the two models' prices when both are
  known.
- **FR-011**: Stored projects, songs, key-ring ledgers and settings MUST load and replay unchanged; a session with no pin
  keeps today's behaviour (no served-model check), and a missing stored field takes the old route.

### Key Entities

- **Key-ring connect record**: label, pinned model, connected model, outcome; no key text.
- **Served-model refusal**: pin, served id or "none", reason code, time.
- **Served-model note**: served id (empty when not reported) beside the model asked for; written only when they differ.
- **Sweep listing**: one row per tracked file: path, content hash, size.
- **Sweep result**: listed, scanned, skipped counts; skip reasons; findings (path and position); result clean, found or
  incomplete.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted test, 0 reads of the key file during a key-ring connect, and 100% of requests carry the
  vault's test key.
- **SC-002**: 100% of planted replies with a different or missing served model are refused, and 0 further requests follow.
- **SC-003**: The sweep's listed count equals the independent name-filtered count exactly, and listed = scanned + skipped.
- **SC-004**: 0 binary-named files are skipped by name; the planted key in a binary-named file is found.
- **SC-005**: 0 paths containing "holdout" in any case appear in the listing, and the planted holdout file is opened 0 times.
- **SC-007**: 100% of planted batch and Claude Code answers with a different or missing served model are kept and named, with
  exactly 1 request each.
- **SC-006**: 0 provider calls and 0 outbound connections in every test (mocks and planted loopback only).

## Assumptions

- "Served model" is the model id a provider reply reports as having answered (recorded by MG-3798 where it differs).
- The sweep covers tracked files only (the repository's own listing), matching today's hygiene scan; untracked output
  folders are out of scope.
- The size limit for a scanned file stays 8 MiB, as today; over it the file is a counted skip.
- Mocks never count as real models; no test reaches Claude or LM Studio.
- The studio's batch today carries one status check and no musical result; FR-012 holds for whatever it carries later.
- A person reaches FR-012 in the studio window: the batch buttons of the provider studio and the AI verb panel.
- Built together: AC-1 to AC-4. Split: MG-1329-gui
  (studio-window split) wires the window's connect button to the key-ring path.
