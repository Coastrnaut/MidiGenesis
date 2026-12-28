# Feature Specification: Small messages and records say what happened

**Feature Branch**: `feat/mg-4362-small-truths`

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4362 (ledger row; reader of older features 2026-12-23, round3-older-risk-1.md; readers of MG-4043, MG-4077 and MG-4170). Read, not
reproduced. Eight small places; each is its own user story so that they can be built and checked one by one.

## The gaps in this version

1. **Role output allowance (MG-2980)**: `src/orchestration/role_output_budget.cpp` plans a per-role output allowance and a send guard, but no other file
   includes `role_output_budget.h` (repository search, 2026-12-23): no AI song shows or uses it.
2. **critique --role (MG-1459)**: `src/cli/studio/studio_critique.cpp:272` writes `out["role"] = role` whatever happened; when the critic made no call
   (`report.provenance.calls == 0`, `fallback_reason` set, or `--dry-run`), the record names a role that did not speak.
3. **Remove key (MG-169)**: `src/qt/ai_account.cpp:54-61`: when the key could not be read before the delete (`had` false) a failed delete is
   reported as "No key was stored; nothing to remove." (`src/gui/ai_settings_page.cpp:312`); `removeLocalConnection` drops the result of the delete
   (`ai_account.cpp:68`, `(void)store_->remove(target)`).
   A third Remove key, in the Models panel (`ModelManager::removeApiKey`, `src/gui/panels.cpp:1254` at c4f3744e99), drops the result of the delete and
   says nothing (research, JPEND TT, 2026-12-25).
4. **Batch export (MG-105)**: `runBatchExport` (`src/qt/library.cpp:178`) is called only by tests (`tests/qt/test_playback_library.cpp:120`,
   `tests/qt/test_mg2321_batch_take_origin.cpp:40`); no window, CLI or MCP route reaches it.
5. **Factory 'sent' line (MG-3659, SPENDING), struck on 2026-12-25**: `appendEvent` (`src/orchestration/factory_record.cpp:515-519`) appends the event and calls
   `std::ofstream::flush()`, which hands the bytes to the operating system but does not put them on the disk; a power cut after the send can lose the
   line that says a paid request went out.
6. **Replay message (MG-4170)**: `src/ai/consent/audit.cpp:525` says the request differs "in its prompt, text, model or offered tools" for every other
   mismatch, also when only the output limit, reasoning setting, grammar or cache mark differs.
7. **Unreadable locks (MG-4043)**: `src/gui/ai_song_flow.cpp:461-464` answers every lock in the way with "unlock it and approve again", also when the
   region locks cannot be read (`src/orchestration/lock_check.cpp:327, 378`), where unlocking is not possible from the window.
8. **MG-4077 refusal**: `src/gui/document.cpp:461-465` refuses with `doc.lock_warning.song_changed`; the tests check the returned code
   (`tests/gui/test_tempo_key_lock_warning.cpp:134`) but no window test shows the refusal reaching the person without a second question.

## Clarifications

### Session 2026-12-23

Autonomous run: each answer is the writer's careful default, not an answer of the owner.

- Q: For the allowance (US1) and the batch export (US4), build a user or record that there is none? → A: Record that there is none: the lead adds the note to the MG-2980 and MG-105 rows ("built, no caller in this version"), and a one-line comment at the top of `role_output_budget.h` and `library.h` says the same. Wiring them is a new capability that needs its own MG id; this spec does not invent one. The two items are kept in the spec so that the note is checked at the gate.
- Q: How can the replay name a setting when the record keeps only a hash? → A (replaced on 2026-12-25): The request hash already covers `max_tokens`, `reasoning`, `grammar_sha256` and `cache_prefix` (`audit.cpp:125-129`). New records also keep those four values in plain form (none is secret; the grammar only as its hash); the message compares them first and names each that differs. For records without them, the message lists all possible causes: "prompt, text, model, offered tools, output limit, reasoning setting, grammar or cache mark". The audit's own record format gains optional fields; the request bytes and their hash do not change.
- Q: What does "on the disk" mean for the 'send' line (US5)? → A (no longer applies: US5 was struck on 2026-12-25): The operating system's flush of the file (FlushFileBuffers on Windows, fsync on Linux and macOS) has returned success before the provider call starts. A failed flush gives `factory.record_not_durable` and nothing is sent. This touches spending, so the order "line durable, then send" is the one checked; nothing about caps, keys or resend changes. Flagged to the lead as SPENDING ("check first" in the row): the check was a reading of `factory_record.cpp:515-519`; the caller order is checked in the first task.
- Q: What does the critique record say when no role spoke (US2)? → A: `role` keeps the asked role (it was asked for), a new `spoke` field is `false`, and the text line says "the role R did not speak: <fallback reason or dry run>". `spoke` is `true` only when `provenance.calls >= 1`. (Replaced on 2026-12-25: `spoke` means that an answer came back.)
- Q: What is "a window test without a question" for MG-4077 (US8)? → A: A GUI test (offscreen) answers the first lock question with yes after changing the song, then checks that the status line holds the refusal text word for word and that the question function was called exactly once.

### Session 2026-12-25

Taken in from research's reading (JPEND TT); nobody was asked, each answer is the writer's default.

- Q: Which places does US3 cover, and which are built here? → A: Three. The AI settings page is MG-4823 and the local connection is MG-4824; both are
  built on their own branch. Here only the Models panel is built.
- Q: What does the Models panel say when the delete fails? → A: Words the program already has: "The key could not be removed: <reason>" and, when the key can
  still be read, the state line after it ("API key stored in <store>"). A successful delete is shown by the state line "No API key stored", as before.
- Q: The store reports success, but the key can still be read? → A: That counts as a failed delete.
- Q: Is US5 still wanted? → A: No, struck (lead's decision, reversible). The line that US5 would flush is written by `record from-cell` after the run and is not a
  send. The real sender saves the attempt record, flushed to the disk, before each send and sends nothing when that fails (`src/ai/factory/factory_run.cpp:1325`,
  `saveAtomic`). Shown by `core.factory_drills` ("the first record write fails: nothing sent", "the attempt record is on the disk when the send starts") and
  `core.util_save_atomic_faults` (a failed flush is a failed save). The late line belongs to MG-4698.
- Q: What does the critique record say about the role (US2)? → A: Which role was asked, whether an answer came back (`spoke`), whether it was used (`used`), and if
  not, why (`why_not`). A record without `spoke` shows "not known", never "no". This replaces "`spoke` is true only when `provenance.calls >= 1`".
- Q: How does the replay find what differs (US6)? → A: The settings are in the fingerprint of every version, but no record holds them in plain form, and the privacy
  guide lists the exact fields of a record. So nothing new is stored: the replay puts possible recorded settings into the new request (the run's own output limit,
  each reasoning setting, no grammar, the cache mark on or off) and computes the fingerprint again. Equal: only those settings differ, and each is named with its
  recorded and its present value. Never equal: the message names prompt, text, model, offered tools and the settings as possible causes, and the output limit with
  both values when the run holds it and it differs. This holds for old records too and replaces the answer of 2026-12-23.
- Q: Which places answer locks that can't be read (US7)? → A: Five since 2026-12-26 (see below); first named were three: the plan approval, the question before the send, and the start from a brief. They use one
  cause value that comes with the refusal: a lock that can be released, or locks that can't be read. "Unlock" appears only for the first. Built on top of MG-4740.

### Session 2026-12-26

Nobody was asked; each answer is the writer's default from a reading of the code at MG-4740 (e27a41be2e).

- Q: What can the person do when the region locks can't be read (US7)? → A: Two things work: the Region locks panel shows one entry for them, and removing it lifts the
  block (`src/gui/region_lock_panel.cpp`, `rebuild`; `arrange::removeRegionLock`), and going back to a version whose locks can be read is allowed
  (`core.lock_rule`, "going back is"). The messages name both. This corrects gap 7, which says that they can't be released from the window.
- Q: Which messages say "unlock" today when the locks can't be read? → A: Five: the question that isn't asked, the approval, the start of a session (from a brief, from a
  plan, resumed), the repair that isn't asked for, and the rest of a plan that isn't asked for. All five get the cause. The contract holds each text. The last one can't be reached today, because the window never
  asks for the rest of a cut plan; it is worded now so that it is right when that comes, and no test shows it.
- Q: What if the locks become unreadable while a request waits? → A: The cause is kept with the refusal itself, not read again when the message is shown.
- Q: Does US6 name every setting that differs? → A: Every one that the stored fingerprint proves. A setting that can't be proven (a recorded grammar, another output limit
  than the run's first) is given as a possible cause, never as a fact.
- Q: Is the same advice in MG-4883 (`src/gui/mainwindow.cpp`, `ws::lockInTheWayOfSend`) part of this? → A: No; it is on another branch and is handed over.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The allowance is shown or its absence is said (Priority: P2)
1. **Given** an AI song whose small limit skips a role, **Then** the window and CLI name the skipped role and its allowance; or the ledger note of
   MG-2980 says the allowance has no user (see Clarifications).

### User Story 2 - The critique record names only a role that spoke (Priority: P1)
1. **Given** `studio critique --critic role --role R` with a dry run or a fallback, **Then** the output holds `spoke: false`, `used: false` and the reason.
2. **Given** an answer that came and was thrown away (it claims to have listened), **Then** the record holds `spoke: true`, `used: false` and the reason.
3. **Given** a record of before this feature, **When** it is listed or shown, **Then** it says "not known" about the role.

### User Story 3 - A failed Remove key says why (Priority: P1)
1. **Given** a credential store whose delete fails, **When** the person presses Remove key or removes the local connection, **Then** the message
   names the reason and does not say that nothing was stored.
2. **Given** a stored key and a store whose delete fails, **When** the person presses Remove key in the Models panel, **Then** its status line says "The key
   could not be removed", the reason and that the key is still stored, and it shows no part of the key.
3. **Given** the Models panel and a store that can't be read and refuses the delete, **When** the person presses Remove key, **Then** the status line gives the
   reason and doesn't say that no key is stored.
4. **Given** a store that deletes, **When** the person presses Remove key in the Models panel, **Then** the status line says that no key is stored, as before.
5. **Given** the focus in the key field of the Models panel, **When** the person presses Enter or Escape, **Then** no key is deleted.

### User Story 4 - The batch export has a caller or its absence is said (Priority: P3)
1. **Given** the library batch export, **Then** a route reaches it, or the ledger note of MG-105 says it has none.

### User Story 5 - struck (see Clarifications, 2026-12-25)

### User Story 6 - The replay message names the real difference (Priority: P2)
1. **Given** a replay where only the output limit (or reasoning setting, grammar, cache mark) differs, **Then** the message names that setting with its recorded and its present value.
2. **Given** a replay where the output limit and the text differ, **Then** the message names both.

### User Story 7 - Unreadable locks are not answered with 'unlock it' (Priority: P2)
1. **Given** a song whose region locks cannot be read, **When** the person approves a plan, **Then** the message says the locks cannot be read and
   what to do (remove them in the Region locks panel, or go back to a version), not "unlock it", and the plan is kept.
2. **Given** the same song, **When** the person asks the AI for a plan or starts a session from a brief, **Then** nothing is sent and the message says the same.
3. **Given** the first answer was not valid and the locks became unreadable meanwhile, **Then** no second request goes out and the message says the same.
4. **Given** the person removes the entry in the Region locks panel, **When** they ask again, **Then** the request goes out.
5. **Given** a lock that can be read, **Then** every message is as before, word for word.

### User Story 8 - The MG-4077 refusal is seen (Priority: P3)
1. **Given** the song changes while the lock question is open, **When** the person answers yes, **Then** a window test shows the refusal text in the
   status line and no second question opens.

### Edge Cases
- Remove key when the store cannot be read at all: the read error is named.
- Replay with two settings different: all are named.
- Replay of an old record: the same. A recorded grammar can't be named, because only its fingerprint went into the request's; the message then gives the possible causes.

## Requirements *(mandatory)*

- **FR-001** (US1): the allowance MUST be shown when a role is skipped, or the MG-2980 note MUST say it has no user.
- **FR-002** (US2): the critique output, record and list MUST say whether the asked role answered and whether its answer was used, and if not, why.
- **FR-003** (US3): every failed delete in the three places (AI settings page, Models panel, local connection) MUST name its reason, taken from the delete
  itself and not from a read before it, and MUST show no part of the key.
- **FR-004** (US4): the batch export MUST have a caller, or the MG-105 note MUST say it has none.
- **FR-005** (US5): struck.
- **FR-006** (US6): the replay message MUST name each of output limit, reasoning setting, grammar and cache mark that the stored fingerprint proves to differ, MUST give the
  others only as possible causes,
  and MUST NOT hide a difference in prompt, text, model or tools behind them.
- **FR-007** (US7): unreadable locks MUST NOT be answered with "unlock it" in any of the five messages; each MUST name a way out that works.
- **FR-008** (US8): a window test MUST show the MG-4077 refusal without a second question.
- **FR-009**: texts sent to an AI MUST NOT change; no new dependency; offline tests only.

### Tests and planted faults

| Req | Test | Planted fault |
|-----|------|---------------|
| FR-001 | header line and ledger note, checked by the lead at the gate (Clarifications Q1) | the note missing |
| FR-002 | `backlog.mg_4362.critique_spoke` | `spoke` always true; a thrown-away answer shown as used |
| FR-003 | Models panel: `backlog.mg_4362.*` (made-up store); the other two places: MG-4823, MG-4824 | the swallowed error; a delete that only claims to work |
| FR-004 | ledger note check by the lead, or the route's test | none |
| FR-005 | struck; `core.factory_drills` shows the reason | none |
| FR-006 | `backlog.mg_4362.replay_names_setting` | the settings compared first hide a changed text |
| FR-007 | `backlog.mg_4362.unreadable_locks_no_unlock` | "unlock it" in each message; the cause dropped on the way to the repair |
| FR-008 | `backlog.mg_4362.song_changed_refusal_shown` | a second question |

## Success Criteria *(mandatory)*
- **SC-001**: 7 of 7 places (US5 is struck) say what happened (by code or by a ledger note for US1/US4).
- **SC-002**: 0 changed bytes in texts sent to an AI.

## Assumptions
- Same place: MG-2980, MG-1459, MG-169, MG-105, MG-3659, MG-4170, MG-4043, MG-4077, MG-4036, MG-3931, MG-2213, MG-4107 (factory cells).
- Untested here, by the lead's rule: three places open the computer's real key store by themselves, so no test of this feature may open them. The plan names them.
