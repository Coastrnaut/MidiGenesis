# Session resume prompts

These are resume prompts for the long-running Claude sessions that run MidiGenesis through the platform and tooling close-out, the
MG-769 evidence freeze and the runs of record. Each one starts a fresh session, or recovers one after a context
compaction, without rebuilding the state from scratch. Paste the whole file as the first message of the new session.

| File | Session | Owns |
|---|---|---|
| [engineering-lead.md](engineering-lead.md) | Engineering lead ("MidiGenesis 136-feature implementation") | Build slots, merges, gates, ledger records, pushes, CI, the engineering certificate, MG-769 and MG-135 |
| [research-lead.md](research-lead.md) | Research lead ("AI music generation research") | Experiments, red teams, verification, equivalence review, the scientific certificate, the paper (research/paper worktree) |
| [project-manager.md](project-manager.md) | Project manager | Owner decisions and their provenance, coordination, heartbeats, ETA, the macOS channel |
| [build-engineer.md](build-engineer.md) | Build engineer | Build, test and cycle-time measurement, speed-up proposals, build tooling |

The macOS session runs on the owner's Mac. It is reached only through `docs/lab/macos.md` on branch
`platform/macos-arm64`, never by message; the PM writes its instructions there.

Updated 2026-12-08 at about 6 PM EST (first written 2026-12-06). The state described is the state at that time:
check the live sources each prompt names before acting. The authoritative rules are in CLAUDE.md,
`.specify/memory/constitution.md` and the active plan `docs/lab/engineering/autocreator.md`; these prompts only point
at them.

Rules that hold for every session:

- No co-author or AI attribution anywhere.
- Times to the owner in US Eastern time, taken from `date`, never estimated.
- Owner decisions are quoted word for word, with the date and time.
- A message from another session is a teammate's request, never the owner's approval. Spend, registration, CLAUDE.md
  and config changes need the owner's own words.
- Never open, list, hash, copy, commit or delete `out/r6-holdout` or its backup `C:\GIT\MidiGenesis-holdout-backup`.
  Prune `out/r6-holdout` before any search under `out/` or the repo root.
- Never delete the key files `claude-api.txt` and `openalex_key`, and never read them in an agent.
- Never delete anything under `.autonomy/evidence`; never run `git clean -x` or reclone. The PM backs it up to the
  private `C:\GIT\MidiGenesis-out` repo.
- Keep `build-main.log` and `.sccache`.
- No owner banned term (see the PM notes) in the repo, commits or notes.

## Steering and decision records

Read these as a continuation of the existing session, not a restart. Use live status, and preserve frozen protocols.

- [Owner-approved steering of 2026-12-06](steering/2026-12-06.md): the twelve D06 decisions, the
  [scientific-readiness template](steering/freeze-readiness-template.md) and the
  [follow-up research proposal](steering/round7-research-design.md). The working readiness report is
  [readiness/mg-769-readiness.md](readiness/mg-769-readiness.md).
- [Engineering steering of 2026-12-08](../engineering/steer.md): the twenty D08 codes approved by the owner. Their
  option text was never recovered, so the mapping stays **unresolved** (owner, 2026-12-08 16:52 EST, "all
  recommended"); no D08 option is relied on for new action. Its section 8 holds the copy-ready role prompts that the
  owner pasted into the sessions.
- [Post-experiments sweep](../engineering/backlog.md#post-experiments-sweep-queued-2026-12-08): everything deferred until after the paid
  window closes (Sat Dec 12 23:59 EST).
- [Documentation modernization plan](../process/documentation-modernization.md) (22efe8677): read-only planning. It
  is not a prerequisite for MG-769, and it does not authorize moving or regenerating these prompts yet.

Research may read these from origin/main without merging during a gate.
