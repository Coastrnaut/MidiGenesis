# Research: MG-4363

No item of the Technical Context was left open. The decisions:

## Where the reply is held

- Decision: a holder owned by the two runners (`run()`, `executeRequest()`), declared before their try, with a pointer
  in Invocation; the dispatch records into it right after the send.
- Rationale: every handler and every exception passes through one of the two runners. Recording at the dispatch covers
  every command that uses it, without each handler having to remember it.
- Alternatives: keep `Invocation` outside the try (MG-4363's first note). Rejected: the Invocation holds a reference to
  the service built inside the try. Per-handler try blocks: rejected, because they repeat code and miss throws from
  run() itself (fillHead).

## How the sweep fakes a full disk

- Decision: a test store that wraps the in-memory store and fails every write from write N on, or throws at write N.
- Rationale: it reaches every write path of the real commands with no product test switch. Sweeping every N proves
  "every error after the send" instead of picking a few.
- Alternatives: a product switch per write site. Rejected: there are many sites, and each switch can drift from the
  code it guards.

## The --out write after the send

- Decision: check the place before the send with `writeOutput`'s own checks; after the send, use
  `Host::exportFaults.manifestSave` as the test switch for the save (as album export does).
- Alternatives: a new Host field. Rejected: the existing switch names a manifest save, and the run file is one.

## A failed standard output

- Decision: flush and check the stream once, at the end of the output step; exit 3 with one sentence on standard error.
- Rationale: the lead's rule (d); exit 3 is the I/O class of the exit table; no new file is written.
- Alternatives: write the reply to a file in the temp folder. Rejected: no file unasked, and the raw text would be
  stored.

## Prose replies in song create's fallback

- Decision: a prose reply followed by an announced offline fallback is returned as `received` in the successful
  result, the way MG-4205 handles a cut reply.
- Rationale: otherwise a success path loses a paid answer.
- Risk: success output of song create changes in that case only; see plan.md, Risks.

## Places of the faults (moved from spec.md, reader SS 2026-12-23)

Faults confirmed by reading integ/round3-small at acc3e44409 (15 paths, each with file:line, in
C:/GIT/MidiGenesis-tmp/agent-alias-scratch/mg4363-paths.md):

- An exception after the send ends in the catch of the studio command runner, where the received answer is out of reach
  (src/cli/studio/studio_core.cpp:1212-1215; the same in the request runner of studio script and the album panel,
  :1295-1297). The message then says "nothing further was written", which is false after a send.
- `provider send --out` checks the output folder only after the send; when the run file can't be written, the whole
  reply is dropped with the result (src/cli/studio/studio_provider.cpp:651-653).
- A reply that is not a JSON object is dropped by provider send (:647) and song create (studio_song.cpp:566, :609-626);
  MG-4205's test asserts that this stays so (tests/cli/studio/song/song_flow_check.cpp:660-661).
- When song create can't store what the planner made of the reply (a full disk), the paid plan is lost and nothing names
  it (studio_song.cpp:592, :638); when the plan is stored but the flow record is not, a rerun asks the provider again.
- The output of a command is never checked: with a closed or full standard output the command ends with exit 0 or 10 and
  nobody learns that the answer was not shown (studio_core.cpp:583-616).
