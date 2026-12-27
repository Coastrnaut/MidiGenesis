# Implementation Plan: One carried-over attempt after a confirmed credit refusal (MG-1377)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`KeyRolloverProvider::send` (src/ai/keys/key_ring.cpp:754) makes one inner call, settles it with
`KeyRingSession::settle` (key_ring.cpp:714) by the MG-871 amendment 001 table (`keyRingCostWithoutUsage`,
key_ring.cpp:502) and, for a `spend_limit` failure, calls `KeyRingSession::creditExhausted` (key_ring.cpp:726), which marks
the key, decides the rollover and writes one rollover record. This feature passes the request identity (the existing
`requestHash`, include/midigenesis/ai/audit.h:79) and the "confirmed unprocessed" flag (cost decision `Release`) into
`creditExhausted`, which then stores one open carry-over in the same ledger write as the `credit_exhausted` rollover. A
second attempt (not built; it waits for the owner) is an ordinary send of the same request through the outermost provider
of the chain, with the carry-over id set on the request. The consent gate and the persistent budget run first, because
they stand outside the key ring; only then the ring checks identity, state and target key, reserves on the target key and
marks the carry-over used in one durable write, makes exactly one inner call and records attempt 2's outcome. The key-ring
layer offers no send call of its own for a carry-over. The ledger format `mg.keyring_ledger/1` gains an optional top-level `carryovers` array, written only when not
empty, so older ledgers keep their bytes (the old route). No timeout, uncertain outcome or unconfirmed credit refusal
stores a carry-over.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core key ring (`include/midigenesis/ai/key_ring.h`, `src/ai/keys/key_ring.cpp`), audit
request hash (`include/midigenesis/ai/audit.h`, `src/ai/audit*.cpp`), studio CLI view (`src/cli/studio/studio_keys.cpp`
`keys list` reads `keyRingView`, unchanged code; the view gains `carryovers` when present)
**Storage**: the key-ring ledger JSON file (`mg.keyring_ledger/1`, atomic write-through save of MG-871 amendment 001);
optional field `carryovers`; no new file, no workspace migration
**Testing**: new Qt-free program `keyring_carryover_check` (tests/ai/multikey/keyring_carryover_check.cpp) registered in
tests/privacy_provider.cmake as `backlog.cap_0091.ac01_credit_refusal_one_subsequent_key`,
`backlog.cap_0091.ac02_timeout_never_replays`, `backlog.cap_0091.ac03_integer_accounting_matches`; the MG-871 family
`core.r6_multikey_*` and `governance.r6_multikey_redaction` stay unchanged and still pass (regression)
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core, CLI and MCP
**Performance Goals**: none beyond MG-871 (one extra small JSON array; at most 10 000 records)
**Constraints**: mg_core stays Qt-free and network-free; zero outbound connections in tests (in-process mock provider,
fake key labels, no vault secrets); no key, request, answer or credential text stored; no automatic resend; no silent
key switch; reservation before send
**Scale/Scope**: about 150 lines in key_ring.cpp/.h, one test program of about 250 lines, three test rows

## Constitution Check

- I/II Qt-free, offline core: all changes are in mg_core (src/ai/keys); no Qt, no network. PASS
- III Safe optional integrations: no automatic resend (the second attempt is an explicit caller call, at most once),
  no silent key switch (the rollover is announced as today; the carry-over is announced too), reservation before send,
  the second attempt passes the consent gate and a booked budget like every send, because it enters the chain at its
  outermost provider (correction of 2026-12-25: a method on the ring itself would have skipped both). PASS
- V Proportionate verification: one focused Qt-free test program; MG-871 tests as regression. PASS
- VII Privacy: carry-overs hold labels, a SHA-256 identity, codes, integer amounts and times only. PASS
- Studio 2.0: durable before send (the used mark and the reservation are on disk before the call). PASS
- Ledger compatibility: optional field written only when not empty; older ledgers load and save byte-identically. PASS

Post-design re-check: PASS (no new dependency, no format version bump, no golden rewritten).

## Project Structure

### Documentation (this feature)

```text
specs/1377-mg-1377-privacy-provider-spend-ledger-system-persist/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/carryover.md
└── checklists/requirements.md, checklists/<domain>.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/key_ring.h        # Carryover struct, KeyRingLedger::carryovers, kMaxCarryoverRecords,
                                         # creditExhausted(label, identity, worst, confirmedUnprocessed) overload,
                                         # openCarryover(identity); the carryover_full notice
include/midigenesis/ai/provider.h        # (second attempt, not built) StructuredRequest::carryoverId, in no request hash
                                         # and in no request body
src/ai/keys/key_ring.cpp                 # ledgerToJson/ledgerFromJson optional "carryovers", keyRingView rows,
                                         # carry-over store in creditExhausted; (second attempt, not built)
                                         # begin and end of a carry-over inside KeyRolloverProvider::send
tests/ai/multikey/keyring_carryover_check.cpp   # backlog.cap_0091.ac01..ac03 (mock provider, fake labels)
tests/privacy_provider.cmake             # three rows
tests/governance/gate_core_step/core-step-dropped-tests.tsv   # only if the core filter drops the rows (check at implement)
```

**Structure Decision**: extend the MG-871 key ring in place; no new library, no new CLI command or MCP tool (the
interface index is unchanged: `studio keys list` keeps its row; its JSON gains an optional `carryovers` array).

**Shared with**: include/midigenesis/ai/key_ring.h and src/ai/keys/key_ring.cpp are also read by the sibling spend
ledger ids specced in parallel (MG-1314, MG-1334..1338, MG-1374..1376, MG-1378); at the time of planning no committed
sibling folder plans a key-ring function, field or test with these names. tests/privacy_provider.cmake is shared by
every privacy/provider id (append-only rows).

## Splits (proposed, new ids needed)

- Lane wiring: the paid-lane drivers (`mg_real_run` ring path in tests/tools/real_validation.cpp and the factory runner
  src/ai/factory/factory_run.cpp) send a credit-refused cell's attempt 2 through their whole provider chain with the carry-over id; operator-run lanes
  only.
- GUI: show carry-overs in the studio keys panel (src/gui, studio window slot).

## Complexity Tracking

None.
