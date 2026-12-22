# Implementation Plan: A reply saved before a crash is recovered without a resend (MG-1373)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1373-mg-1373-privacy-provider-song-workspace-system-persist/spec.md`

## Summary

In the factory runner (src/ai/factory/factory_run.cpp) a valid reply is saved to `reply.txt` (line ~741, atomic
`platform::saveAtomic`), a multi-turn reply's joined text to `joined.txt` (~753), and only then is `record.json`
rewritten with the outcome (~794, through the `writeRecord` seam whose `RunOptions::failWriteAt` plants a failed write).
`recoverSending` (src/ai/factory/factory_watch.cpp:184), called when a runner takes the folder (factory_run.cpp:547),
turns every last attempt still `sending` into a `recovery.json` with state `uncertain`, ignoring a saved reply. This
feature writes a reply receipt `reply-receipt.json` (schema `mg.factory.reply_receipt/1`) right after the reply and
joined text are saved and before the record rewrite; `recoverSending` validates a receipt against the record, the
folder's `run-id.json` and the saved bytes, and on success writes the recovery note with the receipt's state (`replied`
or `held`), code `factory.recovered_from_disk` and the reply hash; otherwise it keeps today's `uncertain` note and names
the first failed check in `receipt_refused`. Every recovery note gains `"spend": "unknown_at_bound"`. `spendSoFar`
(factory_run.cpp:309) is unchanged: the record's budget is never settled by a recovery, so the attempt keeps counting at
the worst-case cell cost. `cellStates` (factory_run.cpp:400-440) already takes the recovery note as the outcome of a
record left `sending`, so a recovered cell reads `replied`/`held` and is not open in the end report (factory_run.cpp:832).
Nothing is sent, resent, switched or retried.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core factory (`include/midigenesis/ai/factory.h`, `src/ai/factory/factory_run.cpp`,
`src/ai/factory/factory_watch.cpp`), `sha256Hex`, `platform::saveAtomic`, `loadJson`/`saveJson`
**Storage**: one new file per attempt with a valid reply (`reply-receipt.json`); `recovery.json` gains keys
**Testing**: new program `factory_reply_recovery_check` (tests/core_standalone/factory_reply_recovery_check.cpp) with a
planted route like `PlantedRoute` in tests/core_standalone/factory_drills_check.cpp:72-160, registered in
tests/privacy_provider.cmake as `backlog.cap_0087.ac01_reconcile_dispatched_request_crash_r`; regression `core.factory_run`,
`core.factory_watch`, `core.factory_drills` (its kill-reply drill becomes a recovered reply), `cli.factory_cells`
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core and CLI
**Performance Goals**: one extra small atomic write per valid reply; recovery reads at most three small files per open attempt
**Constraints**: mg_core Qt-free and network-free; zero outbound connections in tests; mocks keep their labels; old folders
take the old route; the reservation is written before the send as today; no resend, no route/provider/key switch
**Scale/Scope**: about 150 lines across factory_run.cpp, factory_watch.cpp and factory.h, one test program

**Shared with**: include/midigenesis/ai/factory.h with MG-1333 (spec ahead, committed: it reads `reply-receipt.json` in
its end check and names the file the same way; this plan owns the constants `kReplyReceiptSchema` and
`kReplyReceiptFile` and the function `replyReceiptMismatch`, which MG-1333 may call instead of re-implementing the check).
src/ai/factory/factory_run.cpp with MG-1378 (record `usage` gains `reasoning_tokens`, ~line 773), MG-1376 (reads records
for pricing, no write), MG-1377 (carryover attempt 2 wiring) and MG-1320 (consent check, ~line 365): this plan touches
only the lines between the join block (~760) and `rec["class"]`, and `RunOptions` gains one seam field; none of those
siblings names `reply-receipt`, `recovered_from_disk`, `receipt_refused` or `failReceiptWrite`. tests/privacy_provider.cmake
is shared append-only. src/ai/factory/factory_watch.cpp is touched by no committed sibling plan.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I/II Qt-free, offline core: changes in mg_core factory only; no network. PASS
- III Safe optional integrations: no send, resend, retry or switch; the reservation stays before the send; a recovered
  reply is paid for once. PASS
- V Proportionate verification: one focused test with two crash points and six planted mismatches; the existing drills
  as regression. PASS
- VI Honest records: the record is never rewritten by recovery; the recovery is a new note naming its basis; spend stays
  at its bound (unknown) until a person settles it. PASS
- VII Privacy: the receipt holds hashes, ids, the served model and token counts; no prompt, reply text or credential. PASS
- Studio 2.0: durable output is checked before it is shown; no automatic contact with a provider on reopen. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1373-mg-1373-privacy-provider-song-workspace-system-persist/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/reply-receipt.md
└── checklists/requirements.md, checklists/recovery.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/factory.h          # kReplyReceiptSchema, kReplyReceiptFile, replyReceiptMismatch, RunOptions::failReceiptWrite
src/ai/factory/factory_run.cpp            # write reply-receipt.json after reply/joined, before the record rewrite
src/ai/factory/factory_watch.cpp          # recoverSending adopts a matching receipt; spend booking on every note
tests/core_standalone/factory_reply_recovery_check.cpp   # backlog.cap_0087.ac01_reconcile_dispatched_request_crash_r
tests/privacy_provider.cmake              # registers it
tests/core_standalone/factory_drills_check.cpp           # kill-reply drill message: recovered, not uncertain
docs: interface index regenerated (new schema row mg.factory.reply_receipt/1)
```

**Structure Decision**: extend the runner and the existing recovery; no new command.

## Splits (proposed)

None needed. The workspace request journal has no reply-without-checkpoint window (research R1).

## Complexity Tracking

None.
