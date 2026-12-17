# MG-3609 · Title memory and 9A rotation

## Scenarios

An unattended review controller works through the funk catalogue one title at a time. Before it spends compute on a
question it asks the title memory whether that question may run. The memory remembers, per title, the trusted credited
original O, every private step S built from it, every question asked, whether the one follow-up was used, how each
route closed and what would reopen it. A renamed attempt, a branch from the same parent, a new workspace or a restart
finds the same record, because records are found by content digests, never by names. Music's existing private-step
ledger is imported read-only so the memory starts from the work already done.

Given a title whose first question closed with zero gain, when the controller asks a distinct question with an
observation from that result, then it is allowed once as the follow-up. When that follow-up also closes without gain,
any further new question is refused with "rotate" until new material evidence (a new input digest) is declared. Given a
closed question, when it is asked again on the same parent digests (or a private step below them) without new evidence,
then it is refused and the refusal names the prior route, its attempt name and close reason. Given the same question
with a new input digest, then the title reopens and the question may run.

## Requirements

- FR-1. One persistent record per title: O (source and credited MIDI SHA-256), private steps (digests, parent digests,
  status, attempt name), routes (question, parent digests, follow-up flag, observation, evidence digest, outcome,
  close reason), follow-up use per epoch, and every reopening with its trigger digest.
- FR-2. Identity by digests: a title is also found by any of its O or step digests. A known title name that conflicts
  with the digests' owner is refused (`memory.digest_owned`); an unknown name maps to the owner and is reported as a
  rename. Attempt names never affect identity.
- FR-3. 9A check (`memory check`): allowed, resume (the same question is still open: completion work, no new trial) or
  refused with a code: `memory.repeat_closed`, `memory.rotate`, `memory.follow_up_needs_observation`,
  `memory.evidence_seen`, `memory.unknown_parent`. Questions compare after trimming, lower-casing and collapsing spaces.
- FR-4. A new input digest not seen before for the title opens a new epoch: the follow-up allowance is restored and a
  closed question may run again. A closed route or a ceiling never retires a title; the title stays open.
- FR-5. 10A: a step never replaces O. Setting O to digests recorded as a step of the title is refused
  (`memory.step_not_original`), a step cannot carry the status "original", and an existing O changes only with an
  explicit supersede reason. Completion work (`--completion` on an open route) never spends the allowance.
- FR-6. Store: an append-only journal and a rebuildable index, written atomically under one per-root process lock.
  The index is a pure function of the journal; a torn last journal line is skipped and counted. The root is
  `--root DIR`, else the MG_ROOT environment variable; with neither the command is refused (no default folder).
- FR-7. Read-only import of Music's step ledger (steps.tsv, revoked.tsv, store/): O from rows whose parent is O, steps
  with parent links and status, revocations; store files are hashed and mismatches counted. Re-import adds nothing.
  Counts are reported: rows, titles, originals, steps added, already present, revoked, store verified, mismatched,
  conflicts.
- FR-8. The CLI (`midigenesis memory init|check|original|step|open|close|show|rebuild|import-steps`) and the read-only
  MCP tool `memory.check` give the same decision. The MCP root is fixed by the server (`--memory-root`, else MG_ROOT),
  never by the client. Qt-free and offline.

## Success criteria

- SC-1 (a). A renamed or branched attempt on the same parent digests resolves to the same record in 100% of fixture cases.
- SC-2 (b). A repeated closed question without new evidence is refused and names the prior route.
- SC-3 (c). A new input digest reopens that question.
- SC-4 (d). After a simulated crash between journal append and index update, a rebuild gives a byte-identical index.
- SC-5 (e). No command sequence marks a private step as the trusted original.
- SC-6 (f). Music's store imports with every count reported; a second import adds zero.

## Assumptions

- Credit and strict proof stay with the existing reproof (F19); the memory records decisions, it does not score.
- One machine; cross-machine coordination is out of scope. Music's ledger is never written.

## Interface note (stable for the F20 experiment lifecycle)

- C++ (`include/midigenesis/workspace/title_memory.h`, namespace `mg::memory`): `resolveRoot(explicit)`,
  `Store(root)` with `load()`, `openRoute(CheckRequest)`, `complete(title, route, note)`,
  `close(title, route, outcome, reason)`, `addStep`, `setOriginal`, `revokeStep`, `rebuild()`, `importSteps(dir)`; the
  pure `check(State, CheckRequest) -> Decision` and `decisionJson`. Outcomes: gain, zero_gain, ceiling, exhausted,
  evidence_failure; interrupted work stays an open route (resume), never a close.
- CLI JSON: `mg.memory.check/1` {decision allowed|resume|refused, code, message, title, resolved_by, renamed_from, as
  primary|follow_up|reopen|resume, route, epoch, prior}; exit 0 allowed or resume, 7 refused, 2 usage, 3 file, 5 bad
  digest. Store files: `journal.jsonl` (`mg.memory.event/1`, authority) and `index.json` (`mg.memory.index/1`).
- MCP: `memory.check` (read only) with the same output; root from the server's MG_ROOT (`--memory-root`).
- Changes to these names or schemas need a new schema version, never an edit in place.

## Rules-version note (decisions 146 and 147)

Music's register ruling (decision 147, RG7) changes the strict status of stored steps. Under decision 146 a stored
verdict must carry the rules stamp it was decided under and must never be reused across rule versions. At de61dfa93
this is not yet true: a step's `status` (candidate, valid, strict_candidate, invalid) is stored without a rules stamp,
and imported stepreg verdicts carry the rules of the run that wrote them. Until a stamped schema exists, readers treat
every stored step status as advisory: it records history and parent links only, never credit, and the strict status is
re-decided under the current rules (F19 reproof). The follow-up adds a `rules` field to step events and the index under a
new schema version (`mg.memory.event/2`), with a reader that refuses to reuse a verdict whose stamp differs from the
current rules; it does not edit `/1` records in place.

**Implemented (same branch, follow-up).** New events are `mg.memory.event/2`; a step event carries `rules_stamp`
(for example `128-142+RG7`, the name F20-F24 credit and the accept verdict use, empty when unstamped) and the index is `mg.memory.index/2`, listing each step's `verdicts`
(rules_stamp, status, utc). The same step digests recorded again under a stamp it does not yet have add a verdict to the same
step (same parent required); the same stamp twice is refused (`memory.step_exists`). Credit under the current rules
(`creditFor`, `memory show --rules STAMP`) comes only from a verdict stamped exactly STAMP; verdicts under other stamps
are refused for credit and kept as history, and unstamped verdicts (every `/1` line, which the reader keeps as written)
are advisory only. `memory step --rules STAMP` stamps a verdict. `memory import-steps` maps a row to a stamped verdict
only when the row's own `step.json` carries `rules`; otherwise the verdict is unstamped, and the counts report
`stamped`, `unstamped` and `reverdicts`. Test: workspace.title_memory section (g).
