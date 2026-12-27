# Research: MG-4774

## R1. An append that the system places

**Decision**: open with `FILE_APPEND_DATA | SYNCHRONIZE`, without `FILE_WRITE_DATA`.
**Rationale**: the documentation of `NtCreateFile` (learn.microsoft.com, ntifs.h, read 2026-12-25) says that a caller with only these two rights can write only to the end of the file and that offsets are ignored. The
place is chosen by the file system together with the write. `GENERIC_WRITE` includes `FILE_WRITE_DATA`, so today's place is the one looked up before.
**Limits**: this holds for a local disk. On a network drive the server decides, so the lock stays needed there. A line is one `WriteFile` call up to 1 GiB.
**POSIX**: `platform_posix.cpp` opens with `O_APPEND`; nothing to change.
**Alternatives**: `LockFileEx` around seek and write (other writers without it still collide); offset 0xFFFFFFFF in `OVERLAPPED` (same effect, less clear).

## R2. The shared step

**Decision**: take the code of `CallIdentityLog` (bounded wait, fresh line, durable append) out into one function with a check.
**Rationale**: it has worked since MG-1228 with tests for two programs and a cut-off line.
**Not merged**: `title_memory.cpp` (holds its own lock over read, check, append and index; it already starts a fresh line), `budget_journal.cpp` (own lock and own fresh line from its replay). Both keep a lock over more
than one file or step.
**One lock at a time**: on Windows a second lock of the same name in the same thread succeeds at once; on POSIX it waits. So a check must not call the shared step for the same file.

## R3. Lock name

`mg-record-` and 24 hex digits of the hash of the canonical path, letters A to Z in lower case. `CallIdentityLog` keeps its own name (`call-identity-...`), so an older version of the program still shares the lock.

## R4. All callers of a durable or plain append

| Log | Writer | Lock today | Fresh line today | After |
|---|---|---|---|---|
| `budget-journal.jsonl` and its quarantine copy | `ai/budget_journal.cpp` | own, over replay, check and append | yes | unchanged |
| `provider-calls.jsonl` | `ai/provider/call_identity.cpp` | own | yes | shared step, same lock name |
| `send-rights.jsonl` | `ai/consent/send_rights.cpp` (2) | none | no | shared step |
| `claude-api/projects/*/calls.jsonl` | `ai/api_verb_route.cpp` (3) | none | no | MG-4776 |
| `claude-api/projects/*/outcomes.jsonl` | `gui/api_verb_transport.cpp` | none | no | shared step |
| `claude-cli/outcomes.jsonl` | `gui/cli_verb_transport.cpp` (Qt file) | none | no | shared step |
| `claude-cli/calls.jsonl`, `refusals.jsonl` | `qt/cli_studio_route.cpp` (Qt file) | none | no | shared step |
| `proof-budget.jsonl` | `ai/proof_budget.cpp` (C file) | none | no | MG-4775 |
| `journal/<title>.jsonl` | `workspace/revision_store.cpp` | title lease checked first | no | shared step |
| `corrections/<title>.jsonl` | `workspace/revision_store.cpp` | none | no | shared step with check |
| title memory journal | `workspace/title_memory.cpp` | own, over read, check, append, index | yes | unchanged |
| `events.jsonl`, `decisions.jsonl` | `orchestration/factory_record.cpp` | none | refuses | MG-4757 |
| `usage-log.jsonl` | `qt/cli_studio_route.cpp` (Qt file) | none around the readings; the usage lock around some lines about a failed write | no | shared step, at most 2 s; the line about a failed write never waits: when the log is in use, it is added without the lock, after a line end of its own |
| `midigenesis-claude-usage-starts.jsonl` | `qt/cli_studio_route.cpp` (Qt file) | usage lock around the lines | no | unchanged: a second wait under the usage lock could break it |
| `events.log` of the factory | `factory_watch.cpp` | inside one program only | no | later: a second program that marks a stopped run may write it too |
| `progress.tsv` | `ai/factory/factory_interleave.cpp` | none | no | later: the run writes it; a second run on the same folder was not examined |
| full-song records | `orchestration/fullsong_records.cpp` | none | no | later: a second writer was not examined |
| recovery journal | `core/project.cpp` | none | no | later: a second writer was not examined |
| old-style result folder | `workspace/experiment_monitor.cpp` | none | no | later, see R5 |
| log of the paid test client | `tests/tools/real_validation.cpp` | none | no | not part of the product; not examined |
| output of a detached program | `self_detach.cpp` | none | no | no record; unchanged |
| evidence tools | `tools/evidence` | none | no | not part of the product; not examined |

Where a writer waits: confirmations and outcomes in the window's own thread (at most 2 s); the confirmation of the critique command 10 s; calls and refusals in the thread that runs the send.

## R5. Listed, not done

- `workspace/experiment_monitor.cpp:498-528`: two rollbacks of an old-style folder can both pass the generation check (H6). It needs the title lease, not an append.
- `qt/cli_studio_route.cpp`: seven places ignore a failed 10-second lock wait on the shared usage state (H7). Each needs a decision "usage unknown".
- `qt/keyfile.cpp:24-44`: two windows that add an account at once keep one (H7).
- A Claude Code send that a crash cuts off leaves no open line (H2).

## R6. New wording for the owner

- `1 line of the record of earlier sends can't be read, so sends may be missing here.` / `2 lines of the record of earlier sends can't be read, so sends may be missing here.` (after the list of earlier sends, when a person marks a part as private; before, one damaged line hid the whole list).
- `Not complete, these lines can't be read: calls.jsonl line 2.` in the table of `studio proof-d record`, and `these lines can't be read, so the record isn't complete: calls.jsonl line 2` as its warning.

- `The answer is here, but the record of this call couldn't be saved.` and, without an answer, `The record of this call couldn't be saved.` (after the result of a Claude Code send). MG-4610 replaces both.
- `the lock of this log could not be made; nothing was written` (`io.lock_timeout`), in the place named below.
- `another program is using this log; nothing was written` (`io.lock_timeout`). A person sees it inside today's sentence "the send confirmation could not be saved (...); nothing was sent".
- `the end of the log could not be read; nothing was written` (`io.read`), in the same place.
